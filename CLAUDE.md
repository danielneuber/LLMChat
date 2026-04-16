# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

A Qt6/QML desktop chat application using llama.cpp for local LLM inference with Metal GPU acceleration on macOS. C++20, CMake build system.

## Build & Run

```sh
cmake .          # Configure (first time or after CMakeLists changes)
make             # Build
./llm-hmi-chat   # Run
make && ./llm-hmi-chat  # Combined

make llm-hmi-chat_qmllint  # Lint QML files
```

No automated tests exist in this project.

## Code Style

- Format: `.clang-format` (WebKit-based, 140-col limit, Allman braces, 4-space indent)
- Lint: `.clang-tidy` (most checks enabled; magic numbers, namespace comments, unsafe concurrency disabled)
- VS Code is configured with `editor.formatOnSave: true` using clang-format

## Architecture

The app uses a **threaded engine pattern** with Qt signals/slots for thread safety:

```
QML UI  →  LlmEngine (main thread)  →  LlmWorker (QThread)  →  llama.cpp C API
```

**LlmEngine** (`src/LlmEngine.cpp`, `include/LlmEngine.hpp`):
- Central QObject exposed to QML as `engine` context property
- Maintains `QList<Message> m_chatHistory` and builds ChatML prompts (`<|im_start|>...<|im_end|>`)
- Owns **two** worker instances: one for chat, one for autocomplete
- Key signals: `busyChanged`, `tokenGenerated`, `generationFinished`, `errorOccurred`

**LlmWorker** (`src/LlmWorker.cpp`, `include/LlmWorker.hpp`):
- Runs on a dedicated `QThread`; communicates via `Qt::QueuedConnection`
- Calls llama.cpp C API directly: loads model, tokenizes, prefills KV cache, generates tokens
- Sampler chain: temperature (0.7) + min-p (0.05)

**QML layer** (`qml/`):
- `Main.qml` — root `ApplicationWindow` (600×480)
- `ChatView.qml` — `ListView` of messages (user=green, assistant=white) + `AutocompleteField`
- `AutocompleteField.qml` — custom `TextField` with 1-second debounce, ghost-text suggestion, Tab to accept; triggers autocomplete engine for input >3 chars

**EmbeddingStore** (`include/EmbeddingStore.hpp`):
- Header-only cosine-similarity vector store; instantiated but not yet wired into the UI (prepared for RAG)

## Key Configuration (hardcoded in `main.cpp`)

- Model path: `/Users/daniel/Developer/AI/llama.cpp/build/models/qwen2.5-3b-instruct-q4_k_m.gguf`
- Context: 2048 tokens, batch: 512, max generation: 512
- Chat system prompt (German): `"Du bist ein hilfreicher Assistent."`
- Autocomplete system prompt: single-word autocomplete engine instructions

## Dependencies

llama.cpp is statically linked from `${LLAMA_BUILD_DIR}` (set in CMakeLists). Qt libraries: `Qt6::Core`, `Qt6::Quick`. macOS frameworks: Foundation, Accelerate, Metal, MetalKit.
