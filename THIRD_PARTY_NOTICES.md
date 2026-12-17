# Third-Party Notices

The root `LICENSE` applies to project-specific contributions. Dependencies
and model weights retain their own terms.

## Build dependencies

- GGML v1.3.0 is fetched from <https://github.com/ggml-org/ggml> and is
  licensed under MIT. CMake installs its full license text.
- `core-logger` is fetched at commit
  `b48fdaafd83ea5623e4d092ae9955388cd355d78`. That revision's license permits
  noncommercial use and requires separate permission for commercial use.
  CMake installs that revision's full `LICENSE`; do not substitute the
  license from a different `core-logger` revision.

## Model weights

The Parakeet TDT 0.6B v3 model is not included in this repository or its
install package. Its Hugging Face model card identifies the weights as
CC-BY-4.0: <https://huggingface.co/nvidia/parakeet-tdt-0.6b-v3>. Preserve the
required attribution and review the model card before redistributing weights.
