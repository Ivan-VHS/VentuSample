namespace Ventu.MusicEngine.Audio;

public sealed class RenderedSong
{
    public required int SampleRate { get; init; }
    public required int Frames { get; init; }
    public required IReadOnlyDictionary<string, float[]> Stems { get; init; }
    public required float[] MasterInterleaved { get; init; }
    public required double Peak { get; init; }
    public required double TruePeak { get; init; }
    public double DurationSeconds => (double)Frames / SampleRate;
}
