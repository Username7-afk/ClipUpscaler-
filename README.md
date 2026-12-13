# ClipUpscaler — 4K & 240 FPS AI Video Enhancer

Native Windows desktop application built in **C++17** with a **DirectX 11 + Dear ImGui** UI for GPU-accelerated video upscaling and frame interpolation.

## Features
- **AI Frame Interpolation (60 / 120 / 240 FPS):** Powered by `RIFE (ncnn-vulkan)` with automatic multi-pass multiplier calculation.
- **AI 4K Upscaling:** Powered by `Real-ESRGAN (realesr-animevideov3)` for sharp, artifact-free frames.
- **Hardware NVENC Encoding:** High-profile `H.264 NVENC` (`bt709` color space, subtle `unsharp` filter, `+faststart` flag, and tuned bitrate presets).
- **Modern UI & Drag-and-Drop:** Hardware-accelerated DirectX 11 + Dear ImGui window with Win32 `WM_DROPFILES` support and non-blocking background rendering (`std::thread`).
- **Compile-Time String Encryption:** Custom C++17 `constexpr` XOR string obfuscation (`XorStr.hpp`).

## Build from Source (MinGW-w64)
```bash
g++ -std=c++17 -O2 -s -mwindows src/main.cpp imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp imgui/imgui_impl_win32.cpp imgui/imgui_impl_dx11.cpp -ld3d11 -ldxgi -ld3dcompiler -ldwmapi -o ClipUpscaler.exe
```

## Quick Start (Prebuilt Release)
1. Download `ClipUpscaler-v1.0.zip` from the **Releases** tab (contains `ClipUpscaler.exe` and the `bin/` directory with FFmpeg & AI models).
2. Extract and run `ClipUpscaler.exe`.
3. Drag and drop any `.mp4` or `.mov` file into the window and click **Improve Video**.
