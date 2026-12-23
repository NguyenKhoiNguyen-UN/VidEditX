# VidUI 0.1.0 — Chrome and icons hotfix 2

This patch replaces the visible native Windows caption in the studio showcase
with a client-rendered title bar, leaving Win32 responsible for system window
management. Resize edges, caption dragging, double-click maximize/restore,
minimize and close are supported. Windows 11 square-corner preference is
best-effort; native Snap Layout hover flyouts are not implemented.

The public ABI v1 gains an optional trailing set_icon function. Check
vui_api.struct_size before using that function. VUI_DRAW_ICON uses source.x
for the glyph ID; glyph paths are normalized in a 20 x 20 coordinate space.
Direct2D caches reusable geometry for each glyph. The paths require no fonts,
external assets or icon packages. Existing ABI fields are unchanged. Rebuild
both the DLL and demo together.

The studio demo uses icons in the title bar, workspace navigation, media tools,
viewer, timeline and track controls; not all controls in the approved design
are implemented. This remains a framework showcase, not a video editor.

Test scope: portable core tests and layout/hit-test checks only. A native Windows
build and live graphics test are required to verify the custom chrome and icons.
