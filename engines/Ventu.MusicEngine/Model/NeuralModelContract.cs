using System.Security.Cryptography;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace Ventu.MusicEngine.Model;

public sealed record NeuralModelManifest
{
    public string Contract { get; init; } = "ventu.music-model.v1";
    public string ModelId { get; init; } = "";
    public string Version { get; init; } = "";
    public string Format { get; init; } = "";
    public string WeightsFile { get; init; } = "";
    public string WeightsSha256 { get; init; } = "";
    public string License { get; init; } = "";
    public string DatasetProvenance { get; init; } = "";
    public string Runtime { get; init; } = "";
    public string Task { get; init; } = "text-to-music";
    public string InputName { get; init; } = "";
    public string OutputName { get; init; } = "";
    public int OutputSampleRate { get; init; } = 48000;
    public int OutputChannels { get; init; } = 2;
    public long MaximumMemoryBytes { get; init; }
    public int MaximumDurationSeconds { get; init; }
}

public sealed record ModelValidationResult(bool Valid, IReadOnlyList<string> Errors);

public interface INeuralMusicBackend
{
    string ModelId { get; }
    string ModelVersion { get; }
    string ManifestSHA256 { get; }
    string WeightsSHA256 { get; }
    string RuntimeName { get; }
    bool IsReady { get; }
    int OutputSampleRate { get; }
    int OutputChannels { get; }
    ValueTask<float[]> GenerateAudioAsync(
        string prompt, int sampleRate, int durationSeconds, int seed,
        CancellationToken cancellationToken);
}

public static class NeuralModelContract
{
    private static bool ContainsReparsePoint(string rootDirectory, string relativePath)
    {
        var currentPath = Path.GetFullPath(rootDirectory);
        var segments = relativePath.Split(
            [Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar],
            StringSplitOptions.RemoveEmptyEntries);

        foreach (var segment in segments)
        {
            currentPath = Path.Combine(currentPath, segment);
            FileAttributes attributes;
            try
            {
                attributes = File.GetAttributes(currentPath);
            }
            catch (FileNotFoundException)
            {
                return false;
            }
            catch (DirectoryNotFoundException)
            {
                return false;
            }
            catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
            {
                // An uninspectable path is not safe to use as a model artifact.
                return true;
            }

            if ((attributes & FileAttributes.ReparsePoint) != 0)
                return true;
        }

        return false;
    }

    public static async Task<ModelValidationResult> ValidateAsync(
        string manifestPath, CancellationToken cancellationToken = default)
    {
        var errors = new List<string>();
        if (!File.Exists(manifestPath))
            return new ModelValidationResult(false, ["Model manifest does not exist."]);

        NeuralModelManifest? manifest;
        try
        {
            await using var input = File.OpenRead(manifestPath);
            manifest = await JsonSerializer.DeserializeAsync<NeuralModelManifest>(input,
                new JsonSerializerOptions { PropertyNameCaseInsensitive = true },
                cancellationToken);
        }
        catch (Exception exception) when (exception is IOException or JsonException)
        {
            return new ModelValidationResult(false, [$"Manifest cannot be read: {exception.Message}"]);
        }

        if (manifest is null || manifest.Contract != "ventu.music-model.v1")
            errors.Add("Unsupported model contract.");
        if (string.IsNullOrWhiteSpace(manifest?.ModelId) || manifest.ModelId.Length > 128)
            errors.Add("ModelId is missing or exceeds 128 characters.");
        if (string.IsNullOrWhiteSpace(manifest?.Version) || manifest.Version.Length > 48)
            errors.Add("Model version is missing or invalid.");
        if (!string.Equals(manifest?.Format, "onnx", StringComparison.OrdinalIgnoreCase))
            errors.Add("Only ONNX model artifacts are accepted by this manifest contract.");
        if (string.IsNullOrWhiteSpace(manifest?.License) ||
            string.IsNullOrWhiteSpace(manifest?.DatasetProvenance))
            errors.Add("Model licence and dataset provenance are mandatory.");
        if (manifest?.Task == "text-to-music")
        {
            if (!string.Equals(manifest.Runtime, "onnxruntime-cpu", StringComparison.OrdinalIgnoreCase))
                errors.Add("Text-to-music model must declare the supported onnxruntime-cpu runtime.");
            if (string.IsNullOrWhiteSpace(manifest.InputName) || manifest.InputName.Length > 128 ||
                string.IsNullOrWhiteSpace(manifest.OutputName) || manifest.OutputName.Length > 128)
                errors.Add("Text-to-music input and output tensor names are mandatory.");
            if (manifest.OutputSampleRate is not (44100 or 48000 or 96000))
                errors.Add("Text-to-music output sample rate must be 44100, 48000 or 96000 Hz.");
            if (manifest.OutputChannels is not (1 or 2))
                errors.Add("Text-to-music output channels must be one or two.");
        }
        if (manifest?.MaximumMemoryBytes is <= 0 or > 68_719_476_736L)
            errors.Add("MaximumMemoryBytes must be between 1 and 64 GiB.");
        if (manifest?.MaximumDurationSeconds is < 1 or > 120)
            errors.Add("MaximumDurationSeconds must be between 1 and 120 seconds.");
        if (manifest is null || errors.Count > 0)
            return new ModelValidationResult(false, errors);

        if (Path.IsPathRooted(manifest.WeightsFile) ||
            manifest.WeightsFile.Contains("..", StringComparison.Ordinal) ||
            manifest.WeightsFile.Contains('\\'))
            errors.Add("WeightsFile must be a relative path inside the model directory.");

        var weightsPath = Path.GetFullPath(Path.Combine(
            Path.GetDirectoryName(Path.GetFullPath(manifestPath))!, manifest.WeightsFile));
        var modelDirectory = Path.GetFullPath(Path.GetDirectoryName(Path.GetFullPath(manifestPath))!);
        if (!weightsPath.StartsWith(modelDirectory + Path.DirectorySeparatorChar,
                OperatingSystem.IsWindows() ? StringComparison.OrdinalIgnoreCase : StringComparison.Ordinal))
            errors.Add("WeightsFile resolves outside its model directory.");
        if (ContainsReparsePoint(modelDirectory, manifest.WeightsFile))
            errors.Add("WeightsFile must not traverse symbolic links or filesystem reparse points.");
        if (!File.Exists(weightsPath))
            errors.Add("Model weights file is missing.");
        else
        {
            await using var stream = File.OpenRead(weightsPath);
            var hash = Convert.ToHexString(await SHA256.HashDataAsync(stream, cancellationToken))
                .ToLowerInvariant();
            if (!string.Equals(hash, manifest.WeightsSha256, StringComparison.OrdinalIgnoreCase))
                errors.Add("Model weights SHA-256 does not match the manifest.");
        }

        return new ModelValidationResult(errors.Count == 0, errors);
    }
}
