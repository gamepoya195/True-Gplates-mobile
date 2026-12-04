# CONTROLS.md — touch control reference (Krita-mobile style)

GPlates mobile adopts the interaction language of Krita on Android/iOS
(KDE's touch-first painting app): the canvas is the app; everything else is
floating chrome that appears on demand and disappears in canvas-only mode.

## Canvas gestures

| Input                 | Action                                    | Notes |
|-----------------------|-------------------------------------------|-------|
| One-finger drag       | Drag the globe (orbit)                    | ~60°/screen-height; damping matches GPlates desktop drag. |
| Pinch (two fingers)   | Zoom **and** roll the view                | Krita's zoom+rotate canvas gesture; roll can be reset from the TopBar ⤢. |
| Two-finger drag       | Fast globe orbit                          | ~45°/screen-height, for coarse positioning. |
| Tap                   | Query — coordinates + (v1.1) feature info  | Same hit-test as desktop GPlates "Click to query". |
| Long press (450 ms)   | Touch HUD at the finger                   | Krita's brush-HUD pattern; quick tool switching + status. |
| Double tap            | (v1.1) reset view                         | |
| Wheel / trackpad      | Zoom                                      | DeX, One UI desktop mode, Bluetooth mice. |
| Stylus hover (S Pen)  | Live cursor lat/lon in TopBar             | No buttons pressed; perfect for pointing at plates. |

## Floating chrome

- **TopBar** — hamburger (drawer: loaded files, open/load-demo/clear),
  status line, cursor coordinates, reset view (⤢), canvas-only (⛶).
- **Right edge toolbox** (thumb reachable, mirrors Krita's toolbox):
  `↻` drag globe · `☝` pick/query · `📐` measure · `🔍` zoom focus.
- **Time scrubber** (bottom sheet, Krita-animation-style):
  drag to scrub geological time; `⏮ 0 Ma`, `−1`, `▶/⏸` (loops to present day),
  `+1`, `⏭ oldest`, speed presets (1/5/20/50 Ma/s).
- **Touch HUD** (long-press): current tool + time + one-tap tool switching.
- **Feature info card** (bottom-left): latest query position + status.

## Canvas-only mode

Tap ⛶ in the TopBar (or the long-press HUD toggle) to hide every panel —
just the globe and stars. A translucent restore button remains at the
top-left; tapping it brings all chrome back. This mirrors Krita's
canvas-only mode exactly.

## Keyboard shortcuts (DeX / hardware keyboard) — v1.1

`Space` play/pause · `←/→` step 1 Ma · `R` reset view · `Esc` close drawer/HUD.
