#include <parakeet/engine.hpp>

int main() {
    const auto params = parakeet_context_default_params();
    parakeet::Engine engine;
    return params.n_threads < 0 || engine.is_loaded() ? 1 : 0;
}
