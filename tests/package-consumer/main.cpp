#include <parakeet/engine.hpp>
#include <parakeet/converter.hpp>
#include <parakeet/source_inspector.hpp>

int main() {
    const auto params = parakeet_context_default_params();
    parakeet::Engine engine;
    const auto source = parakeet::inspect_source("not-a-real-parakeet-checkpoint.nemo");
    const auto profiles = parakeet::supported_conversion_profiles();
    return params.n_threads < 0 || engine.is_loaded() ||
                   source.kind != parakeet::SourceKind::missing ||
                   profiles.size() != 1 || profiles.front() != "q8_0"
               ? 1
               : 0;
}
