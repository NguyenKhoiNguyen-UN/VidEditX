# Local verification — v0.1.0 (2026-12-23)

Environment: Linux x86_64 container, GNU C++ 14 (not the Acer laptop).
Windows SDK, MSVC, CMake, Wine and a Windows desktop were not available here.
The Windows code and workflow are supplied for the first GitHub Actions build;
they have not been compiled or run in this environment.

Passed:
- C11 public header compilation.
- C++20 core and test compilation with -O2 -Wall -Wextra -Wpedantic -Werror.
- Core tests: ABI negotiation, nodes, row/flex layout, viewport/clipping,
  click/capture, focus/tab, animation, cached build, removal, invalid inputs,
  virtualization/interval query, bounded queue and C++ wrapper.
- Linux shared-object build, exported vui_get_api symbol and linked core tests.
- AddressSanitizer + UndefinedBehaviorSanitizer tests with leak detection
  disabled (LeakSanitizer was blocked by the container's tracing environment).
- Parsed workflow YAML and JSON package manifest.
- Source ZIP integrity checked.

Illustrative final benchmark run (Linux container, not laptop and not GPU):
- Build interval index, 100,000 intervals: 3.287 ms.
- 10,000 interval queries: 4.353 ms total, 419,998 matches.
- Build 10,000-node scene: 0.431 ms, 840 visible commands.
- 10,000 clean builds: 0.033 ms total, one actual layout pass.

These timings measure isolated CPU-side algorithms; they do not establish
actual UI FPS, GPU performance, startup time, or the app's RAM usage.
