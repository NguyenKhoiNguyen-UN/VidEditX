# v0.1.0 scope and verification

This release deliberately implements a foundation, rather than pretending all
future product functionality is complete.

Implemented:
- C++20 retained scene, layout (absolute/row/column), iterative traversal,
  clip and viewport culling of draw commands, reverse-order hit test.
- Input pointer press/release/cancel, focus/tab/enter, rect easing; bounded host-side move-event coalescing helper, C++ RAII component builder.
- Clean frame command reuse, fixed-cap rectangle buffer, text and image caches.
- Interval index and visible-row range algorithms (host must use them to avoid
  creating offscreen nodes). Headless tests and benchmark.
- D3D11 / DXGI renderer + D2D, DWrite, WIC; hardware/WARP selection.
- Win32 demonstration based on Refined SVG edit screen, interactive selection,
  synthetic playhead, no video engine. All eight design SVGs in source handoff.
- C ABI 1, manifest, CMake, Windows/Linux GitHub Actions, portable ZIP release.

Not yet implemented:
- Full widget library (text edit/IME, menus, combo box, docking, drag-and-drop,
  shortcuts/modifier input, accessibility/UI Automation, complex vector paths,
  gradients, SVG parsing, rounded shapes intentionally not needed).
- Per-subtree incremental layout, spatial hit index, native host integration of the coalescing queue,
  glyph atlas, GPU sprite batching, texture sharing with VidCore, configurable
  dynamic cache budget, persistent user preferences, comprehensive device loss.
  Current paint build visits tree nodes; rendering culls invisible commands.
- Full VidEditX screens and real media processing (separate projects). No
  standalone framework manager, ZIP source builder, or updater in this release.
- Native Windows build/smoke, runtime dependency audit, actual i3-7020U/HD620 FPS,
  memory and driver benchmark have yet to be run. No Windows executable supplied
  until CI builds one. Headless tests do not validate DirectX implementation.

Targets for eventual laptop tests: 1366×768, 60 Hz UI with p95 <=16.67 ms,
idle low CPU, 300 MB idle memory goal; report measured frame distributions,
working set, cold start and GPU driver details, not just averages.
