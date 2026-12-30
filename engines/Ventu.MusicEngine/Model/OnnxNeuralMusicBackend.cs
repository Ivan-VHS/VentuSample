using System.Security.Cryptography;
using System.Text.Json;
using Microsoft.ML.OnnxRuntime;
using Microsoft.ML.OnnxRuntime.Tensors;

namespace Ventu.MusicEngine.Model;

public sealed record MusicTensorInput(float[] Values, int[] Dimensions);

/// <summary>
/// Model-specific tokenizer/conditioning adapter. The runtime does not invent a
/// generic tokenizer for arbitrary music models; the adapter must match the
/// exact tokenizer and input tensor contract used when the model was trained.
/// </summary>
public interface IMusicPromptTensorizer
{
    ValueTask<MusicTensorInput> EncodeAsync(
        string prompt,
        int sampleRate,
        int durationSeconds,
        int seed,
        CancellationToken cancellationToken);
}

/// <summary>
/// ONNX Runtime CPU backend for models whose graph maps one prompt-conditioning
/// tensor to a mono/stereo waveform tensor. Weights and manifest are validated
/// before the native inference session is created.
/// </summary>
public sealed class OnnxNeuralMusicBackend : INeuralMusicBackend, IDisposable
{
    private readonly NeuralModelManifest _manifest;
    private readonly InferenceSession _session;
    private readonly IMusicPromptTensorizer _tensorizer;
    private readonly SemaphoreSlim _inferenceGate;
    private bool _disposed;

    private OnnxNeuralMusicBackend(
        NeuralModelManifest manifest,
        InferenceSession session,
        IMusicPromptTensorizer tensorizer,
        int maximumConcurrentRuns)
    {
        _manifest = manifest;
        _session = session;
        _tensorizer = tensorizer;
        _inferenceGate = new SemaphoreSlim(maximumConcurrentRuns, maximumConcurrentRuns);
    }

    public string ModelId => _manifest.ModelId;
    public string ModelVersion => _manifest.Version;
    public string ManifestSHA256 { get; private init; } = "";
    public string WeightsSHA256 => _manifest.WeightsSha256;
    public string RuntimeName => "onnxruntime-cpu";
    public bool IsReady => !_disposed;
    public int OutputSampleRate => _manifest.OutputSampleRate;
    public int OutputChannels => _manifest.OutputChannels;

