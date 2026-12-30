using System;

namespace VentuCore.Audio;

public sealed record AudioEngineConfig(int SampleRate, int Channels)
{
    public int MaxBlockFrames { get; init; } = 1024;
    public double SaturationDrive { get; init; } = 1.18;
    public double SaturationPoint { get; init; } = 0.95;
    public double HysteresisWidth { get; init; } = 0.012;
    public double SaturationOutputGain { get; init; } = 1.0;
    public double SaturationMix { get; init; } = 0.05;
    public int SaturationOversampleFactor { get; init; } = 4;
    public double CompressorThresholdDb { get; init; } = -18.0;
    public double CompressorRatio { get; init; } = 1.8;
    public double CompressorMix { get; init; } = 0.12;
    public double CompressorAttackMs { get; init; } = 6.0;
    public double CompressorReleaseMs { get; init; } = 90.0;
}

/// <summary>
/// Ventu's C# offline audio engine. It has no device callback, driver,
/// plug-in host or live transport surface.
/// </summary>
public sealed class AudioEngine : IDisposable
{
    private readonly AudioProcessingGraph _graph;

    public AudioEngine(AudioEngineConfig config)
    {
        ArgumentNullException.ThrowIfNull(config);
        Validate(config);

        _graph = new AudioProcessingGraph(
            config.SampleRate,
            config.Channels,
            config.MaxBlockFrames,
            new IronCoreProcessor(
                config.Channels,
                config.SaturationDrive,
                config.SaturationPoint,
                config.HysteresisWidth,
                config.SaturationOutputGain,
                config.SaturationMix,
                config.SaturationOversampleFactor),
            new SpectralCompressor(
                config.SampleRate,
                config.Channels,
                config.CompressorThresholdDb,
                config.CompressorRatio,
                config.CompressorMix,
                config.CompressorAttackMs,
                config.CompressorReleaseMs));
    }

    public static AudioEngine CreateMaster(
        int sampleRate,
        int channels,
        int maxBlockFrames = 1024) =>
        new(new AudioEngineConfig(sampleRate, channels)
        {
            MaxBlockFrames = maxBlockFrames
        });

    public AudioProcessReport ProcessOffline(Span<float> interleavedSamples) =>
        _graph.ProcessOffline(interleavedSamples);

    public void Dispose() => _graph.Dispose();

    private static void Validate(AudioEngineConfig config)
    {
        if (config.SampleRate is < 8000 or > 384000)
            throw new ArgumentOutOfRangeException(nameof(config.SampleRate));
        if (config.Channels is < 1 or > 8)
            throw new ArgumentOutOfRangeException(nameof(config.Channels));
        if (config.MaxBlockFrames is < 1 or > 65536)
            throw new ArgumentOutOfRangeException(nameof(config.MaxBlockFrames));
        if (!double.IsFinite(config.SaturationDrive) ||
            config.SaturationDrive is < 0.1 or > 8.0)
            throw new ArgumentOutOfRangeException(nameof(config.SaturationDrive));
        if (!double.IsFinite(config.SaturationPoint) ||
            config.SaturationPoint is < 0.1 or > 4.0)
            throw new ArgumentOutOfRangeException(nameof(config.SaturationPoint));
        if (!double.IsFinite(config.HysteresisWidth) ||
            config.HysteresisWidth is < 0.0 or > 0.5)
            throw new ArgumentOutOfRangeException(nameof(config.HysteresisWidth));
        if (!double.IsFinite(config.SaturationOutputGain) ||
            config.SaturationOutputGain is < 0.0 or > 2.0)
            throw new ArgumentOutOfRangeException(nameof(config.SaturationOutputGain));
        if (!double.IsFinite(config.SaturationMix) ||
            config.SaturationMix is < 0.0 or > 1.0)
            throw new ArgumentOutOfRangeException(nameof(config.SaturationMix));
        if (config.SaturationOversampleFactor is not (4 or 8))
            throw new ArgumentOutOfRangeException(nameof(config.SaturationOversampleFactor));
        if (!double.IsFinite(config.CompressorThresholdDb) ||
            config.CompressorThresholdDb is < -60.0 or > 0.0)
            throw new ArgumentOutOfRangeException(nameof(config.CompressorThresholdDb));
        if (!double.IsFinite(config.CompressorRatio) ||
            config.CompressorRatio is < 1.0 or > 20.0)
            throw new ArgumentOutOfRangeException(nameof(config.CompressorRatio));
        if (!double.IsFinite(config.CompressorMix) ||
            config.CompressorMix is < 0.0 or > 1.0)
            throw new ArgumentOutOfRangeException(nameof(config.CompressorMix));
        if (!double.IsFinite(config.CompressorAttackMs) ||
            config.CompressorAttackMs is < 1.0 or > 200.0)
            throw new ArgumentOutOfRangeException(nameof(config.CompressorAttackMs));
        if (!double.IsFinite(config.CompressorReleaseMs) ||
            config.CompressorReleaseMs is < 5.0 or > 2000.0)
            throw new ArgumentOutOfRangeException(nameof(config.CompressorReleaseMs));
    }
}
