# CMake portability foundation

The Linux x86-64 build supports SDL2 software and Vulkan presentation. Windows uses
the existing native GUI and graphics backends. Runtime packaging is separate.

## Linux ELF

Install CMake 3.21+, Ninja, pkg-config, Python 3, a C++17 compiler and
development packages for SDL2, FreeType, GdkPixbuf, GObject and FFmpeg.
The font test needs DejaVu Sans or a readable TrueType file in TF_FONT.
Set TF_FONT_CJK to a suitable Japanese font file if needed.

```sh
./build.sh elf -j 4 --test
build/linux-elf/TagForceRecomp --help
build/linux-elf/TagForceRecomp --install /path/to/your.iso /path/to/empty-directory
build/linux-elf/TagForceRecomp --verify /path/to/your.iso /path/to/empty-directory
```

The Linux CLI resolves relative paths against the working directory. Start
with a new installation directory. The installer will reject nonempty ones.
The native tests use synthetic data, SDL dummy video and a virtual joystick.
Actual gameplay is unverified. CMake stages the Python translator, TSV tables, a content-based version stamp
and psp_rt.h next to the executable. To try --data, supply the compatible
native TinyCC tree separately. Installed data and game assets are not packaged. The base registration unit is included.
Optional decomp swap modules are excluded from this experimental preset.
The Linux backend currently uses a terminal picker, software display and
in-game text input. It lacks the full Windows launcher, hotkey, diagnostics
and capture interfaces. The Linux menu uses SDL dialogs with a dark palette where supported.
F10 opens the session menu and F11 toggles fullscreen. Direct3D 11 remains
a Windows backend. Linux builds the other 52 runtime units by default.

### Vulkan presentation

Install Vulkan 1.3 headers and glslc for the default build. For a build
without Vulkan, use `./build.sh elf -D TF_LINUX_VULKAN=OFF`. Re-enable
with `-D TF_LINUX_VULKAN=ON` on a previously configured build.

```sh
./build/linux-elf/TagForceRecomp --test-video
./build/linux-elf/TagForceRecomp --test-vulkan
TF_GPU=2 ./build/linux-elf/TagForceRecomp --data /path/to/installed-data
```

The Vulkan path presents the CPU-rendered framebuffer through the existing
Vulkan backend using an SDL surface. GPU primitive replay remains disabled.
If Vulkan initialization fails, normal startup falls back to SDL. The
Vulkan test requires Vulkan and returns failure on fallback. Set
`TF_NO_DIALOG=1` for terminal-only errors.

## Simple build entry points

Run the command that matches your current host. The argument selects the
output target, independently of the host:

| Target | Windows command | Linux/macOS command | Status |
| --- | --- | --- | --- |
| Windows executable | `build.bat exe` | `./build.sh exe` | Implemented (cross compiler required outside Windows) |
| Linux ELF | Requires Linux host | `./build.sh elf` | Experimental x86-64 software backend |
| WebAssembly | `build.bat wasm` | `./build.sh wasm` | Not yet ported |
| macOS Mach-O | `build.bat macho` | `./build.sh macho` | Not yet ported |
| Local native executable | `build.bat native` | `./build.sh native` | Windows and Linux x86-64 |
| Tooling checks | `build.bat checks` | `./build.sh checks` | Portable |

Omitting the target selects `native`. The two wrappers share one Python
driver, which selects a CMake preset. Unsupported targets exit with an
explicit error; they never create fake executables or silently select another
format. Use `--help` for options, `-j 4` to limit parallel jobs, and
`--configure-only` to configure without compiling.

On Windows the batch wrapper uses Python 3 from PATH or the conventional
MSYS2 UCRT64 installation. Set `TF_MSYS2_ROOT` to your MSYS2 installation if
it lives elsewhere. No Bash shell is required for the batch entry point.

The legacy `tools/build.sh` remains available for the supported package build.
The root scripts only build the executable (or run tooling checks), not a
complete release package.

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
The windows-ucrt preset targets Windows.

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

## Native platform services

The runtime path helpers and FFmpeg library discovery now use host-specific
implementations for Windows, Linux and macOS. Run their native tests on a host
with a C++17 compiler using:

```sh
cmake --preset platform-checks
cmake --build --preset platform-checks
ctest --preset platform-checks
```

The fixture exercises actual dynamic library loading and exported symbols,
UTF-8 paths, executable directory discovery, and the configuration override.
Windows runtime builds also enable these tests; Windows cross builds do not
execute target-native tests on the build host.

The platform-checks preset only exercises individual components. Win32 display, audio output, coroutine scheduling, other library
loaders and runtime compilation remain separate portability work. Browser
WebAssembly additionally requires a strategy for static or side-module
libraries and executable-directory semantics.

