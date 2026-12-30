namespace Ventu.MusicEngine.Contracts;

public sealed record GenerationRequest
{
    public string Prompt { get; init; } = "cinematic modern trap with soulful harmony";
    public string Lyrics { get; init; } = "";
    public string Style { get; init; } = "modern trap";
    public string Mood { get; init; } = "cinematic";
    public string Key { get; init; } = "D minor";
    public int TempoBpm { get; init; } = 93;
    public int DurationSeconds { get; init; } = 45;
    public int SampleRate { get; init; } = 48000;
    public int Seed { get; init; } = 2500;
    public bool GenerateVocals { get; init; } = true;
    public bool ExportStems { get; init; } = true;
    public bool ExportMidi { get; init; } = true;
    public bool ExportPcm24 { get; init; } = true;
    public string OutputDirectory { get; init; } = "VentuSong";
    public double MasterCeilingDbfs { get; init; } = -1.0;

    // Offline master DSP controls. Defaults are intentionally restrained.
    public int DspMaxBlockFrames { get; init; } = 1024;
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

    public IReadOnlyList<string> Validate()
    {
        var errors = new List<string>();
        if (string.IsNullOrWhiteSpace(Prompt) || Prompt.Length > 4000)
            errors.Add("Prompt must contain 1..4000 characters.");
        if (Style.Length > 80 || Mood.Length > 80 || Key.Length > 32)
            errors.Add("Style, mood or key exceeds its length limit.");
        if (TempoBpm is < 55 or > 190)
            errors.Add("TempoBpm must be between 55 and 190.");
        if (DurationSeconds is < 8 or > 120)
            errors.Add("DurationSeconds must be between 8 and 120.");
        if (SampleRate is not (44100 or 48000 or 96000))
            errors.Add("SampleRate must be 44100, 48000 or 96000 Hz.");
        if (Lyrics.Length > 12000)
            errors.Add("Lyrics must not exceed 12000 characters.");
        if (!double.IsFinite(MasterCeilingDbfs) || MasterCeilingDbfs is < -12.0 or > -0.1)
            errors.Add("MasterCeilingDbfs must be between -12 and -0.1 dBFS.");
        if (DspMaxBlockFrames is < 1 or > 65536)
            errors.Add("DspMaxBlockFrames must be between 1 and 65536.");
        if (!double.IsFinite(SaturationDrive) || SaturationDrive is < 0.1 or > 8.0)
            errors.Add("SaturationDrive must be between 0.1 and 8.0.");
        if (!double.IsFinite(SaturationPoint) || SaturationPoint is < 0.1 or > 4.0)
            errors.Add("SaturationPoint must be between 0.1 and 4.0.");
        if (!double.IsFinite(HysteresisWidth) || HysteresisWidth is < 0.0 or > 0.5)
            errors.Add("HysteresisWidth must be between 0.0 and 0.5.");
        if (!double.IsFinite(SaturationOutputGain) || SaturationOutputGain is < 0.0 or > 2.0)
            errors.Add("SaturationOutputGain must be between 0.0 and 2.0.");
        if (!double.IsFinite(SaturationMix) || SaturationMix is < 0.0 or > 1.0)
            errors.Add("SaturationMix must be between 0.0 and 1.0.");
        if (SaturationOversampleFactor is not (4 or 8))
            errors.Add("SaturationOversampleFactor must be 4 or 8.");
        if (!double.IsFinite(CompressorThresholdDb) || CompressorThresholdDb is < -60.0 or > 0.0)
            errors.Add("CompressorThresholdDb must be between -60 and 0 dB.");
        if (!double.IsFinite(CompressorRatio) || CompressorRatio is < 1.0 or > 20.0)
            errors.Add("CompressorRatio must be between 1 and 20.");
        if (!double.IsFinite(CompressorMix) || CompressorMix is < 0.0 or > 1.0)
            errors.Add("CompressorMix must be between 0.0 and 1.0.");
        if (!double.IsFinite(CompressorAttackMs) || CompressorAttackMs is < 1.0 or > 200.0)
            errors.Add("CompressorAttackMs must be between 1 and 200 ms.");
        if (!double.IsFinite(CompressorReleaseMs) || CompressorReleaseMs is < 5.0 or > 2000.0)
            errors.Add("CompressorReleaseMs must be between 5 and 2000 ms.");
        if (string.IsNullOrWhiteSpace(OutputDirectory) || OutputDirectory.Length > 1024)
            errors.Add("OutputDirectory is required and must not exceed 1024 characters.");
        return errors;
    }
}

public sealed record GenerationResult
{
    public required string EngineVersion { get; init; }
    public required string Backend { get; init; }
    public required string NeuralModelStatus { get; init; }
    public required string OutputDirectory { get; init; }
    public required string MasterWave { get; init; }
    public required string MidiFile { get; init; }
    public required IReadOnlyList<string> StemFiles { get; init; }
    public required string ManifestFile { get; init; }
    public required int TempoBpm { get; init; }
    public required int Bars { get; init; }
    public required double DurationSeconds { get; init; }
    public required int SampleRate { get; init; }
    public required int Seed { get; init; }
    public required IReadOnlyList<string> Sections { get; init; }
    public required IReadOnlyList<string> Warnings { get; init; }
}
