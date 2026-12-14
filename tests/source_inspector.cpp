#include <parakeet/source_inspector.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

namespace {

struct Fixture {
    fs::path root;

    Fixture() {
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        root = fs::current_path() / ("parakeet-source-inspector-test-data-" + std::to_string(nonce));
        fs::create_directories(root);
    }

    ~Fixture() {
        std::error_code ignored;
        fs::remove_all(root, ignored);
    }

    fs::path file(const std::string& name) const {
        const auto path = root / name;
        std::ofstream(path, std::ios::binary).put('\0');
        return path;
    }

    fs::path directory(const std::string& name) const {
        const auto path = root / name;
        fs::create_directories(path);
        return path;
    }
};

bool expect_kind(const fs::path& path, parakeet::SourceKind expected) {
    const auto result = parakeet::inspect_source(path);
    if (result.kind == expected) {
        return true;
    }
    std::cerr << "Unexpected inspection result for " << path << ": " << result.message << '\n';
    return false;
}

} // namespace

int main() {
    Fixture fixture;

    for (const auto* extension : {".nemo", ".ckpt", ".pt", ".pth", ".pkl", ".pickle"}) {
        if (!expect_kind(fixture.file(std::string("model") + extension),
                         parakeet::SourceKind::unsafe_serialized_checkpoint)) {
            return 1;
        }
    }

    const auto nemo_dir = fixture.directory("nemo-source");
    fixture.file("ignored.txt");
    std::ofstream(nemo_dir / "model.nemo", std::ios::binary).put('\0');
    if (!expect_kind(nemo_dir, parakeet::SourceKind::unsafe_serialized_checkpoint)) {
        return 1;
    }

    const auto safe_dir = fixture.directory("hf-safetensors");
    std::ofstream(safe_dir / "model.safetensors.index.json") << "{}";
    std::ofstream(safe_dir / "model-00001-of-00001.safetensors", std::ios::binary).put('\0');
    if (!expect_kind(safe_dir, parakeet::SourceKind::safetensors_candidate)) {
        return 1;
    }

    const auto unindexed_dir = fixture.directory("unindexed-safetensors");
    std::ofstream(unindexed_dir / "model.safetensors", std::ios::binary).put('\0');
    if (!expect_kind(unindexed_dir, parakeet::SourceKind::safetensors_candidate)) {
        return 1;
    }

    const auto incomplete_dir = fixture.directory("incomplete-safetensors");
    std::ofstream(incomplete_dir / "model.safetensors.index.json") << "{}";
    if (!expect_kind(incomplete_dir, parakeet::SourceKind::unsupported)) {
        return 1;
    }

    const auto mixed_dir = fixture.directory("mixed-source");
    std::ofstream(mixed_dir / "model.safetensors.index.json") << "{}";
    std::ofstream(mixed_dir / "model.safetensors", std::ios::binary).put('\0');
    std::ofstream(mixed_dir / "unsafe.PTH", std::ios::binary).put('\0');
    if (!expect_kind(mixed_dir, parakeet::SourceKind::unsafe_serialized_checkpoint)) {
        return 1;
    }

    if (!expect_kind(fixture.file("already.gguf"), parakeet::SourceKind::existing_gguf) ||
        !expect_kind(fixture.directory("empty"), parakeet::SourceKind::unsupported) ||
        !expect_kind(fixture.root / "does-not-exist", parakeet::SourceKind::missing)) {
        return 1;
    }

    return 0;
}
