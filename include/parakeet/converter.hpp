#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace parakeet {

enum class ConverterProfile { q8_0 };

struct ConversionOptions {
    ConverterProfile profile = ConverterProfile::q8_0;
    bool overwrite = false;
};

struct ConversionResult {
    std::filesystem::path output;
    std::uint64_t size = 0;
    std::string sha256;
};

// Native, fail-closed converter API.  Only the pinned official
// Parakeet-TDT-0.6B-v3 .nemo archive and Q8_0 profile are supported.
ConversionResult convert_nemo(const std::filesystem::path& source,
                              const std::filesystem::path& output,
                              const ConversionOptions& options = {});
std::vector<std::string> supported_conversion_profiles();

} // namespace parakeet
