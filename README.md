# Parakeet ASR GGUF

An embeddable C++20 library for Parakeet ASR models in GGUF format. It exposes a C API and a small RAII-based C++ API; it does not include a command-line application, audio-file decoder, or microphone capture.

Applications provide mono, 16 kHz, floating-point PCM samples. Audio decoding, resampling, and capture can be handled by the application's preferred audio libraries.

## Requirements

- CMake 3.21 or newer
- A C++20 compiler
- Git, for fetching GGML and the header-only logger used internally

GGML is fetched from its upstream Git repository at the pinned `v1.2.0` tag. CUDA, Vulkan, and Metal backends are optional; CPU-only is the default.

## Build and install

```powershell
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=install
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release
```

Enable optional backends at configure time with `-DGGML_CUDA=ON`, `-DGGML_VULKAN=ON`, or `-DGGML_METAL=ON`, as supported by the host and installed toolchains.

On Windows, `build.bat` performs the same configure, build, and install steps. Use `build.bat debug` for a Debug build or `build.bat clean` to remove this project's `build` and `install` output directories.
For deployment, include the GGML runtime DLLs from `install/bin` beside the application executable.

## Use from an application

After installation, make the install prefix discoverable by CMake (for example, through `CMAKE_PREFIX_PATH`) and link the exported target:

```cmake
find_package(ParakeetASR CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE Parakeet::ASR)
```

Basic C++ use:

```cpp
#include <parakeet/engine.hpp>

parakeet::Engine engine;
engine.load_model("models/gguf/model.gguf");

std::vector<float> pcm = obtain_mono_16khz_audio();
parakeet::AudioData audio(std::move(pcm));
parakeet::Result result = engine.transcribe(audio);
```

`AudioData` represents mono 16 kHz PCM. The engine rejects empty input, an incorrect sample rate, and buffers larger than the C API can accept. `Result` contains transcript text, token timings, and word timings. The C++ API also exposes chunked/streamed batch processing and split encode/decode operations.

The C API is available from `<parakeet/parakeet.h>`. Release `parakeet_result` values with `parakeet_result_free`; release the context with `parakeet_free`.

## Models and conversion tools

Model weights are not included. Use the scripts in `tools-py` to download model checkpoints or GGUF files and to prepare the conversion environment. Converted GGUF models are runtime inputs; the library does not assume a model directory or copy models during installation.

FireRed VAD, audio I/O, and microphone capture are intentionally separate dependencies. An embedding application may combine them with this ASR library as needed.

## Local baseline (2026-12-08, CET)

Measured on Windows with a Ryzen 7 9800X3D, RTX 3060 12 GB, 8 inference threads, MSVC 19.50, CUDA 13.3.73, and GGML 1.2.0. Model: `parakeet-tdt-0.6b-v3.q8_0.gguf` (SHA-256 `b53fa7c02b5ba859b21761d418bf939d04a1e36b5cdd86cbb417343142f40fde`).

The corpus CUDA run was recorded at 17:55:56 and the CPU run at 17:57:39; the singing/music checks were recorded at 18:01:44.

On the 73-utterance LibriSpeech dummy validation subset (481.035 seconds of audio; 1,169 reference words), case- and punctuation-normalized WER was **3.59%** on both C++ backends and the original NeMo CPU model (36 substitutions, 5 deletions, 1 insertion).

| Backend | Timing runs per utterance | Aggregate RTF | Per-utterance RTF p50 / p95 | Total inference |
| --- | ---: | ---: | ---: | ---: |
| CPU | 1 | 0.0884 | 0.0891 / 0.0978 | 42.53 s |
| CUDA | 2 | 0.0365 | 0.0389 / 0.0499 | 17.58 s |
| Original NeMo CPU | 1 | 0.0532 | 0.0557 / 0.0885 | 25.61 s |

Compared with NeMo CPU, C++ CPU is about **1.66x slower**; C++ CUDA is about **1.46x faster**. This is not a GPU-to-GPU comparison: the available NeMo/PyTorch environment was CPU-only. Inference times exclude model loading; measured loads were 11 ms (C++ CPU), 1.74 s (C++ CUDA), and 12.01 s (NeMo CPU).

All 73 C++ transcripts matched the original NeMo 3.0.0 PyTorch CPU reference after normalization. For 1,149 matched words, C++ versus NeMo alignment boundary error was 0 ms median; end-boundary p95 was 240 ms. This compares two model alignments, not human-annotated timing gold. The API reports 80 ms encoder-frame timing, and all returned word spans passed basic ordering and duration checks.

A separate 14.054-second singing clip produced 22 word spans on CPU and CUDA; no trusted lyric transcript or human word alignment was available, so lyric accuracy is unverified. An 8.777-second instrumental rock clip produced no words. See the local `.data/baseline` JSONL and reports for utterance-level results and timestamps; corpus provenance is in `.data/raw/audio/librispeech/wav/provenance.json` (no license claim is made).

### GGUF weight-format check (2026-12-08)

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
inference. The detailed checksums, timings, transcript parity, and timestamp
validation are in `.data/baseline/parakeet-format-validation-2026-12-08.json`.
