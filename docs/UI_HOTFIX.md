# VidUI 0.1.0 — UI hotfix 1

Replace only the four source/test files in this patch, leaving the existing
Windows-only SHA-256 Actions workflow unchanged.

Fixes:
- Text command uses adaptive vertical padding. Compact 15–24 DIP labels no
  longer collapse to a zero-height or tiny DirectWrite layout.
- Keyboard focus indicator is visible only after keyboard traversal; mouse
  clicks no longer draw a focus stripe across the entire timeline.
- Showcase reflows reference coordinates independently across both available
  client axes. Input coordinates are mapped back consistently for timeline
  seeking; image crops adapt to the final aspect ratio instead of stretching.
- Font size increased for compact demo labels. Frame time remains independent
  of monitor resolution; layout updates on resize, not constantly.
- Tabs now replace the active scene with a dedicated layout for Media, Edit,
  Motion, Color, Audio, Deliver. Media clips and mock playhead are interactive;
  every workspace is still a visual reference, not a finished editing tool.
- Header Export opens the Deliver reference page. Actual media processing,
  3D graphics, effects, render jobs, source import and detailed inspector
  controls await VidCore and VidEditX integration.

Verification: headless C++20 regression checks passed, compact-label command
height and pointer/keyboard focus regression tests passed. Extracted showcase
geometry was exercised on Linux at 1366×705, 1280×720 and 1920×1040 for all six
workspaces, validating content bounds and tab hit targets. Native Windows
renderer visual output and performance must be rechecked on the actual laptop
after CI. This patch does not change the public ABI or version tag.
