using System.Collections.Concurrent;
using System.Threading;

namespace VentuCore.Audio;

/// <summary>
/// A bounded pool for the two scratch buffers used by the offline graph.
/// This is not a real-time allocator or a lock-free callback guarantee.
/// </summary>
internal sealed class SignalVault : IDisposable
{
    private readonly ConcurrentBag<float[]> _available = new();
    private readonly int _sampleCapacity;
    private int _disposed;

    public SignalVault(int sampleCapacity, int bufferCount)
    {
        if (sampleCapacity <= 0)
            throw new ArgumentOutOfRangeException(nameof(sampleCapacity));
        if (bufferCount < 2)
            throw new ArgumentOutOfRangeException(nameof(bufferCount));

        _sampleCapacity = sampleCapacity;
        for (var index = 0; index < bufferCount; index++)
            _available.Add(new float[sampleCapacity]);
    }

    public float[] Rent()
    {
        ObjectDisposedException.ThrowIf(Volatile.Read(ref _disposed) != 0, this);
        if (!_available.TryTake(out var buffer))
            throw new InvalidOperationException("The offline DSP scratch-buffer pool is exhausted.");
        return buffer;
    }

    public void Return(float[] buffer)
    {
        ArgumentNullException.ThrowIfNull(buffer);
        if (buffer.Length != _sampleCapacity)
            throw new ArgumentException("A buffer from another pool cannot be returned.", nameof(buffer));

        if (Volatile.Read(ref _disposed) == 0)
            _available.Add(buffer);
    }

    public void Dispose()
    {
        if (Interlocked.Exchange(ref _disposed, 1) != 0)
            return;

        while (_available.TryTake(out _))
        {
        }
    }
}
