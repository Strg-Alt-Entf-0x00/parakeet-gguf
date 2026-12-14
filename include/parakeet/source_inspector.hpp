#pragma once

#include <filesystem>
#include <string>

namespace parakeet {

enum class SourceKind {
    missing,
    unsafe_serialized_checkpoint,
    safetensors_candidate,
    existing_gguf,
    unsupported
};

struct SourceInspection {
    SourceKind kind;
    std::filesystem::path path;
    std::string message;
};

// Inspects paths and filenames only. It never opens checkpoint contents.
// Safetensors is recognized as a safe candidate, but native tensor mapping
// is not implemented yet, so no source currently converts to GGUF.
SourceInspection inspect_source(const std::filesystem::path& path);

} // namespace parakeet
