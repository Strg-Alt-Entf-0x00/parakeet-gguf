#include <parakeet/engine.hpp>

#include <string>
#include <utility>
#include <vector>

int main(int argc, char** argv) {
    const auto params = parakeet_context_default_params();
    parakeet::Engine engine;
    if (params.n_threads < 0 || engine.is_loaded())
        return 1;
    if (argc == 2 || (argc == 3 && std::string(argv[2]) == "--infer")) {
        parakeet::Config config;
        config.use_gpu = false;
        engine.load_model(argv[1], config);
        if (!engine.is_loaded() || engine.blank_id() != 8192)
            return 1;
        if (argc == 3) {
            std::vector<float> silence(16000, 0.0f);
            engine.transcribe(parakeet::AudioData(std::move(silence)));
        }
        return 0;
    }
    return argc == 1 ? 0 : 2;
}
