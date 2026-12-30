using System;

namespace VentuCore.Audio;

/// <summary>
/// Eight-band offline compressor built from cascaded Linkwitz–Riley fourth-order
/// crossovers. The detector links channels and applies a modest adjacent-band
/// spreading term to approximate spectral masking.
/// </summary>
public sealed class SpectralCompressor : IOfflineAudioProcessor
{
    public const int BandCount = 8;
    public const int CrossoverCount = BandCount - 1;

    private static readonly double[] ThresholdOffsetsDb =
        [0.0, 0.5, 0.75, 0.5, 0.0, -0.5, -1.0, -1.5];

    private static readonly double[] RatioOffsets =
        [-0.2, -0.1, 0.0, 0.1, 0.15, 0.1, 0.0, -0.1];

    private readonly int _sampleRate;
    private readonly int _channels;
    private readonly double _wet;
    private readonly LinkwitzRileySplit[] _crossovers;
    private readonly double[] _thresholds;
    private readonly double[] _ratios;
    private readonly double[] _envelopes = new double[BandCount];
    private readonly double[] _gains = new double[BandCount];
    private readonly double[] _frameBands;
    private readonly double _detectorAttack;
    private readonly double _detectorRelease;
    private readonly double _gainAttack;
    private readonly double _gainRelease;

    public string Name => "Eight-band spectral compressor";

    public SpectralCompressor(
        int sampleRate,
        int channels,
        double thresholdDb = -18.0,
        double ratio = 1.8,
        double wet = 0.12,
        double attackMs = 6.0,
        double releaseMs = 90.0)
    {
        if (sampleRate is < 8000 or > 384000)
            throw new ArgumentOutOfRangeException(nameof(sampleRate));
        if (channels is < 1 or > 8)
            throw new ArgumentOutOfRangeException(nameof(channels));
        if (!double.IsFinite(thresholdDb) || thresholdDb is < -60.0 or > 0.0)
            throw new ArgumentOutOfRangeException(nameof(thresholdDb));
        if (!double.IsFinite(ratio) || ratio is < 1.0 or > 20.0)
            throw new ArgumentOutOfRangeException(nameof(ratio));
        if (!double.IsFinite(wet) || wet is < 0.0 or > 1.0)
            throw new ArgumentOutOfRangeException(nameof(wet));
        if (!double.IsFinite(attackMs) || attackMs is < 1.0 or > 200.0)
            throw new ArgumentOutOfRangeException(nameof(attackMs));
        if (!double.IsFinite(releaseMs) || releaseMs is < 5.0 or > 2000.0)
            throw new ArgumentOutOfRangeException(nameof(releaseMs));

        _sampleRate = sampleRate;
        _channels = channels;
        _wet = wet;
        _frameBands = new double[BandCount * channels];
        _thresholds = new double[BandCount];
        _ratios = new double[BandCount];

        var lowestCrossover = 45.0;
        var highestCrossover = Math.Min(16000.0, sampleRate * 0.42);
        _crossovers = new LinkwitzRileySplit[CrossoverCount];
        for (var index = 0; index < CrossoverCount; index++)
        {
            var position = (double)(index + 1) / CrossoverCount;
            var frequency = lowestCrossover *
                Math.Pow(highestCrossover / lowestCrossover, position);
            _crossovers[index] = new LinkwitzRileySplit(sampleRate, channels, frequency);
        }

        for (var band = 0; band < BandCount; band++)
        {
            _thresholds[band] = Math.Pow(10.0,
                (thresholdDb + ThresholdOffsetsDb[band]) / 20.0);
            _ratios[band] = Math.Clamp(ratio + RatioOffsets[band], 1.0, 20.0);
            _gains[band] = 1.0;
        }

        _detectorAttack = OnePoleCoefficient(attackMs, sampleRate);
        _detectorRelease = OnePoleCoefficient(releaseMs, sampleRate);
        _gainAttack = OnePoleCoefficient(attackMs, sampleRate);
        _gainRelease = OnePoleCoefficient(releaseMs, sampleRate);
    }

