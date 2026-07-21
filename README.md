# openttd-civ6-mashup

A from-source overhaul of [OpenTTD](https://www.openttd.org/), aimed at turning the transport sim into its own game with Civilization VI–inspired systems layered onto the OpenTTD engine.

This repository is the mashup project — not an official OpenTTD release mirror. Upstream OpenTTD remains available as the `upstream` git remote for reference and merges.

## Status

Early setup: OpenTTD builds and runs from this tree on Windows (MSVC + vcpkg). Gameplay mashup work comes next.

## Build (Windows)

Prerequisites:

- Visual Studio 2022 with C++ workload
- [CMake](https://cmake.org/) 3.16+
- [vcpkg](https://github.com/microsoft/vcpkg) (this tree uses `C:/vcpkg` in `CMakeUserPresets.json` — adjust if yours differs)

From a **VS Developer** shell (or after loading `VsDevCmd.bat`):

```powershell
cmake --preset windows-msvc-vcpkg
cmake --build build --config RelWithDebInfo
.\scripts\run-openttd.ps1
```

You need a graphics base set (e.g. [OpenGFX](https://www.openttd.org/downloads/opengfx-releases/latest)). Put it in `%APPDATA%\OpenTTD\baseset` or let the in-game content download handle it once bootstrap works.

More detail: [COMPILING.md](COMPILING.md).

## Remotes

| Remote | Purpose |
|--------|---------|
| `origin` | This project — https://github.com/Enazzzz/openttd-civ6-mashup |
| `upstream` | Official OpenTTD — https://github.com/OpenTTD/OpenTTD |

## License

OpenTTD (and this derivative) is licensed under the **GNU General Public License v2.0**. See [COPYING.md](COPYING.md) and [CREDITS.md](CREDITS.md). Third-party libraries ship under their own licenses as documented upstream.
