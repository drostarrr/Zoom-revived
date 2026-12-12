# Zoom Revived (Geometry Dash / Geode mod)

Zoom and pan around the level while paused, for GD 2.2091 + Geode 6.1 (Windows & Mac).
A fresh, independent mod inspired by Zoooom! (written from scratch, not a copy).

## Controls (while paused)
| Input | Does |
|---|---|
| Scroll wheel | Zoom in/out toward the cursor (smooth) |
| Middle-click drag | Move around |
| Left-click drag | Move around while the pause menu is hidden |
| Home | Hide/show the pause menu |

- The menu auto-hides when you zoom in and comes back when you zoom fully out.
- Holding Alt while scrolling doesn't zoom (setting).
- Sideways wheel tilt is ignored, so it won't zoom by accident while panning.
- Popups (settings, quit confirmation) block zooming so you can scroll them normally.
- Zoom/position always reset when the pause menu closes (resume, restart, practice, quit).

## Settings
Zoom speed, max zoom, smooth zoom, invert scroll, show/hide key, auto hide/show menu, left-drag to move, Alt disables zoom, controls hint.

## Build
Same as before: put these files in a new GitHub repo (including `.github/workflows/build.yml`), wait for the Actions build, download **Build Output**, and drop `me.zoom-revived.geode` into `geode/mods`.
