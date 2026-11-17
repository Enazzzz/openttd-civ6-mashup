# Civilization Simulation

**Working title.** A from-source overhaul of [OpenTTD](https://www.openttd.org/) into a single-player, civilization-scale strategy game.

Explore a fogged map, found cities, and grow a society over deep time — Civ VI–inspired exploration with OpenTTD’s build-and-mod philosophy. No rival empires: the challenge is scale, infrastructure, and the consequences of your own decisions.

This repository is the mashup project, **not** an official OpenTTD release. Upstream OpenTTD is available as the `upstream` git remote.

## What’s working now

| Milestone | Status | What you get |
|-----------|--------|--------------|
| **A** — Foundation | Playable | Turn-based loop, fog of war, scout exploration |
| **B** — Settlement | Playable | Found cities, abstract population / growth stages, city markers + City Info panel |
| **C** — Districts & economy | Playable | 2×2 districts, city stocks, iron → equipment chain |
| **D** — Living terrain | Playable | End Turn forest / desert / flood near cities; weighted food yields |
| **E** — Units, city visuals, yields | Playable | Scout + move-only Builder sprites; tiny city building overlays; tile yield hover / Land Info |
| **F** — World scale | Playable | Iron / stone / horses; 512×512 default map; east–west wrap |
| **G** — Progress & peril | Playable | Tech ladder, governments, famine / disease / collapse |
| **H** — Builder improvements | Playable | Chop forest / plant farm (2 MP); farms food 3 |
| **I** — Civ6-esque UI shell | Playable | Top/bottom HUD, End Turn; OpenTTD toolbar/statusbar gone; slim main menu |
| **J** — Infinite world (Phase 0) | Scaffold | No map-size preset; 1024² active slab + seed; architecture draft for streaming |

**In-game:** slim **main menu** (New Game / Load / Options / Quit); New Game skips map size and uses the infinite-world active slab. HUD: top yield bar, bottom unit actions, orange **END TURN**. Found City / Improve on the bottom bar; Menu returns to title.

Product pillars and roadmap: [STRATEGY.md](STRATEGY.md).  
Design specs: [Milestone A](docs/superpowers/specs/2026-07-21-civ-sim-milestone-a-design.md) · [Milestone B](docs/superpowers/specs/2026-07-21-civ-sim-milestone-b-design.md) · [Milestone C](docs/superpowers/specs/2026-07-22-civ-sim-milestone-c-design.md) · [Milestone D](docs/superpowers/specs/2026-07-23-civ-sim-milestone-d-design.md) · [Milestone E](docs/superpowers/specs/2026-07-23-civ-sim-milestone-e-design.md) · [Milestone F](docs/superpowers/specs/2026-07-26-civ-sim-milestone-f-design.md) · [Milestone G](docs/superpowers/specs/2026-07-26-civ-sim-milestone-g-design.md) · [Milestone H](docs/superpowers/specs/2026-07-26-civ-sim-milestone-h-design.md) · [Milestone I UI](docs/superpowers/specs/2026-07-27-civ-sim-milestone-i-ui-shell-design.md) · [Infinite world engine](docs/superpowers/specs/2026-07-27-civ-sim-infinite-world-engine-design.md).

## Not in scope (yet)

Rival civilizations, individual citizen placement, OpenTTD vehicle logistics as the core loop, traditional victory screens. See [STRATEGY.md](STRATEGY.md) for the full track list (spherical world, deeper peril, modding).

## Build (Windows)

**Prerequisites**

- Visual Studio 2022 with C++ workload
- [CMake](https://cmake.org/) 3.16+
- [vcpkg](https://github.com/microsoft/vcpkg) — this tree expects `C:/vcpkg` in `CMakeUserPresets.json` (adjust if yours differs)

From a **VS Developer** shell (or after loading `VsDevCmd.bat`):

```powershell
cmake --preset windows-msvc-vcpkg
cmake --build build --config RelWithDebInfo
.\scripts\run-openttd.ps1
```

Or double-click [`scripts/civ_launcher.bat`](scripts/civ_launcher.bat) for a one-click **Build** / **Run** GUI (Python 3 + tkinter).

You need a graphics base set (e.g. [OpenGFX](https://www.openttd.org/downloads/opengfx-releases/latest)). Put it in `%APPDATA%\OpenTTD\baseset`.

Linux, macOS, and dependency details: [COMPILING.md](COMPILING.md).

## Remotes

| Remote | Purpose |
|--------|---------|
| `origin` | This project — https://github.com/Enazzzz/openttd-civ6-mashup |
| `upstream` | Official OpenTTD — https://github.com/OpenTTD/OpenTTD |

## Contributing & docs

- [CONTRIBUTING.md](CONTRIBUTING.md) — how to contribute
- [CODINGSTYLE.md](CODINGSTYLE.md) — code style
- [known-bugs.md](known-bugs.md) — known issues
- [changelog.md](changelog.md) — history

## License

OpenTTD (and this derivative) is licensed under the **GNU General Public License v2.0**. See [COPYING.md](COPYING.md) and [CREDITS.md](CREDITS.md).
