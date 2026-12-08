// engine.hpp - Modern C++ wrapper for Parakeet TDT ASR Engine
//
// Provides a clean, RAII-based interface to the Parakeet C API

#pragma once

#include <parakeet/types.hpp>
#include <string>
#include <vector>
#include <memory>
#include <cstdlib>
#include <limits>

namespace parakeet {

// ============================================================================
// Parakeet ASR Engine
// ============================================================================

class Engine {
public:
    Engine() = default;
    ~Engine() = default;
    
    // Non-copyable, movable
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) = default;
    Engine& operator=(Engine&&) = default;
    
    // ========================================================================
    // Model Loading
    // ========================================================================
    
    /// Load GGUF model from file
    void load_model(const std::string& model_path, const Config& config = Config()) {
        auto params = config.to_c_params();
        ctx_.reset(parakeet_init_from_file(model_path.c_str(), params));
        
        if (!ctx_) {
            throw ModelLoadException(model_path);
        }
        
        // Store config for later use
        config_ = config;
        
        // Apply decoding settings
        apply_decoding_config();
    }
    
    /// Check if model is loaded
    bool is_loaded() const { return ctx_ != nullptr; }
    
    /// Get model info
    int vocab_size() const { 
        check_loaded();
        return parakeet_n_vocab(ctx_.get()); 
    }
    
    int blank_id() const {
        check_loaded();
        return parakeet_blank_id(ctx_.get());
    }
    
    int sample_rate() const {
        check_loaded();
        return parakeet_sample_rate(ctx_.get());
    }
    
    int n_mels() const {
        check_loaded();
        return parakeet_n_mels(ctx_.get());
    }
    
    int frame_dur_cs() const {
        check_loaded();
        return parakeet_frame_dur_cs(ctx_.get());
    }
    
    std::string token_to_str(int token_id) const {
        check_loaded();
        const char* s = parakeet_token_to_str(ctx_.get(), token_id);
        return s ? s : "";
    }
    
    // ========================================================================
    // Transcription
    // ========================================================================
    
    /// Simple transcription (text only)
    std::string transcribe_text(const AudioData& audio) {
        check_loaded();
        validate_audio(audio);
        
        std::unique_ptr<char, decltype(&std::free)> text(
            parakeet_transcribe(ctx_.get(), audio.data(), static_cast<int>(audio.size())),
            &std::free);
        if (!text) {
            throw TranscriptionException("Failed to transcribe audio");
        }
        
        return std::string(text.get());
    }
    
    /// Full transcription with token and word timestamps
    Result transcribe(const AudioData& audio, int64_t t_offset_cs = 0) {
        check_loaded();
        validate_audio(audio);
        
        ResultPtr r(parakeet_transcribe_ex(
            ctx_.get(), 
            audio.data(), 
            static_cast<int>(audio.size()),
            t_offset_cs
        ));
        
        if (!r) {
            throw TranscriptionException("Failed to transcribe audio");
        }
        
        return convert_result(r.get());
    }
    
    /// Chunked transcription (for long audio)
    Result transcribe_chunked(const AudioData& audio, 
                             int64_t t_offset_cs = 0,
                             int chunk_seconds = -1,
                             int overlap_seconds = -1) {
        check_loaded();
        validate_audio(audio);
        
        if (chunk_seconds < 0) chunk_seconds = config_.chunk_seconds;
        if (overlap_seconds < 0) overlap_seconds = config_.overlap_seconds;
        
        ResultPtr r(parakeet_transcribe_chunked(
            ctx_.get(),
            audio.data(),
            static_cast<int>(audio.size()),
            t_offset_cs,
            chunk_seconds,
            overlap_seconds
        ));
        
        if (!r) {
            throw TranscriptionException("Failed to transcribe audio (chunked)");
        }
        
        return convert_result(r.get());
    }
    
    /// Streamed transcription (NeMo-style, best for long audio)
    Result transcribe_streamed(const AudioData& audio,
                              int64_t t_offset_cs = 0,
                              int chunk_seconds = -1,
                              int overlap_seconds = -1) {
        check_loaded();
        validate_audio(audio);
        
        if (chunk_seconds < 0) chunk_seconds = config_.chunk_seconds;
        if (overlap_seconds < 0) overlap_seconds = config_.overlap_seconds;
        
        ResultPtr r(parakeet_transcribe_streamed(
            ctx_.get(),
            audio.data(),
            static_cast<int>(audio.size()),
            t_offset_cs,
            chunk_seconds,
            overlap_seconds
        ));
        
        if (!r) {
            throw TranscriptionException("Failed to transcribe audio (streamed)");
        }
        
        return convert_result(r.get());
    }
    
    // ========================================================================
    // Configuration
    // ========================================================================
    
    /// Update decoding configuration
    void set_config(const Config& config) {
        config_ = config;
        apply_decoding_config();
    }
    
    const Config& get_config() const { return config_; }
    
    // ========================================================================
    // Decoder State Management (NEW - Critical for streaming/multilingual)
    // ========================================================================
    
