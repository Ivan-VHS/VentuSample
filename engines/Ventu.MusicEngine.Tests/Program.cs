using Ventu.MusicEngine.Audio;
using Ventu.MusicEngine.Composition;
using Ventu.MusicEngine.Contracts;
using Ventu.MusicEngine.Core;
using Ventu.MusicEngine.Engine;
using System.Security.Cryptography;
using System.Text.Json;
using Ventu.MusicEngine.Model;

namespace Ventu.MusicEngine.Tests;

internal static class Program
{
    private static int _assertions;

    private static int Main()
    {
        try
        {
            TestRequestValidation();
            TestSeededRandomContract();
            TestPromptConditioning();
            TestDeterministicComposition();
            TestAudioRenderAndExport();
            TestModelManifestContract();
            Console.WriteLine($"Ventu.MusicEngine tests passed ({_assertions} assertions).");
            return 0;
        }
        catch (Exception exception)
        {
            Console.Error.WriteLine(exception);
            return 1;
        }
    }


    private static void TestSeededRandomContract()
    {
        var first = new SeededRandom(7719);
        var second = new SeededRandom(7719);
        var expected = new ulong[]
        {
            17501377749722190032UL,
            4648194029234449432UL,
            5027691043145530066UL,
            17005261043794245181UL
        };

        foreach (var value in expected)
        {
            Require(first.NextUInt64() == value,
                "the C# SeededRandom v1 integer stream must match its golden sequence");
            Require(second.NextUInt64() == value,
                "separate instances with the same seed must reproduce the same stream");
        }

        var zeroSeed = new SeededRandom(0);
        Require(zeroSeed.NextUInt64() == 12035550249420947055UL,
            "zero seed must use the documented non-degenerate initialization");

        var random = new SeededRandom(92510);
        for (var index = 0; index < 256; index++)
        {
            var sample = random.NextDouble();
            Require(sample >= 0.0 && sample < 1.0,
                "NextDouble must stay in the half-open unit interval");

            var integer = random.NextInt(17);
            Require(integer >= 0 && integer < 17,
                "NextInt must stay inside the requested exclusive upper bound");
        }

        Require(new SeededRandom(12).NextInt(1) == 0,
            "a one-element integer range must always return zero");

        var rejected = false;
        try
        {
            _ = new SeededRandom(1).NextInt(0);
        }
        catch (ArgumentOutOfRangeException)
        {
            rejected = true;
        }
        Require(rejected, "NextInt must reject non-positive exclusive bounds");

        var chanceZero = new SeededRandom(19);
        var chanceOne = new SeededRandom(19);
        for (var index = 0; index < 32; index++)
        {
            Require(!chanceZero.Chance(0.0), "Chance(0) must always be false");
            Require(chanceOne.Chance(1.0), "Chance(1) must always be true");
        }
    }

    private static void TestRequestValidation()
    {
        var valid = new GenerationRequest { OutputDirectory = Path.GetTempPath() };
        Require(valid.Validate().Count == 0, "default request must validate");
        Require(valid.SampleRate == 48000,
            "default music generation should render at 48 kHz");
        Require(valid.ExportPcm24,
            "default music generation should export its master and stems as PCM24");

        var invalid = valid with { TempoBpm = 20, DurationSeconds = 600, SampleRate = 22050 };
        Require(invalid.Validate().Count == 3, "invalid tempo, duration and sample rate must be rejected");
        Require(new GenerationRequest { Lyrics = new string('x', 12001) }.Validate().Count > 0,
            "oversized lyrics must be rejected");
    }

    private static void TestPromptConditioning()
    {
        var request = new GenerationRequest
        {
            Prompt = "heavy dark modern trap with soulful gospel chords and a choir",
            Style = "auto",
            Mood = "auto"
        };
        var condition = PromptConditioner.Condition(request);
        Require(condition.Style.Contains("trap", StringComparison.Ordinal),
            "prompt conditioning should identify trap");
        Require(condition.Mood == "dark", "prompt conditioning should identify mood");
        Require(condition.HarmonicColor > 0.5, "soul/gospel prompt should enrich harmonic color");
        Require(condition.VocalIntensity == 1.0, "choir prompt should request layered vocal intensity");
    }

    private static void TestDeterministicComposition()
    {
        var request = new GenerationRequest
        {
            Prompt = "cinematic modern trap, dark soulful chords, heavy drums",
            Lyrics = "Rise from the city lights, we keep moving through the night",
            OutputDirectory = Path.GetTempPath(),
            Seed = 7719,
            DurationSeconds = 24
        };
        var conditioning = PromptConditioner.Condition(request);
        var first = SongComposer.Compose(request, conditioning);
        var second = SongComposer.Compose(request, conditioning);

        Require(first.Bars == second.Bars, "bar count must be deterministic");
        Require(first.BassNotes.SequenceEqual(second.BassNotes),
            "bass events must be deterministic from a seed");
        Require(first.LeadNotes.SequenceEqual(second.LeadNotes),
            "lead events must be deterministic from a seed");
        Require(first.DrumHits.SequenceEqual(second.DrumHits),
            "drum events must be deterministic from a seed");
        Require(first.VocalSyllables.SequenceEqual(second.VocalSyllables),
            "vocal syllable timing must be deterministic from a seed");
        Require(first.Sections.Sum(section => section.BarCount) == first.Bars,
            "song sections must cover every bar without gaps");
        Require(first.ChordNotes.Count > 0 && first.DrumHits.Count > 0 &&
                first.BassNotes.Count > 0 && first.LeadNotes.Count > 0,
            "complete song plan must contain harmony, drums, bass and lead");
        Require(first.VocalSyllables.Count > 0, "lyrics should create vocal syllable events");
    }

