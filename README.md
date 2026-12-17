# Parakeet ASR GGUF

[![Version](https://img.shields.io/badge/version-1.0.0-blue.svg)](https://github.com/Strg-Alt-Entf-0x00/parakeet-gguf)
[![License](https://img.shields.io/badge/license-PolyForm%20Noncommercial-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C++-20-orange.svg)](https://isocpp.org/)

An embeddable C++20 library for Parakeet ASR models in GGUF format. It exposes a C API and a small RAII-based C++ API; it does not include a command-line application, audio-file decoder, or microphone capture.

Applications provide mono, 16 kHz, floating-point PCM samples. Audio decoding, resampling, and capture can be handled by the application's preferred audio libraries.

## Requirements

- CMake 3.21 or newer
- A C++20 compiler
- Git, for fetching GGML and the header-only logger used internally

GGML is fetched from its upstream Git repository at the pinned v1.3.0
release commit. CUDA, Vulkan, and Metal backends are optional; CPU-only is
the default.

## Build and install

On Windows, the build script configures, builds, tests, and installs the CPU
backend by default:

```powershell
.\build.ps1
.\build.ps1 -Configuration Debug
.\build.ps1 -Backend CUDA
.\build.ps1 -Backend VULKAN
```

For other platforms, configure and build with CMake 3.21 or newer, then run
CTest and install using the generated build directory:

```sh
cmake -S . -B <build-directory> -DCMAKE_BUILD_TYPE=Release
cmake --build <build-directory> --parallel
ctest --test-dir <build-directory> --output-on-failure
cmake --install <build-directory>
```

Enable optional backends at configure time with `-DGGML_CUDA=ON`,
`-DGGML_VULKAN=ON`, or `-DGGML_METAL=ON`, as supported by the host and
installed toolchains. For deployment on Windows, include the GGML runtime

## Verification status

The Windows CPU profile built successfully against GGML v1.3.0
(`1b7fc2e968acd728a254926a97e673ce375e0942`) and passed CTest 3/3. This
includes public API, source-inspector, converter-safety, install, and
package-consumer checks. CUDA/Vulkan benchmark and perceptual quality reruns
remain open; the historical numbers below use GGML 1.2.0.
DLLs from the installation binary directory beside the application executable.
Build logs include a timestamp and the selected backend.

## Use from an application

After installation, make the install prefix discoverable by CMake (for example, through `CMAKE_PREFIX_PATH`) and link the exported target:

```cmake
find_package(ParakeetASR CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE Parakeet::ASR)
```

For native model import, also link the optional converter component:

```cmake
target_link_libraries(my_app PRIVATE Parakeet::Converter)
```

The converter API is available from `<parakeet/converter.hpp>`; the installed
`parakeet-convert` CLI uses the same component. Applications that only load
GGUF models do not need to link the converter.

Basic C++ use:

```cpp
#include <parakeet/engine.hpp>

parakeet::Engine engine;
engine.load_model("path/to/model.gguf");

std::vector<float> pcm = obtain_mono_16khz_audio();
parakeet::AudioData audio(std::move(pcm));
parakeet::Result result = engine.transcribe(audio);
```

`AudioData` represents mono 16 kHz PCM. The engine rejects empty input, an incorrect sample rate, and buffers larger than the C API can accept. `Result` contains transcript text, token timings, and word timings. The C++ API also exposes chunked/streamed batch processing and split encode/decode operations.

The C API is available from `<parakeet/parakeet.h>`. Release `parakeet_result` values with `parakeet_result_free`; release the context with `parakeet_free`.

## Models and conversion status

Model weights are not included in the public source. The runtime consumes
GGUF files. The native `parakeet-convert` command provides source inspection
and a pinned native `.nemo` conversion path:

```powershell
parakeet-convert inspect .models\py\parakeet-tdt-0.6b-v3.nemo
```

It identifies `.nemo`, `.ckpt`, `.pt`, `.pth`, `.pkl`, and `.pickle` as
serialized checkpoint formats. The inspection API does not open checkpoint
contents. No Python process is launched by inspection or conversion.

The native conversion API and CLI support only:

- source: SHA-256-pinned NVIDIA Parakeet TDT 0.6B v3 `.nemo`
- profile: `q8_0`

No F16 or Q4_K native profile is claimed. The `.nemo` parser is bounded:
it reads the tar/config/tokenizer data and nested ZIP metadata, streams tensor
storage views, never executes or unpickles Python code, and writes through
a unique temporary GGUF then atomically publishes it. Use `--overwrite`
explicitly to replace an existing output. The pinned local archive has been
converted and checked with the GGUF reader and runtime: all 701 tensor names,
shapes, types, and offsets match the Q8_0 reference, and model loading plus a
CPU inference smoke test pass. All tensor payloads match the reference except
the analytically regenerated positional-encoding tensor, whose values differ
by at most 2.5e-4 due to floating-point math implementation. Full audio-quality
parity against the NeMo reference has not yet been measured for this native
conversion.

The local model cache contains the pinned
`.models\py\parakeet-tdt-0.6b-v3.nemo` source and converted GGUF reference
files. The legacy Python tooling under `tools-py` is a differential
development reference, not the native converter.

Converted GGUF models are runtime inputs; the library does not assume a model
directory or copy models during installation.

FireRed VAD, audio I/O, and microphone capture are intentionally separate dependencies. An embedding application may combine them with this ASR library as needed.

## Local baseline (2026-12-08, CET)

Historical measurement recorded with GGML 1.2.0: Windows with a Ryzen 7 9800X3D, RTX 3060 12 GB, 8 inference threads, MSVC 19.50, and CUDA 13.3.73. Model: `parakeet-tdt-0.6b-v3.q8_0.gguf` (SHA-256 `b53fa7c02b5ba859b21761d418bf939d04a1e36b5cdd86cbb417343142f40fde`). This is not a GGML 1.3.0 benchmark and must not be presented as such until rerun.

The corpus CUDA run was recorded at 17:55:56 and the CPU run at 17:57:39; the singing/music checks were recorded at 18:01:44.

On the 73-utterance LibriSpeech dummy validation subset (481.035 seconds of audio; 1,169 reference words), case- and punctuation-normalized WER was **3.59%** on both C++ backends and the original NeMo CPU model (36 substitutions, 5 deletions, 1 insertion).

| Backend | Timing runs per utterance | Aggregate RTF | Per-utterance RTF p50 / p95 | Total inference |
| --- | ---: | ---: | ---: | ---: |
| CPU | 1 | 0.0884 | 0.0891 / 0.0978 | 42.53 s |
| CUDA | 2 | 0.0365 | 0.0389 / 0.0499 | 17.58 s |
| Original NeMo CPU | 1 | 0.0532 | 0.0557 / 0.0885 | 25.61 s |

Compared with NeMo CPU, C++ CPU is about **1.66x slower**; C++ CUDA is about **1.46x faster**. This is not a GPU-to-GPU comparison: the available NeMo/PyTorch environment was CPU-only. Inference times exclude model loading; measured loads were 11 ms (C++ CPU), 1.74 s (C++ CUDA), and 12.01 s (NeMo CPU).

All 73 C++ transcripts matched the original NeMo 3.0.0 PyTorch CPU reference after normalization. For 1,149 matched words, C++ versus NeMo alignment boundary error was 0 ms median; end-boundary p95 was 240 ms. This compares two model alignments, not human-annotated timing gold. The API reports 80 ms encoder-frame timing, and all returned word spans passed basic ordering and duration checks.

A separate 14.054-second singing clip produced 22 word spans on CPU and CUDA; no trusted lyric transcript or human word alignment was available, so lyric accuracy is unverified. An 8.777-second instrumental rock clip produced no words. Raw fixtures and per-utterance benchmark reports are local development artifacts and are not distributed with the public source. The Hugging Face dataset card does not provide a clear license; verify its terms before redistributing any files.

### GGUF weight-format check (2026-12-08, 20:05 CET)

The pinned NeMo ASR converter does not provide an all-FP32 output. Its `f16`
profile stores linear weights as FP16 while keeping other tensors in FP32; the
`q4_k` profile likewise keeps some alignment-sensitive tensors in FP16/FP32.
All three converter profiles below completed CPU and CUDA inference on the same
73-utterance set. CPU timing uses one run per clip; CUDA uses two; inference
timings exclude model loading.

| Output type | Model size | CPU WER / aggregate RTF | CUDA WER / aggregate RTF | Normalized transcript match vs NeMo (CPU / CUDA) |
| --- | ---: | ---: | ---: | ---: |
| Q8_0 (default) | 714.5 MB | 3.59% / 0.0884 | 3.59% / 0.0365 | 73 / 73 |
| F16 | 1,296.7 MB | 3.59% / 0.0786 | 3.59% / 0.0389 | 73 / 73 |
| Q4_K | 421.5 MB | 3.59% / 0.0694 | 3.51% / 0.0382 | 66 / 67 |

On this limited corpus, F16 and Q8_0 produced identical normalized transcripts;
Q4_K differed on some clips but had the same CPU WER and one fewer CUDA word
error. These results are a baseline, not a guarantee of equal quality on other
audio. Q8_0 remains the default balanced profile; choose F16 for exact observed
transcript parity or Q4_K for the smallest file and fastest measured CPU
inference.

## License

The software is provided under the
[PolyForm Noncommercial License 1.0.0](LICENSE). For commercial licensing,
contact the project owner through
[GitHub](https://github.com/Strg-Alt-Entf-0x00).

Parakeet model weights are governed by NVIDIA's separate CC-BY-4.0 terms and
are not included in this repository. Review the model card before downloading
or using them. Licenses for GGML and core-logger are installed alongside the
package. See [Third-Party Notices](THIRD_PARTY_NOTICES.md) for the pinned
dependency revisions and model-license reference.
