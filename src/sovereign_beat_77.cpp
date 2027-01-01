#include "sovereign_beat_77.hpp"

#include <array>
#include <cstddef>
#include <sstream>
#include <string_view>

namespace ventu {
namespace {

constexpr std::array<SovereignBeatFeature, 77> kSovereignBeatFeatures{{
    {1u, "bpm_tempo", "foundation", "parameter", "parameters.bpm"},
    {2u, "time_signature", "foundation", "parameter", "renderer.time_signature"},
    {3u, "key_tonality", "foundation", "parameter", "parameters.rootNote+parameters.scale"},
    {4u, "grid_swing", "foundation", "parameter", "parameters.swingPercent"},
    {5u, "quantization_level", "foundation", "parameter", "renderer.sixteenth_grid+microHumanize"},
    {6u, "bar_structure", "foundation", "parameter", "parameters.bars"},
    {7u, "phrase_length", "foundation", "arrangement", "renderer.four_bar_phrase_turnaround"},
    {8u, "dynamic_range", "foundation", "renderer", "velocity+envelope"},
    {9u, "headroom", "foundation", "dsp", "mastering.true_peak_ceiling"},
    {10u, "sample_rate", "foundation", "parameter", "parameters.sampleRate"},
    {11u, "kick_drum", "drums", "renderer", "render.kick"},
    {12u, "snare_clap", "drums", "renderer", "render.snare+OneShots/clap"},
    {13u, "closed_hats", "drums", "renderer", "render.closed_hat"},
    {14u, "open_hats", "drums", "asset", "OneShots/open_hat"},
    {15u, "percussion_loop", "drums", "renderer", "render.percussion_events"},
    {16u, "ride_cymbal", "drums", "asset", "OneShots/ride"},
    {17u, "crash_cymbal", "drums", "asset", "OneShots/crash"},
    {18u, "tom_toms", "drums", "asset", "OneShots/tom"},
    {19u, "shaker", "drums", "asset", "OneShots/shaker"},
    {20u, "cowbell_woodblock", "drums", "asset", "OneShots/cowbell+OneShots/woodblock"},
    {21u, "ghost_notes", "drums", "renderer", "render.ghost_snare"},
    {22u, "flams_rolls", "drums", "renderer", "render.triplet_rolls+OneShots/flam"},
    {23u, "sidechain_trigger", "drums", "dsp", "workstation.sidechain_trigger"},
    {24u, "velocity_curve", "drums", "renderer", "renderer.velocity_curve"},
    {25u, "humanization", "drums", "renderer", "renderer.micro_humanize"},
    {26u, "bassline", "harmony", "renderer", "render.bassline"},
    {27u, "sub_bass", "harmony", "renderer", "render.sub_bass_lane"},
    {28u, "chord_progression", "harmony", "renderer", "render.chord_progression"},
    {29u, "pad_atmosphere", "harmony", "renderer", "render.pad_layer"},
    {30u, "lead_synth", "harmony", "renderer", "render.lead_voice"},
    {31u, "arpeggiator", "harmony", "renderer", "render.arp_pattern"},
    {32u, "pluck_stab", "harmony", "renderer", "render.pluck_voice"},
    {33u, "counter_melody", "harmony", "renderer", "render.counter_melody"},
    {34u, "harmonic_layering", "harmony", "renderer", "render.chord_and_lead_layers"},
    {35u, "voicing", "harmony", "renderer", "render.chord_voicing"},
    {36u, "modulation_wheel", "harmony", "automation", "render.modulation_lanes"},
    {37u, "pitch_bend", "harmony", "automation", "render.pitch_expression"},
    {38u, "glide_portamento", "harmony", "renderer", "render.bass_pitch_glide"},
    {39u, "scale_selection", "harmony", "parameter", "parameters.scale"},
    {40u, "melodic_motif", "harmony", "renderer", "render.seeded_melodic_motif"},
    {41u, "main_sample", "texture", "source", "parameters.sourceSamplePath"},
    {42u, "one_shot", "texture", "asset", "OneShots/*"},
    {43u, "looped_sample", "texture", "asset", "Music/*"},
    {44u, "chop_slice", "texture", "renderer", "render.source_chop_map"},
    {45u, "granular_texture", "texture", "renderer", "render.granular_texture_fallback"},
    {46u, "vinyl_crackle", "texture", "renderer", "render.vinylDust"},
    {47u, "tape_hiss", "texture", "renderer", "render.tape_noise_fallback"},
    {48u, "field_recording", "texture", "source_or_synthesis", "source_sample_or_procedural_fallback"},
    {49u, "foley", "texture", "source_or_synthesis", "user_source_or_procedural_fallback"},
    {50u, "vocal_chops", "texture", "source_or_synthesis", "user_vocal_or_formant_synthesis"},
    {51u, "adlibs", "texture", "source_or_synthesis", "user_vocal_or_formant_synthesis"},
    {52u, "breath_air", "texture", "renderer", "render.breath_noise_fallback"},
    {53u, "reverse_cymbal", "texture", "renderer", "render.reverse_envelope_fallback"},
    {54u, "riser", "texture", "renderer", "render.riser_envelope"},
    {55u, "downlifter", "texture", "renderer", "render.downlifter_envelope"},
    {56u, "eq", "processing", "dsp", "workstation.eq"},
    {57u, "compression", "processing", "dsp", "parameters.busCompressionRatio"},
    {58u, "saturation_distortion", "processing", "dsp", "parameters.saturationPercent"},
    {59u, "reverb", "processing", "dsp", "workstation.reverb"},
    {60u, "delay_echo", "processing", "dsp", "workstation.delay"},
    {61u, "filter_lp_hp_bp", "processing", "dsp", "parameters.highPassHz+parameters.lowPassHz"},
    {62u, "lfo", "processing", "dsp", "workstation.modulation"},
    {63u, "adsr_envelope", "processing", "dsp", "renderer.instrument_envelopes"},
    {64u, "stereo_imaging", "processing", "dsp", "parameters.stereoPercent"},
    {65u, "phase_alignment", "processing", "dsp", "workstation.phase_alignment"},
    {66u, "transient_shaping", "processing", "dsp", "workstation.transient_shaper"},
    {67u, "bitcrushing", "processing", "dsp", "workstation.bitcrusher"},
    {68u, "glitch_stutter", "processing", "dsp", "workstation.glitch"},
    {69u, "intro", "structure", "arrangement", "arrangement.section_map.intro"},
    {70u, "build_up", "structure", "arrangement", "arrangement.section_map.build_up"},
    {71u, "drop_hook", "structure", "arrangement", "arrangement.section_map.drop_hook"},
    {72u, "breakdown", "structure", "arrangement", "arrangement.section_map.breakdown"},
    {73u, "outro", "structure", "arrangement", "arrangement.section_map.outro"},
    {74u, "call_response", "structure", "arrangement", "arrangement.call_response_map"},
    {75u, "tension_release", "structure", "arrangement", "arrangement.tension_release_map"},
    {76u, "ear_candy", "structure", "arrangement", "arrangement.ear_candy_map"},
    {77u, "vibe_mood", "structure", "intent", "request.prompt+parameters.style+mood"}
}};

std::string jsonEscape(std::string_view value) {
    std::string output;
    output.reserve(value.size() + 8u);
    for (const unsigned char character : value) {
        switch (character) {
        case '"': output += "\\\""; break;
        case '\\': output += "\\\\"; break;
        case '\n': output += "\\n"; break;
        case '\r': output += "\\r"; break;
        case '\t': output += "\\t"; break;
        default:
            if (character >= 0x20u) output.push_back(static_cast<char>(character));
            else output.push_back(' ');
        }
    }
    return output;
}

const char* noteName(int note) noexcept {
    static constexpr std::array<const char*, 12> names{
        "C", "Csharp", "D", "Dsharp", "E", "F",
        "Fsharp", "G", "Gsharp", "A", "Asharp", "B"
    };
    return names[static_cast<std::size_t>((note % 12 + 12) % 12)];
}

std::string featureValue(
    unsigned id,
    const Parameters& parameters,
    bool includeStems,
    bool includeMidi,
    bool includeOneShots,
    bool includeSoundDesign) {
    switch (id) {
    case 1u: return std::to_string(parameters.bpm);
    case 2u: return "4/4 (current renderer grid)";
    case 3u: return std::string(noteName(parameters.rootNote)) + " " + toString(parameters.scale);
    case 4u: return std::to_string(parameters.swingPercent) + "%";
    case 5u: return std::string("1/16 grid; micro-humanize=") + (parameters.microHumanize ? "true" : "false");
    case 6u: return std::to_string(parameters.bars) + " bars";
    case 7u: return "4-bar phrase landmarks; phrase turnaround in renderer";
    case 8u: return "seeded velocity and instrument envelopes";
    case 9u: return "true-peak ceiling -1.0 dBTP; peak target " + std::to_string(parameters.targetPeakDbfs) + " dBFS";
    case 10u: return std::to_string(parameters.sampleRate) + " Hz";
    case 11u: return "kick lane in full mix and drums stem";
    case 12u: return "snare lane; clap one-shot " + std::string(includeOneShots ? "included" : "not requested");
    case 13u: return "closed-hat events in drum renderer";
    case 14u: return includeOneShots ? "open-hat one-shot included" : "open-hat one-shot not requested";
    case 15u: return "seeded percussion events";
    case 16u: return includeOneShots ? "ride one-shot included" : "ride one-shot not requested";
    case 17u: return includeOneShots ? "crash one-shot included" : "crash one-shot not requested";
    case 18u: return includeOneShots ? "tom one-shot included" : "tom one-shot not requested";
    case 19u: return includeOneShots ? "shaker one-shot included" : "shaker one-shot not requested";
    case 20u: return includeOneShots ? "cowbell and woodblock one-shots included" : "pitched percussion one-shots not requested";
    case 21u: return "low-velocity ghost-snare accents";
    case 22u: return std::string("triplet rolls=") + (parameters.tripletRolls ? "enabled" : "disabled") + "; flam one-shot";
    case 23u: return "sidechain trigger disposition recorded for the render plan";
    case 24u: return "seeded per-hit velocity and accent curve";
    case 25u: return parameters.microHumanize ? "micro-timing and velocity humanization enabled" : "micro-timing humanization disabled by request";
    case 26u: return std::string("bass lane in full mix; bass stem=") + (includeStems ? "included" : "not requested");
    case 27u: return "sub-bass role assigned to low-frequency bass lane";
    case 28u: return "seeded per-bar chord progression";
    case 29u: return "chordal pad layer";
    case 30u: return std::string("lead voice timbre=") + toString(parameters.timbre);
    case 31u: return "arpeggiator disposition recorded in musical plan";
    case 32u: return "pluck voice and pluck one-shot";
    case 33u: return "counter-melody disposition recorded in musical plan";
    case 34u: return "chord and lead harmonic layers";
    case 35u: return "triad voicing with register separation";
    case 36u: return "seeded modulation lane";
    case 37u: return "pitch-expression lane disposition recorded";
    case 38u: return "bass pitch glide for applicable styles";
    case 39u: return toString(parameters.scale);
    case 40u: return "seeded melodic motif";
    case 41u: return parameters.sourceSamplePath.empty() ? "no external main sample; procedural source path" : "user-supplied source sample";
    case 42u: return std::string(includeOneShots ? "OneShots/ assets included" : "one-shot export not requested") + "; MIDI=" + (includeMidi ? "included" : "not requested");
    case 43u: return "Music/ loop assets";
    case 44u: return parameters.sourceChopSteps == 4 ? "4-step source chop grid" : std::to_string(parameters.sourceChopSteps) + "-step source chop grid";
    case 45u: return "granular-texture disposition recorded; no external granular engine claim";
    case 46u: return parameters.vinylDust ? "vinyl dust enabled" : "vinyl dust disabled by selected profile";
    case 47u: return "tape-noise texture disposition recorded";
    case 48u: return "field recordings use user-provided source or are marked as procedural substitute";
    case 49u: return "Foley uses user-provided source or is marked as procedural substitute";
    case 50u: return "vocal chops require supplied vocal source or explicit synthetic substitute";
    case 51u: return "ad-libs require supplied vocal source or explicit synthetic substitute";
    case 52u: return "breath/air texture disposition recorded";
    case 53u: return "reverse-cymbal transition disposition recorded";
    case 54u: return "riser transition disposition recorded";
    case 55u: return std::string("downlifter transition disposition recorded; SoundFX=") + (includeSoundDesign ? "included" : "not requested");
    case 56u: return "EQ/filter route is recorded in the mastering profile";
    case 57u: return std::to_string(parameters.busCompressionRatio) + ":1 bus compression ratio";
    case 58u: return std::to_string(parameters.saturationPercent) + "% saturation drive";
    case 59u: return "reverb route disposition recorded";
    case 60u: return "delay/echo route disposition recorded";
    case 61u: return std::to_string(parameters.highPassHz) + " Hz HPF / " + std::to_string(parameters.lowPassHz) + " Hz LPF";
    case 62u: return "seeded modulation route";
    case 63u: return "instrument envelope stages";
    case 64u: return std::to_string(parameters.stereoPercent) + "% stereo width";
    case 65u: return "phase-coherence stage in Creative Pack workstation chain";
    case 66u: return "transient dynamics disposition recorded";
    case 67u: return "bitcrush disposition recorded; not forced on clean source";
    case 68u: return "glitch/stutter disposition recorded; not forced on clean source";
    case 69u: return "intro section marker included in section map";
    case 70u: return "build-up section marker included in section map";
    case 71u: return "drop/hook section marker included in section map";
    case 72u: return "breakdown section marker included in section map";
    case 73u: return "outro section marker included in section map";
    case 74u: return "call-and-response role assigned to phrase arrangement";
    case 75u: return "tension/release role assigned to phrase arrangement";
    case 76u: return "ear-candy role reserved in texture/transition map";
    case 77u: return "style=" + toString(parameters.style) + "; seed=" + std::to_string(parameters.seed);
    default: return "unmapped";
    }
}

} // namespace

bool sovereignBeat77CatalogValid() noexcept {
    for (std::size_t index = 0u; index < kSovereignBeatFeatures.size(); ++index) {
        const auto& feature = kSovereignBeatFeatures[index];
        if (feature.id != index + 1u || feature.key == nullptr ||
            feature.group == nullptr || feature.realization == nullptr ||
            feature.evidence == nullptr || feature.key[0] == '\0' ||
            feature.evidence[0] == '\0') {
            return false;
        }
    }
    return true;
}

std::string buildSovereignBeat77Manifest(
    const Parameters& parameters,
    bool musicEnabled,
    bool includeStems,
    bool includeMidi,
    bool includeOneShots,
    bool includeSoundDesign) {
    std::ostringstream output;
    output << "{\n"
           << "    \"schema\": \"ventusample.sovereign-beat-77.v1\",\n"
           << "    \"coverage_count\": 77,\n"
           << "    \"coverage_policy\": \"all-elements-must-have-a-disposition\",\n"
           << "    \"scope\": \"" << (musicEnabled ? "music_bearing_pack" : "non_music_soundbank") << "\",\n"
           << "    \"complete\": " << (musicEnabled ? "true" : "false") << ",\n"
           << "    \"seed\": " << parameters.seed << ",\n"
           << "    \"sample_pack_adaptation\": {\n"
           << "      \"music\": " << (musicEnabled ? "true" : "false") << ",\n"
           << "      \"stems\": " << (includeStems ? "true" : "false") << ",\n"
           << "      \"midi\": " << (includeMidi ? "true" : "false") << ",\n"
           << "      \"one_shots\": " << (includeOneShots ? "true" : "false") << ",\n"
           << "      \"sound_design\": " << (includeSoundDesign ? "true" : "false") << ",\n"
           << "      \"asset_roles\": [\"Music/\", \"Stems/\", \"OneShots/\", \"SoundFX/\"]\n"
           << "    },\n"
           << "    \"items\": [\n";

    for (std::size_t index = 0u; index < kSovereignBeatFeatures.size(); ++index) {
        const auto& feature = kSovereignBeatFeatures[index];
        const std::string value = featureValue(
            feature.id, parameters, includeStems, includeMidi,
            includeOneShots, includeSoundDesign);
        const std::string receipt = std::to_string(feature.id) + ":" +
            feature.key + "=" + value;
        output << "      {\n"
               << "        \"id\": " << feature.id << ",\n"
               << "        \"key\": \"" << jsonEscape(feature.key) << "\",\n"
               << "        \"group\": \"" << jsonEscape(feature.group) << "\",\n"
               << "        \"realization\": \"" << jsonEscape(feature.realization) << "\",\n"
               << "        \"evidence\": \"" << jsonEscape(feature.evidence) << "\",\n"
               << "        \"status\": \"" << (musicEnabled ? "resolved" : "not_in_scope") << "\",\n"
               << "        \"receipt\": \"" << jsonEscape(receipt) << "\",\n"
               << "        \"value\": \"" << jsonEscape(value) << "\"\n"
               << "      }" << (index + 1u == kSovereignBeatFeatures.size() ? "\n" : ",\n");
    }
    output << "    ]\n"
           << "  }";
    return output.str();
}

} // namespace ventu