    /// Reset decoder LSTM state between unrelated utterances
    /// CRITICAL: Must be called between different speakers, languages, or audio sessions
    /// to prevent context bleeding and ensure clean transcriptions
    void reset_decoder_state() {
        check_loaded();
        parakeet_reset_decoder_state(ctx_.get());
    }
    
    /// Set language hint for multilingual models
    /// @param lang_code ISO 639-1 code ("en", "de", "ja") or "auto" for detection
    /// Improves accuracy when language is known, prevents mixing in code-switching
    void set_language_hint(const std::string& lang_code) {
        check_loaded();
        parakeet_set_language_hint(ctx_.get(), lang_code.c_str());
    }
    
    /// Clear hotword/phrase boosting context
    /// Resets CTC-WS trie state for fresh context in new audio segment
    void clear_context() {
        check_loaded();
        parakeet_clear_context(ctx_.get());
    }
    
    // ========================================================================
    // Temperature & Sampling Configuration
    // ========================================================================
    
    /// Set temperature for sampling (0 = greedy)
    void set_temperature(float temperature, uint64_t seed = 0) {
        check_loaded();
        config_.temperature = temperature;
        config_.seed = seed;
        parakeet_set_temperature(ctx_.get(), temperature, seed);
    }
    
    /// Set beam size (1 = greedy)
    void set_beam_size(int beam_size) {
        check_loaded();
        config_.beam_size = beam_size;
        parakeet_set_beam_size(ctx_.get(), beam_size);
    }
    
    /// Enable MAES beam decoding
    void set_maes(bool enable, int num_steps = 3, float gamma = 2.3f, int beta = 5) {
        check_loaded();
        config_.use_maes = enable;
        config_.maes_num_steps = num_steps;
        config_.maes_gamma = gamma;
        config_.maes_beta = beta;
        parakeet_set_maes(ctx_.get(), enable, num_steps, gamma, beta);
    }
    
    /// Set hotwords for boosting
    void set_hotwords(const std::vector<std::string>& hotwords, float boost = 10.0f) {
        check_loaded();
        config_.hotwords = hotwords;
        config_.hotword_boost = boost;
        
        std::vector<const char*> cstrs;
        cstrs.reserve(hotwords.size());
        for (const auto& hw : hotwords) {
            cstrs.push_back(hw.c_str());
        }
        
        parakeet_set_hotwords(ctx_.get(), cstrs.data(), 
                             static_cast<int>(cstrs.size()), boost);
    }
    
    // ========================================================================
    // Advanced: Split Encode/Decode
    // ========================================================================
    
    struct EncodedAudio {
        std::vector<float> frames;  // Encoder output
        int T_enc;                  // Number of frames
        int d_model;                // Model dimension
    };
    
    /// Encode audio to encoder frames
    EncodedAudio encode(const AudioData& audio) {
        check_loaded();
        validate_audio(audio);
        
        int T_enc = 0, d_model = 0;
        std::unique_ptr<float, decltype(&std::free)> frames(
            parakeet_encode(ctx_.get(), audio.data(), static_cast<int>(audio.size()),
                            &T_enc, &d_model),
            &std::free);
        
        if (!frames) {
            throw TranscriptionException("Failed to encode audio");
        }
        
        EncodedAudio encoded;
        encoded.T_enc = T_enc;
        encoded.d_model = d_model;
        encoded.frames.assign(frames.get(), frames.get() + (T_enc * d_model));
        
        return encoded;
    }
    
    /// Decode pre-encoded frames
    Result decode_frames(const EncodedAudio& encoded, int64_t t_offset_cs = 0) {
        check_loaded();
        
        ResultPtr r(parakeet_decode_frames(
            ctx_.get(),
            encoded.frames.data(),
            encoded.T_enc,
            encoded.d_model,
            t_offset_cs
        ));
        
        if (!r) {
            throw TranscriptionException("Failed to decode frames");
        }
        
        return convert_result(r.get());
    }

private:
    ContextPtr ctx_;
    Config config_;
    
    void check_loaded() const {
        if (!ctx_) {
            throw ParakeetException("Model not loaded");
        }
    }

    static void validate_audio(const AudioData& audio) {
        if (audio.sample_rate != static_cast<int>(config::audio::kParakeetSampleRateHz)) {
            throw TranscriptionException("Audio must be mono PCM at 16000 Hz");
        }
        if (audio.size() == 0) {
            throw TranscriptionException("Audio must contain at least one sample");
        }
        if (audio.size() > static_cast<size_t>(std::numeric_limits<int>::max())) {
            throw TranscriptionException("Audio exceeds the maximum supported sample count");
        }
    }
    
    void apply_decoding_config() {
        if (!ctx_) return;
        
        parakeet_set_temperature(ctx_.get(), config_.temperature, config_.seed);
        parakeet_set_beam_size(ctx_.get(), config_.beam_size);
        
        if (config_.use_maes) {
            parakeet_set_maes(ctx_.get(), true, config_.maes_num_steps,
                            config_.maes_gamma, config_.maes_beta);
        }
        
        if (!config_.hotwords.empty()) {
            set_hotwords(config_.hotwords, config_.hotword_boost);
        }
    }
};

} // namespace parakeet
