const std = @import("std");

const max_samples: usize = 4 * 1024 * 1024;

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

test "RMS is deterministic for a fixed sample window" {
    const samples = [_]f32{ 3.0, -4.0 };
    var result: f32 = 0;
    try std.testing.expectEqual(@as(u8, 0), ivhs_ventusample_rms_f32(&samples, samples.len, &result));
    try std.testing.expectApproxEqAbs(@as(f32, 3.5355339), result, 0.0001);
}

test "RMS rejects unbounded and empty windows" {
    var result: f32 = -1;
    try std.testing.expectEqual(@as(u8, 2), ivhs_ventusample_rms_f32(null, 0, &result));
    try std.testing.expectEqual(@as(u8, 4), ivhs_ventusample_rms_f32(null, max_samples + 1, &result));
    try std.testing.expectEqual(@as(u8, 1), ivhs_ventusample_rms_f32(null, 1, null));
}