## Linux x86-64 host coroutine backend

The existing host stack interface has a Linux x86-64 implementation using the
System V ABI and reserved anonymous mappings with an inaccessible guard page.
It preserves a suspended stack's virtual address across release/recommit.
The Windows assembly backend remains in place. Native tests exercise switching,
floating-point control, stack snapshots, protected guard memory, and zero-filled
recommit. Run these with `platform-checks` on Linux x86-64; the Windows runtime
preset also tests the original Windows backend on x86-64.

This backend is not yet a complete Linux application port. Context snapshots
are process-local and architecture/ABI-specific; cross-platform save-state
compatibility is not provided. ARM64, macOS, browser WebAssembly, CET shadow
stacks, and stack-aware sanitizer integration are outside this backend's scope.

## Host virtual memory service

The host allocation site now uses a shared virtual memory reservation service
on Windows and POSIX hosts. Its bounds, page commit/decommit, access protection,
zero-fill and stable address guarantees have native test coverage. The existing
runtime memory ranges are unchanged. The diagnostic timer uses C++17's steady
clock rather than Win32 performance counters. Linux platform checks also
compile the actual host translation unit without linking the application. Linux and macOS have no equivalent crash
reporting handler yet; Windows retains its existing exception reporting.

This service is not available in WebAssembly, whose linear memory does not
provide the same page reservation/protection contract. The native application
link and gameplay execution are still outside the scope of these tests.


## TinyCC host integration

The runtime JIT now obtains its host library through the portable dynamic
library loader and uses native filesystem operations for its object cache.
The packaged Windows layout remains `tcc/libtcc.dll`; native Linux and
macOS look for `tcc/libtcc.so` and `tcc/libtcc.dylib` respectively.
`TF_JIT_TCC`, `TF_JIT_GEN`, `TF_JIT_INC` and `TF_JIT_NOCACHE` remain
available. TinyCC must provide the API/ABI expected by the existing runtime,
including its two-argument relocation function; arbitrary newer builds
are not assumed compatible.

Windows retains `gen/jitcache`. Other hosts use a separate OS/architecture
cache directory (for example `gen/jitcache-linux-x86_64`). Cache replacement
uses the native filesystem rename operation and failures fall back to memory
compilation. The existing cache-key inputs are preserved. Windows still uses
TinyCC's ANSI narrow path convention while host file I/O uses native paths;
POSIX uses UTF-8 paths.

The `platform-checks` preset tests cache preparation, replacement, cleanup,
native Unicode file access and environment overrides, and on Linux compiles
the JIT translation unit as a native object. It does not install TinyCC or
execute generated game modules. Native application startup, preparation of
generated code, full runtime linking, and compatible TinyCC packaging remain
unverified. WebAssembly does not use this dynamic native-code JIT backend.


## Native audio output

Windows continues to use its existing WASAPI/waveOut backends. On Linux and
macOS a new optional SDL2 output device pulls interleaved stereo float audio
from the existing mixer at 48 kHz. The common mixer and rate-control algorithms
are unchanged. Host timing uses the C++17 steady clock and cross-thread
loading/fast-forward flags use atomic variables. The Linux/macOS diagnostic
WAV writer uses native UTF-8 paths.

SDL2 is loaded at runtime, without requiring SDL development headers:
`libSDL2-2.0.so.0` (Linux) or `libSDL2-2.0.0.dylib` (macOS).
Set `TF_SDL2_LIBRARY` to an explicit shared-library path if necessary.
No SDL library is required by the Windows application. If a native device
cannot be opened, audio is disabled rather than aborting the application.
`NO_AUDIO` and `NO_PACE` continue to disable sound output.

Native platform checks on Linux and macOS now require an SDL2 runtime.
Their dummy-device test checks real audio callbacks, close/reopen, no callback
after shutdown, and a WAV containing non-silent samples from the existing
common mixer fed by generated PCM. See the SDL2 public audio API documentation
(https://wiki.libsdl.org/SDL2/SDL_OpenAudioDevice). This validates callback and
mixer integration without a physical audio device. Actual sound output,
device hot-plug/recovery, macOS hardware behavior and browser audio are not
yet verified. Native runtime linking remains separate work.

## Check all runtime sources from Linux

When a MinGW-w64 x86-64 C++ compiler is installed, run
`./build.sh elf -j 4 --test -D TF_CHECK_D3D11_CROSS=ON -D TF_LINUX_VULKAN=ON`.
This compiles 52 native Linux units and cross-compiles the remaining D3D11
source into a separate Windows COFF object, `build/linux-elf/d3d11.obj`.
Only the native objects enter the ELF. Turn the extra check off with
`-D TF_CHECK_D3D11_CROSS=OFF`. The Windows build still links D3D11 normally.
