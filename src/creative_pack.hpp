#pragma once

#include "cineforge.hpp"
#include "generator.hpp"
#include "creative_prompt.hpp"
#include "reference_analysis.hpp"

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

struct CreativePackQualitySummary {
    std::size_t auditedAssets{0u};
    unsigned minimumTechnicalScore{100u};
    double maximumTruePeakDbtp{-120.0};
    double maximumDcOffset{0.0};
};

struct CreativePackResult {
    bool success{false};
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
