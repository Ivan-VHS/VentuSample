using System.Text.Json;
using System.Text.Json.Serialization;

namespace Ventu.PotrebyAudio;

internal enum CombatAudioEventType
{
    AttackConnected,
    AttackBlocked,
    CounterConnected,
    RoundStarted,
    CellStarted,
    MicroMoveStarted,
    CellFinished,
    RoundFinished
}

internal sealed class CombatAudioRequest
{
    public CombatAudioRequest() { }

    public uint Seed { get; init; } = 0x50545242;
    public int SampleRate { get; init; } = 48000;
    public int TailMilliseconds { get; init; } = 180;
    public List<CombatAudioEvent> Events { get; init; } = [];
}

internal sealed class CombatAudioEvent
{
    public CombatAudioEvent() { }

    public ulong Frame { get; init; }
    public CombatAudioEventType Type { get; init; }
    public int Player { get; init; }
    public int Damage { get; init; }
    public int CounterDamage { get; init; }
    public string Combo { get; init; } = "COMBO_NONE";
}

internal enum HopeYouRiseCueKind
{
    MatchStarted,
    RoundStarted,
    AttackStarted,
    HitConfirmed,
    AttackBlocked,
    CounterConfirmed,
    Dodge,
    Backstep,
    Slide,
    Jump,
    SpecialStarted,
    Knockout,
    MatchFinished
}

internal sealed class HopeYouRiseAudioRequest
{
    public const string SchemaName = "hope-you-rise.audio-events/v1";

    public HopeYouRiseAudioRequest() { }

    public string Schema { get; init; } = SchemaName;
    public uint Seed { get; init; } = 0x48595231;
    public int SampleRate { get; init; } = 48000;
    public int SourceTickRateHz { get; init; } = 60;
    public int TailMilliseconds { get; init; } = 220;
    public List<HopeYouRiseAudioEvent> Events { get; init; } = [];
}

internal sealed class HopeYouRiseAudioEvent
{
    public HopeYouRiseAudioEvent() { }

    public uint Sequence { get; init; }
    public ulong Tick { get; init; }
    public HopeYouRiseCueKind Kind { get; init; }
    public int Player { get; init; }
    public int IntensityPermille { get; init; } = 500;
    public string CueId { get; init; } = "hyr.generic";
}

internal sealed record ScheduledTransient(
    ulong Frame,
    long SampleOffset,
    string Tag,
    float Gain,
    int DurationMilliseconds,
    int Player);

internal sealed record AudioRenderManifest(
    string Format,
    int SampleRate,
    int Channels,
    int BitsPerSample,
    ulong SourceFrameRate,
    int EventCount,
    string TimingPolicy,
    string[] Tags);

