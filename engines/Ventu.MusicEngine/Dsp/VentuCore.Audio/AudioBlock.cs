using System;

namespace VentuCore.Audio;

/// <summary>
/// A validated, interleaved block passed between offline DSP stages.
/// The spans are borrowed for the duration of one synchronous call only.
/// </summary>
public readonly ref struct AudioBlock
{
    public ReadOnlySpan<float> Input { get; }
    public Span<float> Output { get; }
    public int SampleRate { get; }
    public int Channels { get; }
    public int Frames { get; }

    public AudioBlock(
        ReadOnlySpan<float> input,
        Span<float> output,
        int sampleRate,
        int channels,
        int frames)
    {
        if (sampleRate is < 8000 or > 384000)
            throw new ArgumentOutOfRangeException(nameof(sampleRate));
        if (channels is < 1 or > 8)
            throw new ArgumentOutOfRangeException(nameof(channels));
        if (frames <= 0)
            throw new ArgumentOutOfRangeException(nameof(frames));

        var expectedSamples = checked(frames * channels);
        if (input.Length != expectedSamples || output.Length != expectedSamples)
            throw new ArgumentException("Input and output must contain exactly frames × channels samples.");

        SampleRate = sampleRate;
        Channels = channels;
        Frames = frames;
        Input = input;
        Output = output;
    }
}

/// <summary>
/// An offline processor transforms one complete block into a separate output
/// span. Implementations must not retain either span after returning.
/// </summary>
public interface IOfflineAudioProcessor
{
    string Name { get; }

    bool Process(AudioBlock block);
}
