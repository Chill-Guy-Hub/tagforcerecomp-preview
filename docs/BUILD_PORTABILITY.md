# CMake portability foundation

This is an experimental second build entry point. The legacy build and packaging
scripts remain the supported route to a playable package. This change only
builds the existing Windows runtime or runs portable tooling checks. It does
not provide a native Linux or macOS runtime.

## Tooling checks on any host

Requirements: CMake 3.21+, Ninja, Python 3.8+.

```sh
cmake --preset host-checks
cmake --build --preset host-checks
ctest --preset host-checks
```

These checks use simulated compiler output to exercise shader generation,
incremental caching, and failure recovery. No game files are required.

## Windows runtime in UCRT64

Open the MSYS2 UCRT64 shell. Install the same compiler, headers and shader
compiler used by the legacy build, plus CMake and Ninja:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-binutils \
  mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-ffmpeg \
  mingw-w64-ucrt-x86_64-shaderc mingw-w64-ucrt-x86_64-vulkan-headers
cmake --preset windows-ucrt
cmake --build --preset windows-ucrt --parallel
ctest --preset windows-ucrt
```

The executable is built in `build/windows-ucrt/`; it is not a release package.
The runtime target is still Windows-only.

## Cross-compiling the Windows executable

On a Linux host with x86-64 MinGW GCC, windres, native glslc, Python and
Ninja installed, try:

```sh
cmake --preset windows-cross \
  -DTF_FFMPEG_INCLUDE_DIR=/path/to/target/ffmpeg/include \
  -DTF_VULKAN_INCLUDE_DIR=/path/to/target/vulkan/include
cmake --build --preset windows-cross --parallel
```

Use header sets suitable for the Windows target. The two paths are examples;
do not paste them literally. Tool paths and target SDK paths can be overridden
through CMake cache variables. This preset produces a Windows executable,
not a Linux executable, and is awaiting validation on an actual cross toolchain.
Both runtime builds use the existing source-relative generated shader header
in `gen/`; avoid simultaneous builds in the same source checkout.

## Next stages

- Isolate operating-system services behind interfaces, beginning with
  filesystem, dynamic libraries and device/window management.
- Evaluate SDL3 for common platform services.
- Validate a native Linux build incrementally; then evaluate the macOS and
  ARM64 runtime dependencies.
- Define portable package layouts and test each target on its native OS.

## Validation scope

The new GitHub Actions workflow requests the portable tooling checks on
Windows, Linux and macOS, and a Windows runtime compile using UCRT64. A green
tooling job is not a native application build. No installation, runtime
replay or package assembly is part of this workflow. The original source
build remains available during the transition.