    public bool Process(AudioBlock block)
    {
        if (block.SampleRate != _sampleRate || block.Channels != _channels)
            return false;

        if (_wet == 0.0)
        {
            block.Input.CopyTo(block.Output);
            return true;
        }

        for (var frame = 0; frame < block.Frames; frame++)
        {
            var frameOffset = frame * _channels;

            for (var channel = 0; channel < _channels; channel++)
            {
                var value = (double)block.Input[frameOffset + channel];
                if (!double.IsFinite(value))
                    return false;

                for (var crossover = 0; crossover < CrossoverCount; crossover++)
                {
                    _crossovers[crossover].Process(
                        value, channel, out var low, out var high);
                    _frameBands[crossover * _channels + channel] = low;
                    value = high;
                }

                _frameBands[(BandCount - 1) * _channels + channel] = value;
            }

            for (var band = 0; band < BandCount; band++)
            {
                var detector = 0.0;
                for (var channel = 0; channel < _channels; channel++)
                {
                    detector = Math.Max(detector,
                        Math.Abs(_frameBands[band * _channels + channel]));
                }

                var coefficient = detector > _envelopes[band]
                    ? _detectorAttack : _detectorRelease;
                _envelopes[band] += coefficient * (detector - _envelopes[band]);
            }

            for (var band = 0; band < BandCount; band++)
            {
                var maskedLevel = _envelopes[band];
                if (band > 0)
                    maskedLevel += _envelopes[band - 1] * 0.08;
                if (band + 1 < BandCount)
                    maskedLevel += _envelopes[band + 1] * 0.08;

                var targetGain = maskedLevel > _thresholds[band]
                    ? Math.Pow(_thresholds[band] /
                               Math.Max(maskedLevel, 1.0e-12),
                        1.0 - 1.0 / _ratios[band])
                    : 1.0;
                var smoothing = targetGain < _gains[band]
                    ? _gainAttack : _gainRelease;
                _gains[band] += smoothing * (targetGain - _gains[band]);
            }

            for (var channel = 0; channel < _channels; channel++)
            {
                var compressed = 0.0;
                for (var band = 0; band < BandCount; band++)
                {
                    compressed += _frameBands[band * _channels + channel] *
                                  _gains[band];
                }

                var index = frameOffset + channel;
                var dry = (double)block.Input[index];
                var output = dry * (1.0 - _wet) + compressed * _wet;
                if (!double.IsFinite(output) || Math.Abs(output) > float.MaxValue)
                    return false;

                block.Output[index] = (float)output;
            }
        }

        return true;
    }

    private static double OnePoleCoefficient(double milliseconds, int sampleRate)
    {
        var seconds = milliseconds / 1000.0;
        return 1.0 - Math.Exp(-1.0 / (seconds * sampleRate));
    }

    private sealed class LinkwitzRileySplit
    {
        private readonly Biquad[] _lowFirst;
        private readonly Biquad[] _lowSecond;
        private readonly Biquad[] _highFirst;
        private readonly Biquad[] _highSecond;

        public LinkwitzRileySplit(int sampleRate, int channels, double cutoff)
        {
            _lowFirst = new Biquad[channels];
            _lowSecond = new Biquad[channels];
            _highFirst = new Biquad[channels];
            _highSecond = new Biquad[channels];

            for (var channel = 0; channel < channels; channel++)
            {
                _lowFirst[channel] = Biquad.Create(sampleRate, cutoff, lowPass: true);
                _lowSecond[channel] = Biquad.Create(sampleRate, cutoff, lowPass: true);
                _highFirst[channel] = Biquad.Create(sampleRate, cutoff, lowPass: false);
                _highSecond[channel] = Biquad.Create(sampleRate, cutoff, lowPass: false);
            }
        }

        public void Process(double input, int channel, out double low, out double high)
        {
            low = _lowFirst[channel].Process(input);
            low = _lowSecond[channel].Process(low);
            high = _highFirst[channel].Process(input);
            high = _highSecond[channel].Process(high);
        }
    }

    private struct Biquad
    {
        private readonly double _b0;
        private readonly double _b1;
        private readonly double _b2;
        private readonly double _a1;
        private readonly double _a2;
        private double _state1;
        private double _state2;

        private Biquad(
            double b0, double b1, double b2, double a1, double a2)
        {
            _b0 = b0;
            _b1 = b1;
            _b2 = b2;
            _a1 = a1;
            _a2 = a2;
            _state1 = 0.0;
            _state2 = 0.0;
        }

        public static Biquad Create(int sampleRate, double cutoff, bool lowPass)
        {
            const double q = 0.7071067811865476;
            var omega = 2.0 * Math.PI * cutoff / sampleRate;
            var cosine = Math.Cos(omega);
            var sine = Math.Sin(omega);
            var alpha = sine / (2.0 * q);
            var a0 = 1.0 + alpha;

            if (lowPass)
            {
                return new Biquad(
                    (1.0 - cosine) * 0.5 / a0,
                    (1.0 - cosine) / a0,
                    (1.0 - cosine) * 0.5 / a0,
                    -2.0 * cosine / a0,
                    (1.0 - alpha) / a0);
            }

            return new Biquad(
                (1.0 + cosine) * 0.5 / a0,
                -(1.0 + cosine) / a0,
                (1.0 + cosine) * 0.5 / a0,
                -2.0 * cosine / a0,
                (1.0 - alpha) / a0);
        }

        public double Process(double input)
        {
            var output = _b0 * input + _state1;
            _state1 = _b1 * input - _a1 * output + _state2;
            _state2 = _b2 * input - _a2 * output;
            return output;
        }
    }
}