    public static async Task<OnnxNeuralMusicBackend> LoadAsync(
        string manifestPath,
        string trustedManifestSha256,
        IMusicPromptTensorizer tensorizer,
        int maximumConcurrentRuns = 1,
        int intraOpThreads = 0,
        CancellationToken cancellationToken = default)
    {
        ArgumentNullException.ThrowIfNull(tensorizer);
        if (maximumConcurrentRuns is < 1 or > 4)
            throw new ArgumentOutOfRangeException(nameof(maximumConcurrentRuns));
        if (intraOpThreads is < 0 or > 32)
            throw new ArgumentOutOfRangeException(nameof(intraOpThreads));
        if (string.IsNullOrWhiteSpace(trustedManifestSha256) ||
            trustedManifestSha256.Length != 64 ||
            !trustedManifestSha256.All(Uri.IsHexDigit))
            throw new ArgumentException("An out-of-band trusted manifest SHA-256 pin is required.",
                nameof(trustedManifestSha256));

        var fullManifestPath = Path.GetFullPath(manifestPath);
        var attributes = File.GetAttributes(fullManifestPath);
        if ((attributes & FileAttributes.ReparsePoint) != 0)
            throw new InvalidDataException("Model manifest must not be a symlink or reparse point.");

        var rawManifest = await File.ReadAllBytesAsync(fullManifestPath, cancellationToken);
        if (rawManifest.Length is 0 or > 1024 * 1024)
            throw new InvalidDataException("Model manifest must be between 1 byte and 1 MiB.");

        var actualManifestHash = Convert.ToHexString(SHA256.HashData(rawManifest)).ToLowerInvariant();
        if (!CryptographicOperations.FixedTimeEquals(
                Convert.FromHexString(actualManifestHash),
                Convert.FromHexString(trustedManifestSha256)))
            throw new InvalidDataException("Model manifest does not match the trusted out-of-band SHA-256 pin.");

        var validation = await NeuralModelContract.ValidateAsync(fullManifestPath, cancellationToken);
        if (!validation.Valid)
            throw new InvalidDataException("Model validation failed: " + string.Join("; ", validation.Errors));

        var manifest = JsonSerializer.Deserialize<NeuralModelManifest>(
            rawManifest,
            new JsonSerializerOptions { PropertyNameCaseInsensitive = true })
            ?? throw new InvalidDataException("Model manifest is empty.");

        if (!string.Equals(manifest.Task, "text-to-music", StringComparison.Ordinal) ||
            !string.Equals(manifest.Runtime, "onnxruntime-cpu", StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("This backend accepts only text-to-music ONNX Runtime CPU models.");

        var weightsPath = Path.GetFullPath(Path.Combine(
            Path.GetDirectoryName(fullManifestPath)!, manifest.WeightsFile));
        var options = new SessionOptions
        {
            ExecutionMode = ExecutionMode.ORT_SEQUENTIAL,
            GraphOptimizationLevel = GraphOptimizationLevel.ORT_ENABLE_ALL,
            IntraOpNumThreads = intraOpThreads == 0 ? Math.Max(1, Environment.ProcessorCount / 2) : intraOpThreads
        };

        InferenceSession? session = null;
        try
        {
            session = new InferenceSession(weightsPath, options);
            if (!session.InputMetadata.ContainsKey(manifest.InputName))
                throw new InvalidDataException($"ONNX input tensor '{manifest.InputName}' was not found.");
            if (!session.OutputMetadata.ContainsKey(manifest.OutputName))
                throw new InvalidDataException($"ONNX output tensor '{manifest.OutputName}' was not found.");

            return new OnnxNeuralMusicBackend(manifest, session, tensorizer, maximumConcurrentRuns)
            {
                ManifestSHA256 = actualManifestHash
            };
        }
        catch
        {
            session?.Dispose();
            throw;
        }
        finally
        {
            options.Dispose();
        }
    }

    public async ValueTask<float[]> GenerateAudioAsync(
        string prompt,
        int sampleRate,
        int durationSeconds,
        int seed,
        CancellationToken cancellationToken)
    {
        ObjectDisposedException.ThrowIf(_disposed, this);
        if (string.IsNullOrWhiteSpace(prompt) || prompt.Length > 4000)
            throw new ArgumentException("Prompt must contain 1..4000 characters.", nameof(prompt));
        if (sampleRate != _manifest.OutputSampleRate)
            throw new ArgumentOutOfRangeException(nameof(sampleRate),
                "Requested sample rate does not match the verified model output contract.");
        if (durationSeconds is < 1 || durationSeconds > _manifest.MaximumDurationSeconds)
            throw new ArgumentOutOfRangeException(nameof(durationSeconds),
                "Requested duration exceeds the verified model limit.");

        await _inferenceGate.WaitAsync(cancellationToken);
        try
        {
            cancellationToken.ThrowIfCancellationRequested();
            var encoded = await _tensorizer.EncodeAsync(
                prompt, sampleRate, durationSeconds, seed, cancellationToken);
            ValidateInputTensor(encoded);

            var tensor = new DenseTensor<float>(encoded.Values, encoded.Dimensions);
            var input = NamedOnnxValue.CreateFromTensor(_manifest.InputName, tensor);
            using var outputs = _session.Run(new[] { input });
            cancellationToken.ThrowIfCancellationRequested();

            var output = outputs.FirstOrDefault(value =>
                string.Equals(value.Name, _manifest.OutputName, StringComparison.Ordinal))
                ?? throw new InvalidDataException("ONNX inference did not return the declared output tensor.");

            var samples = output.AsTensor<float>().ToArray();
            var expectedSamples = checked(sampleRate * durationSeconds * _manifest.OutputChannels);
            if (samples.Length != expectedSamples)
                throw new InvalidDataException(
                    $"ONNX output length mismatch: got {samples.Length}, expected {expectedSamples} samples.");

            for (var index = 0; index < samples.Length; index++)
            {
                if (!float.IsFinite(samples[index]))
                    throw new InvalidDataException($"ONNX output contains a non-finite sample at index {index}.");
            }

            return samples;
        }
        finally
        {
            _inferenceGate.Release();
        }
    }

    private void ValidateInputTensor(MusicTensorInput input)
    {
        if (input.Values is null || input.Dimensions is null ||
            input.Dimensions.Length is < 1 or > 8 ||
            input.Values.Length is < 1 or > 16_777_216)
            throw new InvalidDataException("Prompt tensor is empty or exceeds the input limits.");

        long elementCount = 1;
        foreach (var dimension in input.Dimensions)
        {
            if (dimension is < 1 or > 16_777_216)
                throw new InvalidDataException("Prompt tensor contains an invalid dimension.");
            elementCount = checked(elementCount * dimension);
        }
        if (elementCount != input.Values.Length)
            throw new InvalidDataException("Prompt tensor dimensions do not match its data length.");

        foreach (var value in input.Values)
        {
            if (!float.IsFinite(value))
                throw new InvalidDataException("Prompt tensor contains a non-finite value.");
        }
    }

    public void Dispose()
    {
        if (_disposed)
            return;
        _disposed = true;
        _session.Dispose();
        _inferenceGate.Dispose();
    }
}
