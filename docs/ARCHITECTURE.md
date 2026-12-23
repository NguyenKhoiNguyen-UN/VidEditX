# Architecture

```text
App / host (Win32 input, app workflows, scheduling)
          | C ABI: vui_get_api(1)
       VidUI DLL
          | retained node tree -> layout -> visible command stream
          | input routing, focus, clipping, rectangle animations
          | headless tests and interval/row virtualization algorithms
          v
D3D11 + DXGI swap chain -> ordered GPU batches
          + Direct2D / DirectWrite / WIC
```

Core: nodes use stable numeric IDs (0 invalid); deletion removes subtrees and
invalidates handles without reusing them. Iterative DFS avoids stack overflow
with deep UI trees. Root nodes are absolute in DIP coordinates. Rows/columns
have fixed sizes + positive flex, padding and gap; child clipping is opt-in.
A clean scene reuses its command stream. A mutation rebuilds the current scene,
so dirty-subtree caching is a next step. Hit test traverses painted interactive
nodes in reverse draw order with inherited clipping and disabled state.
Click requires matching button-down and button-up; Tab selects the next
visible interactive item; Enter activates it. Event routing returns activation
IDs, while the application owns behavior. Animations interpolate rects with
smoothstep; the host supplies elapsed seconds via tick. All contexts and
renderers have single owning UI thread affinity.

Rendering: D3D11 BGRA swap chain, hardware device or WARP fallback. Rectangles
are clipped on CPU then consecutive draws are grouped into one dynamic vertex
buffer (4096 quads). Text/image commands retain draw order by switching to
Direct2D; this incurs interop cost and is a profiling target. HLSL compiled once
at renderer initialization with OS D3DCompiler. Text uses DirectWrite layout
cache (512 entries); WIC image cache constrained to 64 MiB / 64 images, clears
when budget reached. Font size cache bounded by its discrete size range.
No per-frame browser or child HWND. Demo waits for messages when idle.
DXGI resize recreates backbuffer and D2D target. Native graphics failure
returns an error; host can destroy/recreate renderer. GPU device-loss recovery
is not automatic. No native GPU tests on Linux.

Independent versioning: C ABI version 1, exported function table plus struct
size, no allocation ownership crosses modules. Source and binary package
manifest describe version, arch, capabilities, and entrypoint. A future
VidSetup resolves compatible versions and validates hashes/signatures. A future
VidCore bridge can import shared D3D device/texture handles via a versioned ABI
extension; not part of initial ABI.
