#include <parakeet/converter.hpp>
#include <chrono>
#include <exception>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <string>

int main() {
    try {
        parakeet::ConversionOptions unsupported;
        unsupported.profile = static_cast<parakeet::ConverterProfile>(999);
        parakeet::convert_nemo("missing.nemo", "output.gguf", unsupported);
        return 1;
    } catch (const std::exception&) {
    }

    const auto profiles = parakeet::supported_conversion_profiles();
    if (profiles.size() != 1 || profiles.front() != "q8_0") return 1;

    try {
        parakeet::ConversionOptions q8;
        parakeet::convert_nemo("missing.nemo", "output.gguf", q8);
        return 1;
    } catch (const std::exception& error) {
        std::cout << error.what() << '\n';
    }

    const auto test_root = std::filesystem::temp_directory_path() /
        ("parakeet-converter-safety-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code ec;
    if (!std::filesystem::create_directory(test_root, ec) || ec)
        return 1;
    struct TempDirectoryCleanup {
        std::filesystem::path path;
        ~TempDirectoryCleanup() {
            std::error_code cleanup_error;
            std::filesystem::remove_all(path, cleanup_error);
        }
    } cleanup{test_root};

    const auto source = test_root / "untrusted.nemo";
    const auto output = test_root / "existing.gguf";
    {
        std::ofstream source_file(source, std::ios::binary);
        std::ofstream output_file(output, std::ios::binary);
        if (!source_file || !output_file)
            return 1;
        source_file << "not the pinned model";
        output_file << "preserve existing output";
    }

    parakeet::ConversionOptions overwrite;
    overwrite.overwrite = true;
    try {
        parakeet::convert_nemo(source, output, overwrite);
        return 1;
    } catch (const std::exception&) {
    }
    std::ifstream existing(output, std::ios::binary);
    const std::string contents((std::istreambuf_iterator<char>(existing)),
                               std::istreambuf_iterator<char>());
    if (contents != "preserve existing output")
        return 1;
    return 0;
}