internal static class Program
{
    private const int SourceFrameRate = 60;
    private const int MaximumTimelineSeconds = 120;
    private const int MaximumOutputSeconds = 123;
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        PropertyNameCaseInsensitive = true,
        WriteIndented = true,
        Converters = { new JsonStringEnumConverter() }
    };

    public static int Main(string[] args)
    {
        if (args.Length == 0 || args.Contains("--help", StringComparer.Ordinal))
        {
            PrintUsage();
            return 0;
        }

        if (args.Contains("--self-test", StringComparer.Ordinal))
            return RunSelfTest();

        var requestIndex = Array.IndexOf(args, "--request");
        var outputIndex = Array.IndexOf(args, "--output");
        if (requestIndex < 0 || requestIndex + 1 >= args.Length)
        {
            Console.Error.WriteLine("VPA-E0001: expected --request <combat-events.json>.");
            return 2;
        }

        var requestPath = Path.GetFullPath(args[requestIndex + 1]);
        if (!File.Exists(requestPath))
        {
            Console.Error.WriteLine($"VPA-E0002: request file not found: {requestPath}");
            return 2;
        }

        try
        {
            using var input = File.OpenRead(requestPath);
            using var document = JsonDocument.Parse(input);
            var outputPath = outputIndex >= 0 && outputIndex + 1 < args.Length
                ? Path.GetFullPath(args[outputIndex + 1])
                : Path.ChangeExtension(requestPath, ".wav");

            if (document.RootElement.ValueKind == JsonValueKind.Object &&
                document.RootElement.TryGetProperty("schema", out var schemaElement))
            {
                if (!string.Equals(schemaElement.GetString(),
                                   HopeYouRiseAudioRequest.SchemaName,
                                   StringComparison.Ordinal))
                {
                    throw new ArgumentException("unsupported audio event schema");
                }

                var hopeRequest = document.RootElement.Deserialize<HopeYouRiseAudioRequest>(JsonOptions)
                    ?? throw new ArgumentException("HopeYouRise request JSON is empty");
                Validate(hopeRequest);
                var hopeTransients = Schedule(hopeRequest);
                var hopeSamples = Render(
                    hopeRequest.Seed, hopeRequest.SampleRate,
                    hopeRequest.TailMilliseconds, hopeTransients);
                WriteRenderedAudio(
                    outputPath, hopeRequest.SampleRate, hopeSamples,
                    (ulong)hopeRequest.SourceTickRateHz, hopeTransients,
                    $"sampleOffset = round(tick * sampleRate / {hopeRequest.SourceTickRateHz}); sequence-ordered, no look-ahead");
                Console.WriteLine(JsonSerializer.Serialize(new
                {
                    Status = "rendered",
                    Game = "HopeYouRise",
                    Schema = HopeYouRiseAudioRequest.SchemaName,
                    Wave = outputPath,
                    Manifest = Path.ChangeExtension(outputPath, ".audio.json"),
                    Samples = hopeSamples.Length,
                    Transients = hopeTransients.Count
                }, JsonOptions));
                return 0;
            }

            var request = document.RootElement.Deserialize<CombatAudioRequest>(JsonOptions)
                ?? throw new ArgumentException("request JSON is empty");
            Validate(request);
            var transients = Schedule(request);
            var samples = Render(request.Seed, request.SampleRate, request.TailMilliseconds, transients);
            WriteRenderedAudio(
                outputPath, request.SampleRate, samples, SourceFrameRate, transients,
                "sampleOffset = round(sourceFrame * sampleRate / 60); frame-locked, no look-ahead");
            Console.WriteLine(JsonSerializer.Serialize(new
            {
                Status = "rendered",
                Wave = outputPath,
                Manifest = Path.ChangeExtension(outputPath, ".audio.json"),
                Samples = samples.Length,
                Transients = transients.Count
            }, JsonOptions));
            return 0;
        }
        catch (JsonException exception)
        {
            Console.Error.WriteLine($"VPA-E0003: invalid JSON: {exception.Message}");
            return 2;
        }
        catch (ArgumentException exception)
        {
            Console.Error.WriteLine($"VPA-E0004: invalid request: {exception.Message}");
            return 2;
        }
        catch (IOException exception)
        {
            Console.Error.WriteLine($"VPA-E0005: file operation failed: {exception.Message}");
            return 1;
        }
        catch (OverflowException exception)
        {
            Console.Error.WriteLine($"VPA-E0006: numeric bound exceeded: {exception.Message}");
            return 2;
        }
    }

    private static void Validate(CombatAudioRequest request)
    {
        if (request.SampleRate is < 8000 or > 192000)
            throw new ArgumentException("SampleRate must be between 8000 and 192000");
        if (request.TailMilliseconds is < 20 or > 2000)
            throw new ArgumentException("TailMilliseconds must be between 20 and 2000");
        if (request.Events is null)
            throw new ArgumentException("Events must be a non-null array");
        if (request.Events.Count > 10_000)
            throw new ArgumentException("Events cannot exceed 10000 entries");
        if (request.Events.Any(item => item is null || item.Player is < 0 or > 1 ||
                                       item.Damage is < 0 or > 10000 ||
                                       item.CounterDamage is < 0 or > 10000))
            throw new ArgumentException("event player and damage fields are outside their bounds");
        if (request.Events.Any(item => !Enum.IsDefined(item.Type)))
            throw new ArgumentException("event type is not supported");
        var maximumFrame = (ulong)(SourceFrameRate * MaximumTimelineSeconds);
        if (request.Events.Any(item => item.Frame > maximumFrame))
            throw new ArgumentException("event timeline cannot exceed 120 seconds");
    }

    private static void Validate(HopeYouRiseAudioRequest request)
    {
        if (!string.Equals(request.Schema, HopeYouRiseAudioRequest.SchemaName, StringComparison.Ordinal))
            throw new ArgumentException("Schema must be hope-you-rise.audio-events/v1");
        if (request.SampleRate is < 8000 or > 192000)
            throw new ArgumentException("SampleRate must be between 8000 and 192000");
        if (request.SourceTickRateHz is < 30 or > 240)
            throw new ArgumentException("SourceTickRateHz must be between 30 and 240");
        if (request.TailMilliseconds is < 20 or > 2000)
            throw new ArgumentException("TailMilliseconds must be between 20 and 2000");
        if (request.Events is null)
            throw new ArgumentException("Events must be a non-null array");
        if (request.Events.Count > 10_000)
            throw new ArgumentException("Events cannot exceed 10000 entries");

        var maximumTick = (ulong)(request.SourceTickRateHz * MaximumTimelineSeconds);
        uint previousSequence = 0u;
        ulong previousTick = 0u;
        var first = true;
        foreach (var item in request.Events)
        {
            if (item is null)
                throw new ArgumentException("Events cannot contain null entries");
            if (!Enum.IsDefined(item.Kind))
                throw new ArgumentException("event kind is not supported");
            if (item.Sequence == 0u || item.Sequence <= previousSequence)
                throw new ArgumentException("event sequences must be positive and strictly increasing");
            if (!first && item.Tick < previousTick)
                throw new ArgumentException("event ticks must be non-decreasing");
            if (item.Tick > maximumTick)
                throw new ArgumentException("event timeline cannot exceed 120 seconds");
            if (item.Player is < 0 or > 31)
                throw new ArgumentException("Player must identify one of the 32 bounded fighter slots");
            if (item.IntensityPermille is < 0 or > 1000)
                throw new ArgumentException("IntensityPermille must be between 0 and 1000");
            if (string.IsNullOrWhiteSpace(item.CueId) || item.CueId.Length > 64 ||
                item.CueId.Any(character =>
                    !((character >= 'a' && character <= 'z') ||
                      (character >= 'A' && character <= 'Z') ||
                      (character >= '0' && character <= '9') ||
                      character is '.' or '_' or '-')))
                throw new ArgumentException("CueId must be a 1-64 character ASCII cue identifier");

            previousSequence = item.Sequence;
            previousTick = item.Tick;
            first = false;
        }
    }

    private static List<ScheduledTransient> Schedule(HopeYouRiseAudioRequest request)
    {
        var result = new List<ScheduledTransient>(request.Events.Count);
        foreach (var item in request.Events)
        {
            var sampleNumerator = checked((long)item.Tick * request.SampleRate);
            var sampleOffset = (sampleNumerator + request.SourceTickRateHz / 2) /
                              request.SourceTickRateHz;
            var (tag, baseGain, duration) = item.Kind switch
            {
                HopeYouRiseCueKind.MatchStarted => ("MATCH_START", 0.52f, 190),
                HopeYouRiseCueKind.RoundStarted => ("ROUND_START", 0.46f, 150),
                HopeYouRiseCueKind.AttackStarted => ("ATTACK_SWING", 0.22f, 54),
                HopeYouRiseCueKind.HitConfirmed => ("HIT_IMPACT", 0.88f, 86),
                HopeYouRiseCueKind.AttackBlocked => ("GUARD_CLACK", 0.64f, 72),
                HopeYouRiseCueKind.CounterConfirmed => ("COUNTER_IMPACT", 0.92f, 120),
                HopeYouRiseCueKind.Dodge => ("DODGE_SWISH", 0.32f, 78),
                HopeYouRiseCueKind.Backstep => ("BACKSTEP", 0.24f, 62),
                HopeYouRiseCueKind.Slide => ("SLIDE", 0.34f, 88),
                HopeYouRiseCueKind.Jump => ("JUMP", 0.26f, 105),
                HopeYouRiseCueKind.SpecialStarted => ("SPECIAL_CHARGE", 0.58f, 220),
                HopeYouRiseCueKind.Knockout => ("KNOCKOUT", 0.96f, 320),
                HopeYouRiseCueKind.MatchFinished => ("MATCH_END", 0.72f, 360),
                _ => throw new ArgumentOutOfRangeException(nameof(item.Kind))
            };
            var intensityScale = 0.45f + item.IntensityPermille / 1800f;
            var gain = Math.Min(0.98f, baseGain * intensityScale);
            result.Add(new ScheduledTransient(
                item.Tick, sampleOffset,
                $"{tag}_{item.CueId.ToUpperInvariant()}",
                gain, duration, item.Player));
        }
        return result;
    }

    private static List<ScheduledTransient> Schedule(CombatAudioRequest request)
    {
        var result = new List<ScheduledTransient>(request.Events.Count);
        foreach (var item in request.Events.OrderBy(item => item.Frame))
        {
            var sampleNumerator = checked((long)item.Frame * request.SampleRate);
            var sampleOffset = (sampleNumerator + SourceFrameRate / 2) / SourceFrameRate;
            var (tag, gain, duration) = item.Type switch
            {
                CombatAudioEventType.AttackConnected => ("HIT_IMPACT", 0.82f, 72),
                CombatAudioEventType.AttackBlocked => ("GUARD_CLACK", 0.58f, 58),
                CombatAudioEventType.CounterConnected => ("COUNTER_SNAP", 0.74f, 64),
                CombatAudioEventType.RoundStarted => ("ROUND_MARK", 0.46f, 110),
                CombatAudioEventType.CellStarted => ("CELL_TICK", 0.24f, 42),
                CombatAudioEventType.MicroMoveStarted => ("MICRO_TICK", 0.12f, 24),
                CombatAudioEventType.CellFinished => ("CELL_RELEASE", 0.20f, 48),
                CombatAudioEventType.RoundFinished => ("ROUND_END", 0.62f, 140),
                _ => throw new ArgumentOutOfRangeException(nameof(item.Type))
            };
            var damageBoost = Math.Clamp(item.Damage / 80f, 0f, 0.16f);
            var comboBoost = item.Combo == "COMBO_NONE" ? 0f : 0.08f;
            result.Add(new ScheduledTransient(item.Frame, sampleOffset,
                $"{tag}_{item.Combo}", Math.Min(0.98f, gain + damageBoost + comboBoost),
                duration, item.Player));
        }
        return result;
    }

    private static short[] Render(
        uint seed,
        int sampleRate,
        int tailMilliseconds,
        IReadOnlyList<ScheduledTransient> transients)
    {
        var lastOffset = transients.Count == 0 ? 0L : transients.Max(item => item.SampleOffset);
        var longestDurationMilliseconds = transients.Count == 0
            ? 0
            : transients.Max(item => item.DurationMilliseconds);
        var longestTransientSamples = (long)sampleRate * longestDurationMilliseconds / 1000L;
        var tailSamples = (long)sampleRate * tailMilliseconds / 1000L;
        var sampleCountLong = checked(lastOffset + longestTransientSamples + tailSamples + 1L);
        if (sampleCountLong > (long)sampleRate * MaximumOutputSeconds)
            throw new ArgumentException("rendered audio exceeds the 123-second output budget");

        var output = new float[checked((int)sampleCountLong)];
        var random = seed == 0 ? 0x6d2b79f5u : seed;
        foreach (var transient in transients)
        {
            var length = Math.Max(1, sampleRate * transient.DurationMilliseconds / 1000);
            var startSample = checked((int)transient.SampleOffset);
            var endSample = Math.Min(output.Length, checked(startSample + length));
            for (var sample = startSample; sample < endSample; sample++)
            {
                random ^= random << 13;
                random ^= random >> 17;
                random ^= random << 5;
                var local = sample - startSample;
                var phase = (double)local / sampleRate;
                var envelope = Math.Exp(-local / Math.Max(1.0, sampleRate * 0.012));
                var frequency = transient.Tag.StartsWith("GUARD", StringComparison.Ordinal)
                    ? 1180.0
                    : transient.Tag.StartsWith("SWING", StringComparison.Ordinal) ||
                      transient.Tag.StartsWith("SWISH", StringComparison.Ordinal)
                        ? 420.0
                        : transient.Tag.StartsWith("SPECIAL", StringComparison.Ordinal)
                            ? 260.0
                            : 82.0;
                var tonal = Math.Sin(2.0 * Math.PI * frequency * phase);
                var noise = ((random & 0xffffu) / 32767.5) - 1.0;
                var blend = transient.Tag.StartsWith("HIT", StringComparison.Ordinal) ||
                            transient.Tag.StartsWith("COUNTER", StringComparison.Ordinal)
                    ? 0.68
                    : 0.42;
                output[sample] += (float)((tonal * blend + noise * (1.0 - blend)) *
                                          envelope * transient.Gain);
            }
        }

        var pcm = new short[output.Length];
        for (var index = 0; index < output.Length; index++)
        {
            var value = output[index];
            var limited = Math.Clamp(value / (1.0f + Math.Abs(value) * 0.18f), -1.0f, 1.0f);
            pcm[index] = (short)Math.Round(limited * short.MaxValue);
        }
        return pcm;
    }

    private static void WriteRenderedAudio(
        string outputPath,
        int sampleRate,
        short[] samples,
        ulong sourceFrameRate,
        IReadOnlyList<ScheduledTransient> transients,
        string timingPolicy)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(outputPath) ?? ".");
        WriteWave(outputPath, sampleRate, samples);

        var manifest = new AudioRenderManifest(
            "PCM16-MONO-WAV", sampleRate, 1, 16, sourceFrameRate,
            transients.Count, timingPolicy,
            transients.Select(item => item.Tag).ToArray());
        var manifestPath = Path.ChangeExtension(outputPath, ".audio.json");
        File.WriteAllText(manifestPath, JsonSerializer.Serialize(manifest, JsonOptions));
    }

    private static void WriteWave(string path, int sampleRate, short[] samples)
    {
        const int headerSize = 44;
        var dataBytes = checked(samples.Length * sizeof(short));
        using var stream = File.Create(path);
        using var writer = new BinaryWriter(stream);
        writer.Write("RIFF"u8);
        writer.Write(checked(dataBytes + headerSize - 8));
        writer.Write("WAVE"u8);
        writer.Write("fmt "u8);
        writer.Write(16);
        writer.Write((short)1);
        writer.Write((short)1);
        writer.Write(sampleRate);
        writer.Write(sampleRate * sizeof(short));
        writer.Write((short)sizeof(short));
        writer.Write((short)16);
        writer.Write("data"u8);
        writer.Write(dataBytes);
        foreach (var sample in samples)
            writer.Write(sample);
    }

    private static int RunSelfTest()
    {
        var request = new CombatAudioRequest
        {
            Seed = 1234,
            Events =
            [
                new CombatAudioEvent { Frame = 0, Type = CombatAudioEventType.RoundStarted },
                new CombatAudioEvent { Frame = 1, Type = CombatAudioEventType.CellStarted },
                new CombatAudioEvent { Frame = 1, Type = CombatAudioEventType.MicroMoveStarted },
                new CombatAudioEvent
                {
                    Frame = 60,
                    Type = CombatAudioEventType.AttackConnected,
                    Damage = 17,
                    Combo = "COMBO_CRUSH_RIFT"
                },
                new CombatAudioEvent { Frame = 60, Type = CombatAudioEventType.AttackBlocked }
            ]
        };
        Validate(request);
        var plan = Schedule(request);
        var samples = Render(request.Seed, request.SampleRate, request.TailMilliseconds, plan);
        var repeatedSamples = Render(
            request.Seed, request.SampleRate, request.TailMilliseconds, Schedule(request));
        if (plan.Count != 5 || plan[3].SampleOffset != request.SampleRate ||
            !plan[2].Tag.StartsWith("MICRO_TICK", StringComparison.Ordinal) ||
            !samples.SequenceEqual(repeatedSamples) || samples.Length <= request.SampleRate)
        {
            Console.Error.WriteLine("VPA-TEST-FAIL: Potreby timing or deterministic render contract failed.");
            return 1;
        }

        var hopeRequest = new HopeYouRiseAudioRequest
        {
            Seed = 5678u,
            SampleRate = 48000,
            SourceTickRateHz = 120,
            Events =
            [
                new HopeYouRiseAudioEvent
                {
                    Sequence = 1u, Tick = 0u, Kind = HopeYouRiseCueKind.MatchStarted,
                    Player = 0, IntensityPermille = 600, CueId = "hyr.match.start"
                },
                new HopeYouRiseAudioEvent
                {
                    Sequence = 2u, Tick = 60u, Kind = HopeYouRiseCueKind.AttackStarted,
                    Player = 0, IntensityPermille = 400, CueId = "hyr.attack.light"
                },
                new HopeYouRiseAudioEvent
                {
                    Sequence = 3u, Tick = 60u, Kind = HopeYouRiseCueKind.HitConfirmed,
                    Player = 1, IntensityPermille = 900, CueId = "hyr.hit.confirmed"
                },
                new HopeYouRiseAudioEvent
                {
                    Sequence = 4u, Tick = 120u, Kind = HopeYouRiseCueKind.Knockout,
                    Player = 1, IntensityPermille = 1000, CueId = "hyr.fighter.knockout"
                }
            ]
        };
        Validate(hopeRequest);
        var hopePlan = Schedule(hopeRequest);
        var hopeSamples = Render(
            hopeRequest.Seed, hopeRequest.SampleRate, hopeRequest.TailMilliseconds, hopePlan);
        var repeatedHopeSamples = Render(
            hopeRequest.Seed, hopeRequest.SampleRate, hopeRequest.TailMilliseconds,
            Schedule(hopeRequest));
        if (hopePlan.Count != 4 || hopePlan[1].SampleOffset != 24000L ||
            hopePlan[2].SampleOffset != 24000L || hopePlan[3].SampleOffset != 48000L ||
            !hopePlan[2].Tag.StartsWith("HIT_IMPACT", StringComparison.Ordinal) ||
            !hopePlan[3].Tag.StartsWith("KNOCKOUT", StringComparison.Ordinal) ||
            !hopeSamples.SequenceEqual(repeatedHopeSamples) ||
            hopeSamples.Length <= hopeRequest.SampleRate)
        {
            Console.Error.WriteLine("VPA-TEST-FAIL: HopeYouRise event timing or deterministic render contract failed.");
            return 1;
        }

        var invalidHopeRequest = new HopeYouRiseAudioRequest
        {
            Events =
            [
                new HopeYouRiseAudioEvent { Sequence = 1u, Tick = 1u },
                new HopeYouRiseAudioEvent { Sequence = 1u, Tick = 2u }
            ]
        };
        try
        {
            Validate(invalidHopeRequest);
            Console.Error.WriteLine("VPA-TEST-FAIL: duplicate HopeYouRise event sequence was accepted.");
            return 1;
        }
        catch (ArgumentException)
        {
            // Duplicate sequence numbers must fail closed.
        }

        Console.WriteLine("VENTU POTREBY AUDIO SELF-TEST: PASS");
        Console.WriteLine("VENTU HOPE YOU RISE AUDIO SELF-TEST: PASS");
        return 0;
    }

    private static void PrintUsage()
    {
        Console.WriteLine("""
            Ventu game-audio event renderer

            Usage:
              Ventu.PotrebyAudio --request <events.json> [--output <render.wav>]
              Ventu.PotrebyAudio --self-test

            Accepts the legacy Potreby combat request and the versioned
            hope-you-rise.audio-events/v1 schema. Output is PCM16 mono WAV
            plus a .audio.json timing manifest. No live audio device is opened.
            """);
    }
}
