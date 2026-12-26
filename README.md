# PosterTendies

A native C++ desktop editor for preparing iPhone wallpapers and inspecting Tendies / PosterBoard packages (version 0.4.0).

## Tech stack
- C++20
- Qt 6 Widgets
- CMake
- GitHub Actions (Windows x64 builds)

## Current desktop build
- Import PNG, JPG, BMP and WebP images
- iPhone portrait preview with iPhone 11 selected by default
- 11 device presets, including iPhone SE 2/3, 11, 11 Pro, 12/13 mini, 12/13/14, 14 Pro, 15 Pro, 15 Pro Max, 16, 16 Plus, 16 Pro and 16 Pro Max
- Scale, horizontal and vertical crop positioning
- Brightness, contrast and saturation controls applied consistently to preview and export
- Rotate image in 90-degree steps, flip horizontally / vertically, and reset transforms
- Keyboard shortcuts: Ctrl+O import, Ctrl+S export, Ctrl+R rotate, Ctrl+Shift+R reset, Ctrl+Alt+H/V flip, Ctrl+Shift+S batch export
- Export PNG at the selected device preset resolution using the exact preview crop settings
- Batch export all device presets into a chosen folder
- Drag-and-drop supported image files directly onto the app
- Remember editor settings between launches with local application preferences
- Automatically remember the selected device, zoom, crop position, rotation, flips and image adjustments
- Show source image dimensions and file size
- Lightweight motion preview
- Read-only .tendies / ZIP package inspector
- Detect common top-level container and descriptor(s) package layouts
- Show entry names, compressed / uncompressed sizes, and image / video / plist / descriptor counts
- Search within the package report and save a text report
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
Every successful build on `main` is automatically published as a GitHub Release. Each release includes `PosterTendies-Windows-x64.zip` (EXE plus required Qt runtime files) and `SHA256SUMS.txt`. A short-lived Actions artifact is also uploaded for debugging.

## Release automation

The `Publish Windows Release` workflow waits for a successful `Build Windows EXE` run on `main`, downloads that exact run artifact, packages it, calculates a SHA-256 checksum, and publishes a versioned GitHub Release. Failed builds and pull-request builds are never released.

## Roadmap
1. Inspect and safely extract archive contents into a temporary workspace
2. Parse PosterBoard descriptor metadata and validate required assets
3. Add layer/resource preview
4. Build a real wallpaper package from supported assets
5. Export native .tendies packages
