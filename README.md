# Sun Through Windows

An SKSE plugin for Skyrim Special Edition / Anniversary Edition (1.6.1170) that lets sunlight come in through interior
windows and move with the time of day. It uses the game's own shadow-casting lights, so it works with ENB (no
Community Shaders needed).

## What it does

- In an interior, finds the windows (shapes whose texture path contains "window"), works out where the sun is for the
  game hour, and puts a shadow-casting spotlight outside the sunny windows nearest you, aimed in through the window.
  The beam is fitted to the window's size. Things in its path (beams, posts, furniture, people) cast shadows.
- Each room's compass is worked out from its door to the outside, so the sun comes in on the side of the building
  that really faces it.
- The light fades in after sunrise, turns orange when the sun is low, and fades out at sunset. Nothing at night.
- The room's light-shaft (haze) objects, such as ELFX's and vanilla's `FXAmbBeam` meshes, turn with the sun.
- No records, no placed objects, nothing in the save: the lights are scene lights only, and the shafts are only turned
  on screen.

## F1 menu (SKSE Menu Framework)

Status (room, windows found, which are lit), on/off, windows lit at once, brightness, beam size, turning the light
shafts, an extra compass turn, a red test colour, and **Save room report**.

**Save room report** writes `Documents\My Games\Skyrim Special Edition\SKSE\SunThroughWindows Reports\Room <name>
<date>.txt`: settings, time and sun, the room, its doors and compass, the windows found, the lights, the game's
active shadow-casting lights, the light shafts, placed lights, every object in the room with its 3D, shaders and
textures, what is in the middle of the screen, and the load order. Send it when a room's windows are not lit.

## Known limits

- The game draws at most 4 shadow-casting lights at once. In rooms where ELFX and torches already use them (busy
  inns), the sun light may not show from some places.
- Skyrim interiors have no real holes behind their windows, so walls and roof do not block the beam; it is fitted to
  the window instead. Windows whose slats are only painted on (Whiterun) give a window-shaped patch, not slat stripes.
- Windows whose texture path does not contain "window" are not found (add words in the INI, or send a room report).
- Interiors only.

## Requirements

- SKSE64 for 1.6.1170, Address Library for SKSE Plugins.
- SKSE Menu Framework for the F1 page (optional: without it, use the INI).

## Building

CommonLibSSE-NG (env var `CommonLibSSEPath_NG`), vcpkg, Visual Studio 2022: `cmake --preset vs2022-windows`, then
build the Release configuration. The DLL stays in `build\Release`.

## Files

- `src/Main.cpp` - the plugin
- `SunThroughWindows.ini` - settings (goes next to the DLL in `SKSE\Plugins`)
- `dist/SunThroughWindows-<version>.zip` - the release zip (built on the author's PC)
- `VERSION` - the version; a push to main that changes it or the zip uploads the zip to Nexus

## License

Copyright (C) 2026 tonycubed2

Sun Through Windows is free software: you can redistribute it and/or modify it under the terms of the GNU General
Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any
later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License in `LICENSE` for
more details.

It is built with CommonLibSSE NG (GPL-3.0-or-later WITH Modding Exception AND GPL-3.0 Linking Exception) and links
MinHook (BSD 2-Clause License, Copyright (C) 2009-2017 Tsuda Kageyu). `src/SKSEMenuFramework.h` is SKSE Menu
Framework's API header (MIT License). The download includes `LICENSE.txt` (the full GPL-3.0 text) and `README.txt`.
