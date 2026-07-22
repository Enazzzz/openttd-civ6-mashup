# openttd-civ6-mashup

A from-source overhaul of [OpenTTD](https://www.openttd.org/) into **Civilization Simulation** (working title): a single-player civilization-scale strategy game with Civ VI–inspired exploration and OpenTTD’s build-and-mod philosophy.

See [STRATEGY.md](STRATEGY.md) for product pillars and tracks. Specs: [Milestone A](docs/superpowers/specs/2026-07-21-civ-sim-milestone-a-design.md), [Milestone B](docs/superpowers/specs/2026-07-21-civ-sim-milestone-b-design.md).

This repository is the mashup project — not an official OpenTTD release mirror. Upstream OpenTTD remains available as the `upstream` git remote.

## Status

**Milestone A:** turn-based loop, fog of war, scout exploration.  
**Milestone B:** found cities, abstract population / growth stages, city markers + City Info panel. Use **Found City** on the civ panel; **End Turn** grows population.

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

You need a graphics base set (e.g. [OpenGFX](https://www.openttd.org/downloads/opengfx-releases/latest)). Put it in `%APPDATA%\OpenTTD\baseset`.

More detail: [COMPILING.md](COMPILING.md).

## Remotes

| Remote | Purpose |
|--------|---------|
| `origin` | This project — https://github.com/Enazzzz/openttd-civ6-mashup |
| `upstream` | Official OpenTTD — https://github.com/OpenTTD/OpenTTD |

## License

OpenTTD (and this derivative) is licensed under the **GNU General Public License v2.0**. See [COPYING.md](COPYING.md) and [CREDITS.md](CREDITS.md).
