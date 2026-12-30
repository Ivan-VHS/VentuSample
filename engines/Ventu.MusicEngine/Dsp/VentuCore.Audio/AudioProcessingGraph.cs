using System;
using System.Threading;

namespace VentuCore.Audio;

public readonly record struct AudioProcessReport(
    bool Success,
    string Message,
    int Frames,
    int BlocksProcessed);

/// <summary>
/// Runs a validated offline processor sequence through two bounded scratch
/// buffers. Each block is committed only after every stage succeeds.
/// </summary>
public sealed class AudioProcessingGraph : IDisposable
{
    private readonly int _sampleRate;
    private readonly int _channels;
    private readonly int _maxBlockFrames;
    private readonly IOfflineAudioProcessor[] _processors;
    private readonly SignalVault _vault;
    // 0 = idle, 1 = processing, 2 = disposed.
    private int _state;

    public AudioProcessingGraph(
        int sampleRate,
        int channels,
        int maxBlockFrames,
        params IOfflineAudioProcessor[] processors)
    {
        if (sampleRate is < 8000 or > 384000)
            throw new ArgumentOutOfRangeException(nameof(sampleRate));
        if (channels is < 1 or > 8)
            throw new ArgumentOutOfRangeException(nameof(channels));
        if (maxBlockFrames is < 1 or > 65536)
            throw new ArgumentOutOfRangeException(nameof(maxBlockFrames));
        ArgumentNullException.ThrowIfNull(processors);
        if (processors.Length == 0 || Array.Exists(processors, processor => processor is null))
            throw new ArgumentException("The processing graph requires valid processor stages.", nameof(processors));

        _sampleRate = sampleRate;
        _channels = channels;
        _maxBlockFrames = maxBlockFrames;
        _processors = (IOfflineAudioProcessor[])processors.Clone();
        _vault = new SignalVault(checked(maxBlockFrames * channels), bufferCount: 2);
    }

    public AudioProcessReport ProcessOffline(Span<float> interleavedSamples)
    {
        if (Interlocked.CompareExchange(ref _state, 1, 0) != 0)
        {
            return new AudioProcessReport(
                false, "The graph is busy or has already been disposed.", 0, 0);
        }

        try
        {
            if (interleavedSamples.Length % _channels != 0)
                return new AudioProcessReport(
                    false, "The input does not contain complete interleaved frames.", 0, 0);

            for (var index = 0; index < interleavedSamples.Length; index++)
            {
                if (!float.IsFinite(interleavedSamples[index]))
                    return new AudioProcessReport(
                        false, "The input contains a NaN or infinite sample.", 0, 0);
            }

            var totalFrames = interleavedSamples.Length / _channels;
            if (totalFrames == 0)
                return new AudioProcessReport(true, "Empty offline buffer.", 0, 0);

            var blocksProcessed = 0;
            for (var firstFrame = 0; firstFrame < totalFrames;)
            {
                var frames = Math.Min(_maxBlockFrames, totalFrames - firstFrame);
                var sampleOffset = checked(firstFrame * _channels);
                var sampleCount = checked(frames * _channels);
                var targetSamples = interleavedSamples.Slice(sampleOffset, sampleCount);

                float[]? firstBuffer = null;
                float[]? secondBuffer = null;
                try
                {
                    firstBuffer = _vault.Rent();
                    secondBuffer = _vault.Rent();
                    var first = firstBuffer;
                    var second = secondBuffer;
                    targetSamples.CopyTo(first);

                    float[] current = first;
                    float[] next = second;

                    foreach (var processor in _processors)
                    {
                        var block = new AudioBlock(
                            current.AsSpan(0, sampleCount),
                            next.AsSpan(0, sampleCount),
                            _sampleRate,
                            _channels,
                            frames);

                        if (!processor.Process(block))
                        {
                            return new AudioProcessReport(
                                false,
                                $"DSP stage '{processor.Name}' rejected the block.",
                                firstFrame,
                                blocksProcessed);
                        }

                        for (var index = 0; index < sampleCount; index++)
                        {
                            if (!float.IsFinite(next[index]))
                            {
                                return new AudioProcessReport(
                                    false,
                                    $"DSP stage '{processor.Name}' produced a non-finite sample.",
                                    firstFrame,
                                    blocksProcessed);
                            }
                        }

                        (current, next) = (next, current);
                    }

                    current.AsSpan(0, sampleCount).CopyTo(targetSamples);
                    blocksProcessed++;
                }
                finally
                {
                    if (firstBuffer is not null)
                        _vault.Return(firstBuffer);
                    if (secondBuffer is not null)
                        _vault.Return(secondBuffer);
                }

                firstFrame += frames;
            }

            return new AudioProcessReport(
                true, "Offline DSP graph processed successfully.", totalFrames, blocksProcessed);
        }
        catch (Exception exception) when (exception is not OutOfMemoryException)
        {
            return new AudioProcessReport(
                false, $"Offline DSP processing failed: {exception.Message}", 0, 0);
        }
        finally
        {
            Interlocked.CompareExchange(ref _state, 0, 1);
        }
    }

    public void Dispose()
    {
        var previous = Interlocked.CompareExchange(ref _state, 2, 0);
        if (previous == 2)
            return;
        if (previous != 0)
            throw new InvalidOperationException("The DSP graph cannot be disposed while processing.");

        _vault.Dispose();
    }
}
