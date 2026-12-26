# PosterTendies

A native C++ desktop editor for preparing iPhone wallpapers and building Tendies packages.

## Tech stack
- C++20
- Qt 6 Widgets
- CMake
- GitHub Actions (Windows x64 builds)

## Current MVP
- Import PNG, JPG, BMP and WebP images
- iPhone portrait preview
- Scale control
- Export 1179 x 2556 PNG
- Basic motion preview
- Tendies package picker placeholder

**Important:** Native .tendies archive parsing, PosterBoard descriptor editing, depth assets and animated wallpaper export are not implemented yet. The current package picker does not modify or export .tendies files.

## Build locally
Requires Visual Studio 2022 C++ Build Tools, CMake and Qt 6.8.3 (MSVC 2022 64-bit).

~~~powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/msvc2022_64"
cmake --build build --config Release
~~~

## Windows EXE
Every push to main starts the **Build Windows EXE** workflow. Download the PosterTendies-Windows-x64 artifact from the completed GitHub Actions run. It contains the executable and required Qt runtime libraries.

## Roadmap
1. Native Tendies archive inspection
2. PosterBoard descriptor parser and validator
3. Safe resource replacement
4. Depth and motion asset editor
5. Native Tendies export