    private static void TestAudioRenderAndExport()
    {
        var output = Path.Combine(Path.GetTempPath(),
            "ventu-music-engine-test-" + Guid.NewGuid().ToString("N"));
        try
        {
            var request = new GenerationRequest
            {
                Prompt = "soulful cinematic boom bap with warm piano and heavy drums",
                Style = "boom bap",
                Mood = "warm",
                Lyrics = "Golden days on the avenue, every dream becomes true",
                TempoBpm = 92,
                DurationSeconds = 12,
                SampleRate = 44100,
                Seed = 92510,
                OutputDirectory = output,
                GenerateVocals = true,
                ExportStems = true,
                ExportMidi = true
            };

            var result = new MusicGenerationEngine().Generate(request);
            Require(File.Exists(result.MasterWave), "master WAV must be created");
            Require(File.Exists(result.MidiFile), "MIDI arrangement must be created");
            Require(File.Exists(result.ManifestFile), "generation manifest must be created");
            Require(result.StemFiles.Any(path => Path.GetFileName(path) == "vocals.wav"),
                "lyrics-enabled render must contain a vocal stem");
            Require(result.StemFiles.Count >= 4, "render must export instrument stems");
            Require(result.DurationSeconds > 0 && result.Bars >= 4,
                "generation metadata must report a non-empty song");
            Require(File.ReadAllBytes(result.MasterWave).Take(4).SequenceEqual("RIFF"u8.ToArray()),
                "master export must be a RIFF/WAVE file");
            Require(File.ReadAllBytes(result.MidiFile).Take(4).SequenceEqual("MThd"u8.ToArray()),
                "MIDI export must be a Standard MIDI File");
            Require(File.Exists(Path.Combine(output, "bass.wav")) &&
                    File.Exists(Path.Combine(output, "drums.wav")),
                "bass and drum stems must be present");

            var conditioning = PromptConditioner.Condition(request);
            var plan = SongComposer.Compose(request, conditioning);
            var first = TrackRenderer.Render(plan, request.Seed, request.MasterCeilingDbfs);
            var second = TrackRenderer.Render(plan, request.Seed, request.MasterCeilingDbfs);
            Require(first.MasterInterleaved.SequenceEqual(second.MasterInterleaved),
                "audio rendering must be deterministic on the same runtime");
            Require(first.Peak > 0.0 && first.Peak <= 1.0,
                "master render must be non-silent and bounded");
            var truePeakCeiling = Math.Pow(10.0, request.MasterCeilingDbfs / 20.0);
            Require(first.TruePeak <= truePeakCeiling * 1.001,
                "master render must respect its linked 8x true-peak ceiling");

            var pcm16Request = request with
            {
                OutputDirectory = Path.Combine(output, "pcm16"),
                ExportPcm24 = false,
                ExportStems = false,
                ExportMidi = false
            };
            var pcm16Result = new MusicGenerationEngine().Generate(pcm16Request);
            var pcm16Bytes = File.ReadAllBytes(pcm16Result.MasterWave);
            Require(BitConverter.ToUInt16(pcm16Bytes, 34) == 16,
                "PCM16 request must produce a 16-bit WAV master");
        }
        finally
        {
            if (Directory.Exists(output)) Directory.Delete(output, recursive: true);
        }
    }

    private static void TestModelManifestContract()
    {
        var directory = Path.Combine(Path.GetTempPath(),
            "ventu-model-contract-test-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(directory);
        try
        {
            var weightsPath = Path.Combine(directory, "weights.onnx");
            var weights = "Ventu test model artifact"u8.ToArray();
            File.WriteAllBytes(weightsPath, weights);
            var digest = Convert.ToHexString(SHA256.HashData(weights)).ToLowerInvariant();
            var manifestPath = Path.Combine(directory, "model.json");
            var manifest = new NeuralModelManifest
            {
                ModelId = "test-text-audio",
                Version = "1.0.0",
                Format = "onnx",
                WeightsFile = "weights.onnx",
                WeightsSha256 = digest,
                License = "test-only",
                DatasetProvenance = "synthetic-test-fixture",
                Runtime = "onnxruntime",
                MaximumMemoryBytes = 2_147_483_648,
                MaximumDurationSeconds = 30
            };
            File.WriteAllText(manifestPath, JsonSerializer.Serialize(manifest));
            var valid = NeuralModelContract.ValidateAsync(manifestPath).GetAwaiter().GetResult();
            Require(valid.Valid, "a manifest with a matching relative artifact digest must validate");

            var unsafeManifest = manifest with { WeightsFile = "../weights.onnx" };
            File.WriteAllText(manifestPath, JsonSerializer.Serialize(unsafeManifest));
            var unsafeResult = NeuralModelContract.ValidateAsync(manifestPath).GetAwaiter().GetResult();
            Require(!unsafeResult.Valid, "model manifest path traversal must be rejected");
        }
        finally
        {
            if (Directory.Exists(directory)) Directory.Delete(directory, recursive: true);
        }
    }

    private static void Require(bool condition, string message)
    {
        _assertions++;
        if (!condition) throw new InvalidOperationException("FAILED: " + message);
    }
}
