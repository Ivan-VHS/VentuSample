const std = @import("std");

const max_samples: usize = 40_000_000;

export fn ivhs_ventusample_zig_abi_version() callconv(.c) u32 {
    return 1;
}

/// Bounded RMS calculation for interleaved mono sample windows.
/// Status: 0 success, 1 null pointer, 2 empty input, 3 non-finite sample, 4 limit exceeded.
export fn ivhs_ventusample_rms_f32(
    samples: ?[*]const f32,
    count: usize,
    out: ?*f32,
) callconv(.c) u8 {
    const destination = out orelse return 1;
    if (count == 0) return 2;
    if (count > max_samples) return 4;
    const input = samples orelse return 1;

    var sum_squares: f64 = 0;
    for (0..count) |index| {
        const sample: f64 = @floatCast(input[index]);
        if (!std.math.isFinite(sample)) return 3;
        sum_squares += sample * sample;
    }

    const mean_square = sum_squares / @as(f64, @floatFromInt(count));
    destination.* = @floatCast(@sqrt(mean_square));
    return 0;
}

/// Double-precision RMS over an interleaved float32 window. Four independent
/// vector lanes keep the accumulator in f64 while allowing target SIMD lowering.
/// Status: 0 success, 1 null pointer, 2 empty input, 3 non-finite sample, 4 limit exceeded.
export fn ivhs_ventusample_rms_f64(
    samples: ?[*]const f32,
    count: usize,
    out: ?*f64,
) callconv(.c) u8 {
    const destination = out orelse return 1;
    if (count == 0) return 2;
    if (count > max_samples) return 4;
    const input = samples orelse return 1;

    var lanes: @Vector(4, f64) = @splat(0.0);
    var index: usize = 0;
    while (index + 4 <= count) : (index += 4) {
        const a: f64 = @floatCast(input[index]);
        const b: f64 = @floatCast(input[index + 1]);
        const c: f64 = @floatCast(input[index + 2]);
        const d: f64 = @floatCast(input[index + 3]);
        if (!std.math.isFinite(a) or !std.math.isFinite(b) or
            !std.math.isFinite(c) or !std.math.isFinite(d)) return 3;
        const values: @Vector(4, f64) = .{ a, b, c, d };
        lanes += values * values;
    }

    var sum_squares: f64 = @reduce(.Add, lanes);
    while (index < count) : (index += 1) {
        const sample: f64 = @floatCast(input[index]);
        if (!std.math.isFinite(sample)) return 3;
        sum_squares += sample * sample;
    }

    const mean_square = sum_squares / @as(f64, @floatFromInt(count));
    destination.* = @sqrt(mean_square);
    return 0;
}

test "RMS is deterministic for a fixed sample window" {
    const samples = [_]f32{ 3.0, -4.0 };
    var result: f32 = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_ventusample_rms_f32(&samples, samples.len, &result));
    try std.testing.expectApproxEqAbs(@as(f32, 3.5355339), result, 0.0001);
}

test "double-precision vector RMS preserves a wider result" {
    const samples = [_]f32{ 0.1, 0.2, -0.3, 0.4, -0.5 };
    var result: f64 = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_ventusample_rms_f64(&samples, samples.len, &result));
    const expected = @sqrt((@as(f64, 0.01) + 0.04 + 0.09 + 0.16 + 0.25) / 5.0);
    try std.testing.expectApproxEqAbs(expected, result, 0.0000001);
    try std.testing.expectEqual(@as(u8, 2), ivhs_ventusample_rms_f64(null, 0, &result));
    try std.testing.expectEqual(@as(u8, 1), ivhs_ventusample_rms_f64(null, 1, null));
}

test "RMS rejects unbounded and empty windows" {
    var result: f32 = -1;
    try std.testing.expectEqual(@as(u8, 2), ivhs_ventusample_rms_f32(null, 0, &result));
    try std.testing.expectEqual(@as(u8, 4), ivhs_ventusample_rms_f32(null, max_samples + 1, &result));
    try std.testing.expectEqual(@as(u8, 1), ivhs_ventusample_rms_f32(null, 1, null));
}
