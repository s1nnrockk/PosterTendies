# PosterTendies

A native C++ desktop editor for preparing iPhone wallpapers and inspecting Tendies / PosterBoard packages (version 0.3.0).

## Tech stack
- C++20
- Qt 6 Widgets
- CMake
- GitHub Actions (Windows x64 builds)

## Current desktop build
- Import PNG, JPG, BMP and WebP images
- iPhone portrait preview with iPhone 11 selected by default
- Presets for iPhone 11, 11 Pro, 12/13/14, 14 Pro and 15 Pro Max
- Scale, horizontal and vertical crop positioning
- Rotate image in 90-degree steps and reset transforms
- Keyboard shortcuts: Ctrl+O import, Ctrl+S export, Ctrl+R rotate, Ctrl+Shift+R reset
- Export a 1179 x 2556 PNG using the exact preview crop settings
- Lightweight motion preview
- Read-only .tendies / ZIP package inspector
- Detect common top-level container and descriptor(s) package layouts
- Show entry names, compressed / uncompressed sizes, and image / video / plist counts
- Command-line archive validation mode used by the Windows CI smoke test

## Package inspector limits
The inspector reads the ZIP central directory only. It does not extract files, rewrite descriptors, randomize identifiers, or export a modified .tendies package. ZIP64 and multi-disk ZIP files are not supported in this preview build. The Windows CI creates a tiny descriptor-style test package and validates that the parser recognizes it. Treat the package layout label as a structural hint, not a full compatibility validation.

## Build locally
Requires Visual Studio 2022 C++ Build Tools, CMake and Qt 6.8.3 (MSVC 2022 64-bit).

~~~powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/msvc2022_64"
cmake --build build --config Release
~~~

## Windows EXE
Every push to main starts the Build Windows EXE workflow. Download the PosterTendies-Windows-x64 artifact from the completed GitHub Actions run. It contains the executable and required Qt runtime libraries.

## Roadmap
1. Inspect and safely extract archive contents into a temporary workspace
2. Parse PosterBoard descriptor metadata and validate required assets
3. Add layer/resource preview
4. Build a real wallpaper package from supported assets
5. Export native .tendies packages
