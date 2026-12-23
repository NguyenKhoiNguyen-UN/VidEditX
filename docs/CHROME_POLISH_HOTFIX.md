# VidUI 0.1.0 — Chrome polish hotfix 4

Apply after Compact hotfix 3. This targets the original VidEditX SVG design:
centered project title/subtitle, filled geometric brand mark, semibold brand,
smaller consistent workspace tabs, active tab underline, distinct home region,
centered rail labels, active rail indicator, and hover feedback.
The five rail buttons now navigate to existing showcase workspaces.
Settings, Home and menu labels remain visual placeholders.

The retained ABI v1 style flag bits VUI_TEXT_CENTER and VUI_TEXT_BOLD now
request horizontal center alignment and semibold text. The text draw command
uses source.x/source.y for those two booleans. Image and icon commands keep
their existing meanings. DirectWrite format/layout cache keys include both
flags; existing text remains left aligned and normal weight by default.
Rebuild DLL and EXE together. No ABI struct changes or extra dependencies.

Portable core tests and extracted showcase layout/input tests passed for six
workspaces at five viewport sizes (including 1366x728 and 1366x768).
Native Windows rendering remains unverified. The project is a UI showcase.
