# Parakeet GGUF converter

This project uses NVIDIA's `NeMo-Speech.cpp` ASR converter rather than
maintaining a fork of its checkpoint conversion code. The upstream checkout is
pinned to the commit in `UPSTREAM_COMMIT.txt`; it is downloaded locally by the
converter launcher and is not included in this project.

The local wrapper selects the Parakeet TDT head, defaults to the downloaded
`.nemo` checkpoint, and writes a block-layout GGUF in a separate converted-model
location so it does not overwrite downloaded model files. The C++ loader
accepts the upstream `asr.*` metadata and NeMo tensor names while retaining
support for the project's existing GGUF naming.

Run `tools-py\parakeet_convert_model_gguf.bat` to fetch the pinned source and
install its Python requirements in an isolated Python 3.12 environment on
first use. The converter dependencies and source checkpoint are separate from
the C++ runtime.

Use `tools-py\parakeet_convert_model_gguf.bat --outtype q4_k` or `--outtype f16` to
choose another output type supported by this runtime. FP16 conversion stores
linear weights as F16 while retaining other tensors as F32; the pinned upstream
ASR converter does not offer an all-F32 output type. On Windows, Q4_K conversion
uses the project's built `ggml-base.dll`, which the wrapper detects in standard
local build/install outputs. For a custom location, set `NEMO_SPEECH_GGML_BASE`.
Override the source or destination with
`tools-py\parakeet_convert_model_gguf.bat <source> --outfile <output.gguf>`.

The upstream converter is Apache-2.0 licensed; the Parakeet checkpoint remains
under CC-BY-4.0. The pinned checkout contains the upstream license and notices.
