using System;

namespace VentuCore.Audio;

/// <summary>
/// Four/eight-times oversampled, hysteresis-informed soft saturation.
/// The memory term is a compact audio model, not a physical Jiles–Atherton
/// transformer simulation.
/// </summary>
public sealed class IronCoreProcessor : IOfflineAudioProcessor
{
    private readonly int _channels;
    private readonly int _oversampleFactor;
    private readonly double _drive;
    private readonly double _saturationPoint;
    private readonly double _hysteresisWidth;
    private readonly double _outputGain;
    private readonly double _wet;
    private readonly double _memoryCoefficient;
    private readonly double _normalizer;
    private readonly double[] _phaseWeights;
    private readonly double[] _previousInput;
    private readonly double[] _magnetization;

    public string Name => "IronCore oversampled saturation";

    public IronCoreProcessor(
        int channels,
        double drive = 1.18,
        double saturationPoint = 0.95,
        double hysteresisWidth = 0.012,
        double outputGain = 1.0,
        double wet = 0.05,
        int oversampleFactor = 4)
    {
        if (channels is < 1 or > 8)
            throw new ArgumentOutOfRangeException(nameof(channels));
        if (!double.IsFinite(drive) || drive is < 0.1 or > 8.0)
            throw new ArgumentOutOfRangeException(nameof(drive));
        if (!double.IsFinite(saturationPoint) || saturationPoint is < 0.1 or > 4.0)
            throw new ArgumentOutOfRangeException(nameof(saturationPoint));
        if (!double.IsFinite(hysteresisWidth) || hysteresisWidth is < 0.0 or > 0.5)
            throw new ArgumentOutOfRangeException(nameof(hysteresisWidth));
        if (!double.IsFinite(outputGain) || outputGain is < 0.0 or > 2.0)
            throw new ArgumentOutOfRangeException(nameof(outputGain));
        if (!double.IsFinite(wet) || wet is < 0.0 or > 1.0)
            throw new ArgumentOutOfRangeException(nameof(wet));
        if (oversampleFactor is not (4 or 8))
            throw new ArgumentOutOfRangeException(nameof(oversampleFactor));

        _channels = channels;
        _oversampleFactor = oversampleFactor;
        _drive = drive;
        _saturationPoint = saturationPoint;
        _hysteresisWidth = hysteresisWidth;
        _outputGain = outputGain;
        _wet = wet;
        _memoryCoefficient = oversampleFactor == 8 ? 0.075 : 0.14;
        _normalizer = FastMath.Tanh((float)(drive / saturationPoint));
        _previousInput = new double[channels];
        _magnetization = new double[channels];
        _phaseWeights = oversampleFactor == 4
            ? [0.125, 0.375, 0.375, 0.125]
            : [1.0 / 128.0, 7.0 / 128.0, 21.0 / 128.0, 35.0 / 128.0,
               35.0 / 128.0, 21.0 / 128.0, 7.0 / 128.0, 1.0 / 128.0];
    }

    public bool Process(AudioBlock block)
    {
        if (block.Channels != _channels)
            return false;

        for (var frame = 0; frame < block.Frames; frame++)
        {
            var frameOffset = frame * _channels;
            for (var channel = 0; channel < _channels; channel++)
            {
                var index = frameOffset + channel;
                var dry = (double)block.Input[index];
                if (!double.IsFinite(dry))
                    return false;

                var previous = _previousInput[channel];
                var memory = _magnetization[channel];
                var shaped = 0.0;

                for (var phase = 0; phase < _oversampleFactor; phase++)
                {
                    var fraction = (double)(phase + 1) / _oversampleFactor;
                    var interpolated = previous + (dry - previous) * fraction;
                    memory += _memoryCoefficient * (interpolated - memory);

                    var driven = (interpolated * _drive +
                                  memory * _hysteresisWidth) / _saturationPoint;
                    var saturated = FastMath.Tanh((float)driven);
                    shaped += saturated * _phaseWeights[phase];
                }

                var normalized = shaped * _saturationPoint /
                                 Math.Max(_normalizer, 1.0e-9) * _outputGain;
                var output = dry * (1.0 - _wet) + normalized * _wet;
                if (!double.IsFinite(output) || Math.Abs(output) > float.MaxValue)
                    return false;

                block.Output[index] = (float)output;
                _previousInput[channel] = dry;
                _magnetization[channel] = memory;
            }
        }

        return true;
    }
}
