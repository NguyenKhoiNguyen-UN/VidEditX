# VidUI 0.1.0 — Compact layout hotfix 3

Apply after Hotfix 2. The showcase uses actual client dimensions in the common
chrome and Edit view, with a fixed 42 px title bar, 36 px tabs, 48 px rail,
22 px status bar, bounded media/inspector panels, and a proportional timeline.
At 1366 x 728 client size, media/inspector widths are approximately 236/258 px.
Controls have font sizes independent of window dimensions and maintain grouped
spacing. The preview retains a 16:9 rectangle; timeline coordinates map time
to the new track width. Existing icon shapes, custom titlebar and colors remain.

Other workspace mockups now share the compact chrome and map their body into
the available work area, without globally shrinking the text. Their internal
layouts are not fully rewritten. Min window size 1152 x 640; demo launches
maximized by default, supports restoring/resizing, and keeps the taskbar.
At resize the demo rebuilds the retained scene; it does not rebuild per frame.
Framework ABI and GitHub workflow are unchanged.

Tested: portable core plus extracted demo layout/hit tests at client sizes
1366x728, 1366x768, 1280x720, 1152x640 and 1920x1040 (6 workspaces).
Windows native rendering, DPI variations and actual laptop performance have
not been verified. This remains a showcase, not a complete editor.
