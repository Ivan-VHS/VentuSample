using System;
using System.Numerics;
using System.Runtime.CompilerServices;

namespace VentuCore.Audio;

/// <summary>Small deterministic math helpers used by the offline DSP stages.</summary>
public static class FastMath
{
    [MethodImpl(MethodImplOptions.AggressiveInlining)]
    public static float Tanh(float value)
    {
        if (!float.IsFinite(value))
            return float.NaN;

        var absolute = MathF.Abs(value);
        if (absolute >= 4.97f)
            return MathF.CopySign(1.0f, value);

        var squared = value * value;
        var numerator = value * (135135.0f +
            squared * (17325.0f + squared * (378.0f + squared)));
        var denominator = 135135.0f +
            squared * (62370.0f + squared * (3150.0f + squared * 28.0f));
        return numerator / denominator;
    }

    [MethodImpl(MethodImplOptions.AggressiveOptimization)]
    public static void MultiplyInPlace(Span<float> samples, float scalar)
    {
        if (!float.IsFinite(scalar))
            throw new ArgumentOutOfRangeException(nameof(scalar));

        var index = 0;
        if (Vector.IsHardwareAccelerated && samples.Length >= Vector<float>.Count)
        {
            var multiplier = new Vector<float>(scalar);
            for (; index <= samples.Length - Vector<float>.Count; index += Vector<float>.Count)
            {
                var values = new Vector<float>(samples.Slice(index));
                (values * multiplier).CopyTo(samples.Slice(index));
            }
        }

        for (; index < samples.Length; index++)
            samples[index] *= scalar;
    }
}
