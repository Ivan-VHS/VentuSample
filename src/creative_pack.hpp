#pragma once

#include "cineforge.hpp"
#include "generator.hpp"
#include "creative_prompt.hpp"
#include "reference_analysis.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ventu {

enum class CreativePackMode {
    Parameters,
    Random,
    Reference
};

struct CreativePackSourcePolicyReport {
    bool eligible{true};
    std::size_t externalSourceInputs{0u};
    std::vector<std::string> blockedReasons;
};

// Automatic distribution is allowed only for packs rendered without external
// audio or instrument inputs. Unverified sources are blocked; no manual review
// state or implied legal clearance is produced.
CreativePackSourcePolicyReport evaluateCreativePackSourcePolicy(
    const Parameters& parameters,
    const std::filesystem::path& referenceAudioPath = {}
);

struct CreativePackSettings {
    std::string packName{"Ventu Creative Pack"};
    CineForgeDomain domain{CineForgeDomain::Game};
    CreativePackMode mode{CreativePackMode::Parameters};
    Parameters music{};
    CreativePromptRecipe promptRecipe{};
    std::string positivePrompt;
    std::string negativePrompt;
    std::uint32_t seed{0u};
    int musicVariations{4};
    bool includeMusic{true};
    bool includeStems{true};
    bool includeMidi{true};
    bool includeOneShots{true};
    bool includeCineForge{true};
    std::filesystem::path referencePath;
    std::filesystem::path outputDirectory;
    ReferenceApplyOptions referenceOptions{};
};

struct CreativePackAudioEvidence {
    std::string relativePath;
    std::string sha256;
    std::uint64_t fileBytes{0u};
    std::uint64_t frames{0u};
    std::uint32_t sampleRateHz{0u};
    std::uint16_t channels{0u};
    std::uint16_t bitsPerSample{0u};
    unsigned technicalScore{0u};
    std::string grade;
    std::string sampleFormat;
    double samplePeakDbfs{-120.0};
    double truePeakEstimateDbtp{-120.0};
    double rmsDbfs{-120.0};
    double dcOffset{0.0};
    std::vector<std::string> automaticRepairs;
};

struct CreativePackRepairRecord {
    std::filesystem::path filePath;
    std::vector<std::string> actions;
};

struct CreativePackQualitySummary {
    std::size_t auditedAssets{0u};
    unsigned minimumTechnicalScore{100u};
    double maximumTruePeakDbtp{-120.0};
    double maximumDcOffset{0.0};
    std::size_t automaticallyRepairedAssets{0u};
    std::vector<std::filesystem::path> automaticallyRepairedFiles;
    std::vector<CreativePackRepairRecord> automaticRepairRecords;
    std::size_t postExportVerifiedAssets{0u};
    unsigned postExportMinimumTechnicalScore{100u};
    double postExportMaximumTruePeakDbtp{-120.0};
    double postExportMaximumDcOffset{0.0};
    bool postExportAuditPassed{false};
    std::vector<CreativePackAudioEvidence> postExportAssets;
};

struct CreativePackResult {
    bool success{false};
    bool automaticBestMode{true};
    bool automaticReleaseEligible{false};
    std::string automaticReleaseDisposition{"blocked_unverified_external_source"};
    CreativePackSourcePolicyReport sourcePolicy;
    CreativePackQualitySummary audioQuality;
    std::filesystem::path packDirectory;
    std::filesystem::path manifestPath;
    std::filesystem::path previewPath;
    std::vector<std::filesystem::path> files;
    ReferenceAnalysis reference;
    bool referenceAnalyzed{false};
    std::uint32_t seed{0u};
    std::string positivePrompt;
    std::string negativePrompt;
    std::string error;
};

bool generateCreativePack(const CreativePackSettings& settings,
                          CreativePackResult& result);

} // namespace ventu
