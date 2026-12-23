# VidUI v0.1.0

Independent native C++20 UI framework foundation for VidEditX Studio. Windows x64
DLL, C ABI and native D3D11 editor-shaped showcase. This is a first working
framework slice, not the VidEditX editor or a final toolkit.

## Build on GitHub (recommended)
1. Create a new repository (prefer private until you choose the source license).
2. Extract the **source ZIP**, upload the *contents* of its VidUI directory
   including .github/workflows/build.yml. Commit to main.
3. Open Actions → VidUI CI and portable release → windows-x64.
4. Once successful, download the artifact VidUI-0.1.0-Windows-x64; extract its
   inner ZIP and run VidUI-Demo.exe beside VidUI.dll and assets/.
5. Optionally create Git tag v0.1.0 and push it to publish GitHub Release.
   Use only the verified artifact; the optional workflow_dispatch smoke task
   is distinct from the core tests. Tag is not created by this source archive.

The runtime targets Windows 10/11 x64. MSVC static CRT (/MT), system-provided
D3D11/DXGI/Direct2D/DirectWrite/WIC/D3DCompiler. No browser, VC redistributable
installer, FFmpeg, Python or CMake needed to *run* the successfully built
portable demo. Windows driver and OS dependencies still apply.

## Local developer build (requires Visual Studio 2022 C++ and CMake 3.21+)
```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix package
```
Windows demo: click tabs to change selection, media thumbnails to change still,
Play/Stop to move a synthetic playhead, timeline to seek that playhead, Tab and
Enter for keyboard interaction. **No actual video playback or editing**.
Use --smoke to create a hidden native renderer and present one frame; nonzero
exit indicates failure. The graphics demo uses a fit-to-window reference layout,
not the final responsive multiworkspace application.

## Core development (Linux/headless)
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVIDUI_BUILD_DEMO=OFF
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/vidui_benchmark
```

## Framework versions
See framework.json. Application loads only a compatible ABI via vui_get_api(1);
a mismatched ABI returns null. The C interface includes native renderer handles
and host-driven event handling. Release package can be selected by future
VidSetup. Source archive imports require a separate trusted build/toolchain
process, not automatically executed by this DLL.

## Status
See docs/STATUS.md for capabilities, limitations and next milestones.
