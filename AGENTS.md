# VidUI — project contract

## Product and constraints
- VidUI is a standalone C++20 native UI framework for Windows x64; not the
  VidEditX application, VidCore, or a media decoder. No Electron, WebView, Qt,
  JavaScript or browser renderer. No Lite/Standard/Pro variants. Version releases
  by development version and negotiate capabilities at runtime.
- Target hardware: Acer Aspire A315-51, i3-7020U, Intel HD Graphics 620,
  1366x768, budget for 4 GB RAM and limited SSD space; scale caches when more
  capacity is available. Do not claim this hardware has been benchmarked unless
  a real test run is recorded.
- Design references in design/: approved VidEditX Studio Refined screens.
  Keep dark graphite, #c8f56e lime accent, square corners, clear typography,
  spacing and layout. Do not recreate third-party proprietary interfaces.
  Never paste embedded SVG base64 into model context; inspect only relevant
  SVG structure or render a screenshot. Demo is an approximation, not a
  completed editing application.
- GitHub Actions is the normal build/test/package path. Portable zip must
  include runtime SDK/DLL, demo, assets and documentation. Windows system
  components and compatible drivers are prerequisites, not third-party installs.

## Architecture rules
- Public ABI in include/vidui/vidui.h uses C linkage, opaque handles,
  version/size negotiation and stable structs. No STL types or exception
  propagation over the DLL boundary. Caller/platform must keep handles on their
  owning UI thread. Never free memory across DLL boundaries; producer owns it.
- Keep src/core platform-independent, tests runnable on Linux and Windows.
  Keep Windows graphics in src/render, native OS event loop in host/demo.
- Core retained scene tree, absolute/flex layout, paint command cache, clipped
  visibility and input; add incremental subtree layout and virtualization
  without breaking public semantics. Use interval index / row-range helper
  for dense timeline and list clients; never instantiate millions of widgets.
- D3D11/DXGI baseline; GPU batch solids, preserve draw order and alpha.
  DirectWrite for text, D2D interop for text/complex drawing, WIC for images.
  Use bounded reusable buffers and caches, eliminate redundant state changes
  only when measured. Graceful failure or WARP fallback; no busy idle loop.
  Do not introduce D3D12/Vulkan simply for novelty.
- API contracts for VidCore/App integration must be explicit. Future host
  graphics-device sharing, external GPU textures, resource fences and plugin
  negotiation need versioned ABI extensions; do not invent supported flags.
- Framework selection/source ZIP installation is a future VidSetup feature.
  Validate manifest/ABI/hash, use trusted source only, isolate builds, avoid
  executing untrusted arbitrary imports, support rollback. No runtime
  installer dependencies; optional toolchain managed separately.

## Workflow
1. Read relevant files and docs only. One module/change per task; avoid rewriting unrelated files.
2. Make implementation, tests, and docs consistent. Keep all errors observable.
3. Run headless tests/benchmarks for core changes; build Windows Release via CI
   for platform changes; optional native smoke and real laptop benchmark.
4. Do not claim Windows EXE exists before Actions succeeds; do not claim real
   FPS or verified no dependencies without real Windows tests.
5. Update framework.json, CMake version, ABI if incompatible, CHANGELOG and
   release workflow together. Do not move any existing tags.
