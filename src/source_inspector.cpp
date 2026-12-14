#include <parakeet/source_inspector.hpp>

#include <algorithm>
#include <cctype>
#include <system_error>
#include <vector>

namespace parakeet {
namespace {

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

bool is_unsafe_checkpoint_extension(const std::string& extension) {
    return extension == ".nemo" || extension == ".ckpt" || extension == ".pt" ||
           extension == ".pth" || extension == ".pkl" || extension == ".pickle";
}

SourceInspection make_inspection(SourceKind kind, const std::filesystem::path& path,
                                 const std::string& message) {
    return {kind, path, message};
}

} // namespace

SourceInspection inspect_source(const std::filesystem::path& path) {
    std::error_code error;
    const auto status = std::filesystem::status(path, error);
    if (error || !std::filesystem::exists(status)) {
        return make_inspection(SourceKind::missing, path,
                               "Source path does not exist or cannot be inspected.");
    }

    if (std::filesystem::is_regular_file(status)) {
        const auto extension = lowercase(path.extension().string());
        if (is_unsafe_checkpoint_extension(extension)) {
            return make_inspection(
                SourceKind::unsafe_serialized_checkpoint, path,
                "Refusing serialized checkpoint format '" + extension +
                    "'. It may contain executable pickle data; checkpoint contents were not opened.");
        }
        if (extension == ".safetensors") {
            return make_inspection(
                SourceKind::safetensors_candidate, path,
                "Safetensors is a non-executable candidate format, but Parakeet tensor mapping is not "
                "implemented. No conversion was performed.");
        }
        if (extension == ".gguf") {
            return make_inspection(SourceKind::existing_gguf, path,
                                   "This is already a GGUF runtime model, not a source checkpoint.");
        }
        return make_inspection(SourceKind::unsupported, path,
                               "Unsupported source file type. No file contents were opened.");
    }

    if (!std::filesystem::is_directory(status)) {
        return make_inspection(SourceKind::unsupported, path,
                               "Source must be a regular file or a directory.");
    }

    bool has_safetensors = false;
    bool has_safetensors_index = false;
    std::vector<std::string> unsafe_files;
    std::filesystem::directory_iterator entry(path, error);
    const std::filesystem::directory_iterator end;
    if (error) {
        return make_inspection(SourceKind::unsupported, path,
                               "Cannot enumerate source directory.");
    }
    for (; entry != end; entry.increment(error)) {
        if (error) {
            return make_inspection(SourceKind::unsupported, path,
                                   "Cannot enumerate source directory.");
        }
        std::error_code entry_error;
        if (!entry->is_regular_file(entry_error) || entry_error) {
            continue;
        }
        const auto name = lowercase(entry->path().filename().string());
        const auto extension = lowercase(entry->path().extension().string());
        if (is_unsafe_checkpoint_extension(extension)) {
            unsafe_files.push_back(entry->path().filename().string());
        } else if (extension == ".safetensors") {
            has_safetensors = true;
        } else if (name == "model.safetensors.index.json") {
            has_safetensors_index = true;
        }
    }

    if (!unsafe_files.empty()) {
        return make_inspection(
            SourceKind::unsafe_serialized_checkpoint, path,
            "Refusing source directory containing serialized checkpoint file '" + unsafe_files.front() +
                "'. It may contain executable pickle data; no checkpoint contents were opened.");
    }
    if (has_safetensors_index && has_safetensors) {
        return make_inspection(
            SourceKind::safetensors_candidate, path,
            "Indexed Safetensors files were detected, but Parakeet tensor mapping is not implemented. "
            "No conversion was performed.");
    }
    if (has_safetensors_index) {
        return make_inspection(
            SourceKind::unsupported, path,
            "Incomplete Safetensors source: an indexed source requires both model.safetensors.index.json "
            "and one or more .safetensors shards. No conversion was performed.");
    }
    if (has_safetensors) {
        return make_inspection(
            SourceKind::safetensors_candidate, path,
            "Safetensors files were detected, but no model.safetensors.index.json was found. Native "
            "Parakeet tensor mapping is not implemented; no conversion was performed.");
    }
    return make_inspection(SourceKind::unsupported, path,
                           "No supported source files were found. No conversion was performed.");
}

} // namespace parakeet
