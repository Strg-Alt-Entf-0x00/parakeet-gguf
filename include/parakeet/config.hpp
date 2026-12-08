/**
 * @file config.hpp
 * @brief Parakeet GGUF C++ - Central Configuration
 * 
 * All constants, defaults, and configuration parameters in one place.
 * Following modern C++ best practices for configuration management.
 * 
 * Design Philosophy:
 * - No hardcoded paths or model names
 * - Engine-agnostic: works with any Parakeet-compatible GGUF model
 * - Constants for validation and defaults, not restrictions
 * 
 * @author Parakeet Team
 * @date 2026-06-16 (Cleaned up - production ready)
 */

#pragma once

#include <string>
#include <cstdint>

namespace parakeet {
namespace config {

// ============================================================================
// AUDIO PROCESSING CONSTANTS
// ============================================================================

namespace audio {
    // Sample Rates
    inline constexpr uint32_t kParakeetSampleRateHz = 16000;        // Parakeet requires 16kHz
    inline constexpr uint32_t kDefaultInputSampleRateHz = 16000;
    
    // Audio Format
    inline constexpr uint32_t kChannels = 1;                        // Mono
    inline constexpr uint32_t kBitsPerSample = 16;
    
    // Mel Spectrogram
    inline constexpr uint32_t kMelBins = 128;
    inline constexpr uint32_t kFFTSize = 512;
    inline constexpr uint32_t kWindowLength = 400;                  // 25ms at 16kHz
    inline constexpr uint32_t kHopLength = 160;                     // 10ms at 16kHz
    
    // Processing Limits
    inline constexpr float kMinimumDurationSeconds = 0.1f;
    inline constexpr float kMaximumDurationSeconds = 60.0f;         // 1 minute chunks recommended
    
    // Normalization
    inline constexpr float kNormalizationEpsilon = 1e-8f;
    inline constexpr float kPeakNormalizationTarget = 0.95f;
    
} // namespace audio

// ============================================================================
// MODEL CONFIGURATION
// ============================================================================

namespace model {
    // Model Architecture Constants (Parakeet TDT Family)
    // These are used for validation, not hardcoded requirements
    inline constexpr uint32_t kVocabSize = 8192;
    inline constexpr uint32_t kBlankTokenId = 8192;
    inline constexpr uint32_t kTDTDurations = 5;                    // Duration tokens: 0,1,2,3,4
    inline constexpr uint32_t kTotalOutputs = kVocabSize + 1 + kTDTDurations;  // 8198
    
    // Encoder Dimensions (typical values for validation)
    inline constexpr uint32_t kEncoderDModel = 1024;
    inline constexpr uint32_t kEncoderLayers = 24;
    inline constexpr uint32_t kEncoderHeads = 8;
    inline constexpr uint32_t kEncoderHeadDim = 128;
    inline constexpr uint32_t kEncoderFFDim = 4096;
    inline constexpr uint32_t kEncoderSubsamplingFactor = 8;        // 8x downsampling
    
    // Predictor (LSTM)
    inline constexpr uint32_t kPredictorHidden = 640;
    inline constexpr uint32_t kPredictorLayers = 2;
    
    // Joint Network
    inline constexpr uint32_t kJointHidden = 640;
    
    // Frame Timing
    inline constexpr uint32_t kFrameDurationCentiseconds = 8;       // 80ms per encoder frame
    
    // Model File Extension
    inline constexpr const char* kModelFileExtension = ".gguf";
    
    // Quantization types (for reference only)
    enum class Quantization {
        Q4_K,    // 4-bit, smallest, fastest
        Q5_0,    // 5-bit, balanced
        Q8_0,    // 8-bit, high quality
        F16      // 16-bit float, maximum accuracy
    };
} // namespace model

// ============================================================================
// TRANSCRIPTION DEFAULTS
// ============================================================================

namespace transcription {
    // Decoding Parameters
    inline constexpr float kDefaultTemperature = 0.0f;               // Greedy (deterministic)
    inline constexpr int32_t kDefaultBeamSize = 1;                   // Greedy = fastest
    inline constexpr int32_t kMinBeamSize = 1;
    inline constexpr int32_t kMaxBeamSize = 10;
    
    // Chunked Processing
    inline constexpr int32_t kDefaultChunkDurationSeconds = 8;       // 8s chunks
    inline constexpr int32_t kDefaultOverlapDurationSeconds = 2;     // 2s overlap
    inline constexpr int32_t kMinChunkDurationSeconds = 4;
    inline constexpr int32_t kMaxChunkDurationSeconds = 30;
    
    // MAES Beam Decoding (experimental)
    inline constexpr bool kDefaultUseMAES = false;
    inline constexpr int32_t kDefaultMAESSteps = 3;
    inline constexpr float kDefaultMAESGamma = 2.3f;
    inline constexpr int32_t kDefaultMAESBeta = 5;
    
    // Hotword Boosting
    inline constexpr float kDefaultHotwordBoost = 10.0f;
    inline constexpr float kMinHotwordBoost = 0.0f;
    inline constexpr float kMaxHotwordBoost = 20.0f;
    
    // Random Seed
    inline constexpr uint64_t kDefaultRandomSeed = 0;                // 0 = time-based
} // namespace transcription

// ============================================================================
// OPTIMIZATION CONFIGURATION
// ============================================================================

namespace optimization {
    // Threading
    inline constexpr uint32_t kDefaultThreadCount = 8;
    inline constexpr uint32_t kMinThreadCount = 1;
    inline constexpr uint32_t kMaxThreadCount = 64;
    
    // GPU Configuration
    inline constexpr bool kEnableGPUDefault = true;                  // Auto-detect GPU
    inline constexpr int32_t kGPUDeviceIDDefault = 0;                // First GPU
    
    // Flash Attention
    inline constexpr bool kEnableFlashDefault = false;               // Conservative default
    
    // Memory Management
    inline constexpr size_t kAudioBufferSizeMB = 256;                // Audio cache
    inline constexpr size_t kContextMemorySizeMB = 1024;             // GGML context memory
} // namespace optimization

// ============================================================================
// LOGGING CONFIGURATION
// ============================================================================

namespace logging {
    enum class Level {
        SILENT = 0,
        NORMAL = 1,
        VERBOSE = 2,
        DEBUG = 3
    };
    
    inline constexpr Level kDefaultLogLevel = Level::NORMAL;
} // namespace logging

// ============================================================================
// VERSION INFORMATION
// ============================================================================

namespace version {
    // Engine Version (this C++ implementation)
    inline constexpr const char* kParakeetCppVersion = "1.0.0";
    
    /**
     * @brief Get basic version string
     * @return Version string with engine version
     */
    inline std::string get_version_string() {
        return std::string("Parakeet GGUF C++ ") + kParakeetCppVersion;
    }
    
    // Note: Model version and GGML version should be read from:
    // - Model version: from GGUF file metadata
    // - GGML version: from ggml.h header (GGML_VERSION_STRING if available)
} // namespace version

} // namespace config
} // namespace parakeet

