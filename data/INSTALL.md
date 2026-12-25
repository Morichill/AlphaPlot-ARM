# Build AlphaPlot

The build uses Qt 6.8.3, a C++17 compiler and GSL built for the target
architecture. Install Qt Base, Qt SVG, Qt Declarative, Qt Tools, Qt Data
Visualization, Qt 5 Compatibility and Qt Shader Tools. Put the selected Qt
kit's `bin` on PATH. The repository supplies QCustomPlot and muParser.

[The build workflow](../.github/workflows/testing.yml) defines the x86-64 and
ARM64 build and smoke-test matrix. It uses Windows Server for the Windows
x86-64 build and a Windows 11 ARM64 runner for native ARM64 execution. Windows
10 x86-64 is a target supported by Qt 6.8 starting at version 1809 and needs a
separate test on Windows 10. The matrix covers 64-bit targets. It does not cover
Windows 10 ARM64, 32-bit x86 or ARMv7. [Qt 6.8 platform support](https://doc.qt.io/qt-6.8/supported-platforms.html)

## Windows

Use the MSVC 2022 developer prompt matching the target and a matching Qt kit.
For ARM64 cross-compilation, install the x86-64 host kit and the ARM64 target
kit of the same Qt version, then use the target kit's qmake launcher from the
MSVC x64-to-ARM64 developer prompt.

From the repository root in PowerShell, with vcpkg and the Qt kit on PATH:

```powershell
$triplet = "x64-windows" # Use arm64-windows for ARM64.
vcpkg install "gsl:$triplet"
$env:GSL_ROOT = Join-Path $env:VCPKG_INSTALLATION_ROOT "installed/$triplet"
$env:PATH = "$(Join-Path $env:GSL_ROOT 'bin');$env:PATH"
mkdir build-release
cd build-release
qmake ../alphaplot.pro CONFIG+=release
nmake
```

With a MinGW Qt kit, use `mingw32-make` and set `GSL_ROOT` to a matching MinGW GSL
installation. If GSL was built as shared libraries, add its `bin` to PATH.
The executable is under `alphaplot` in the build tree. Distributing it requires
the matching Qt and GSL runtime libraries.

## Linux

Install the native GSL and OpenGL development packages. On Ubuntu:

```sh
sudo apt-get install build-essential libgsl-dev libgl-dev libegl1 libgl1-mesa-dri \
  libglu1-mesa-dev libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-image0 \
  libxcb-keysyms1 libxcb-render-util0 libxcb-xkb1 libxcb-xinerama0 libxcb-glx0 \
  libxcb-randr0 libxcb-render0 libxcb-shape0 libxcb-shm0 libxcb-sync1 libxcb-util1 \
  libxcb-xfixes0 libx11-xcb1 libxrender1 libxext6 libxi6 libsm6 libice6 libfontconfig1
mkdir build-release
cd build-release
qmake ../alphaplot.pro CONFIG+=release
make -j2
./alphaplot/alphaplot
```

On Linux, AlphaPlot defaults to X11 when an X11 display is available. You can
select a platform explicitly with `QT_QPA_PLATFORM`. On all platforms the 3D
module selects the OpenGL backend by default. [Qt Data Visualization known issues](https://doc.qt.io/qt-6.8/qtdatavisualization-known-issues.html)

## macOS

Use an architecture-matched Homebrew and GSL installation. Use `x86_64` for
Intel or `arm64` for Apple Silicon.

```sh
brew install gsl
export GSL_ROOT="$(brew --prefix gsl)"
mkdir build-release
cd build-release
qmake ../alphaplot.pro CONFIG+=release QMAKE_APPLE_DEVICE_ARCHS="$(uname -m)"
make -j2
open alphaplot/alphaplot.app
```

## Validation

The integration runner writes JUnit results for desktop startup, project
persistence (plain and compressed), truncated-file rejection, localized UTF-8
data import, PDF export, architecture checks and all nine interface languages.

```sh
python test/run_regression.py PATH_TO_ALPHAPLOT --arch x86_64 --junit regression.xml
```

Use `--arch arm64` for ARM64. Select `--platform windows` on Windows or
`--platform cocoa` on macOS to exercise the native Qt backend explicitly.
On Linux, use `xvfb-run -a` with `--platform xcb` when testing without a display.
Add `--graphics` on a desktop with OpenGL to render a test surface.

Set the interface language in Preferences and restart, or start with
`--lang=CODE`. The available codes include `en`, `ru`, `be`, `zh` (Simplified
Chinese), `de`, `fr`, `ja`, `my` and `hi` (Hindi). Untranslated strings
use the English source. The CI audit checks every extracted message for a
translation and compares its Qt placeholders, line breaks and markup with the
English source.

```sh
python scripts/check_translations.py --require-complete
```
