# Changelog

Notable user-facing changes are recorded here.

## [Unreleased]

### Changed

- Updated the GGML runtime dependency from v1.2.0 to v1.3.0.
- Preserved existing CPU/CUDA/Vulkan/Metal graph and scheduler behavior.
- Kept PTQ1.0 and other experimental quantization formats out of the release
  until Parakeet quality and backend support are measured.
- Existing throughput measurements remain dated GGML 1.2.0 baselines; rerun
  them with the same model and corpus before publishing 1.3.0 performance claims.
- Standardized Windows builds, installation, and timestamped build logs.
- Updated model tools to store source checkpoints and GGUF files separately.
- Pinned the internal logging dependency for reproducible builds.
- Updated project licensing and documentation.

### Added

- Added Windows CPU build and test workflow.

### Fixed

- Corrected model-storage defaults and converter library discovery.
