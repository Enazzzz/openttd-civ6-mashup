# AGENTS.md

## Cursor Cloud specific instructions

This repo is `openttd-civ6-mashup`: a C++20 / CMake fork of OpenTTD turned into a
turn-based "Civilization Simulation" single-player desktop game. There is no
backend, database, or web frontend — the whole product is one native binary
(`openttd`). The new gameplay lives in `src/civ/` and is layered on the OpenTTD
engine in `src/`.

The `README.md` documents the **Windows** build path. The Cloud VM is **Linux**,
so on this VM we build/run the same source with the Linux toolchain (mirroring
`.github/workflows/ci-linux.yml`). Standard commands live in `COMPILING.md` and
that CI file; only the non-obvious caveats are captured below.

### Build / test / run (Linux)

- Configure + build (from repo root):
  - `mkdir -p build && cd build`
  - `CC=gcc CXX=g++ cmake .. -DCMAKE_BUILD_TYPE=RelWithDebInfo`
  - `cmake --build . -j $(nproc)` (full clean build takes ~5-6 min on 4 cores)
  - Produces `build/openttd` (GUI game) and `build/openttd_test` (Catch2 tests).
- Test: `cd build && ctest -j $(nproc) --timeout 120`
- Run the GUI game: a VNC desktop is available on `DISPLAY=:1`. Launch with
  `cd build && DISPLAY=:1 ./openttd`. ALSA "cannot find card" warnings are
  expected (no sound hardware) and harmless. Then drive it via computer use:
  New Game → Generate, then use the **Civilization** panel's **Found City** and
  **End Turn** buttons (End Turn grows city population).

### Non-obvious caveats (important)

- **Use GCC, not the default compiler.** The VM's default `c++`/`cc` resolves to
  Clang, whose default config cannot find `-lstdc++`, so a bare `cmake ..` fails
  the compiler check. Always configure with `CC=gcc CXX=g++` (GCC 13 + its
  libstdc++ are installed). Delete `build/` before reconfiguring if you already
  hit the Clang failure (the broken compiler choice is cached).
- **OpenGFX base set is required at runtime.** The game will not render without a
  graphics base set. The startup update script installs `opengfx-0.6.0` into
  `~/.local/share/openttd/baseset/`. If missing, re-run the update script.
- **`vcpkg` is not needed on Linux.** CMake finds all libs from system `apt`
  packages. `breakpad` (the only vcpkg dep in CI) is optional and simply reports
  "Could NOT find unofficial-breakpad" — builds and runs fine without it.
- **Regression tests need a separate file-copy target.** The `regression_*` ctest
  cases read `.nut`/`.sav` files copied by the `regression_files` custom target,
  which is NOT part of the default `all` build. If you intend to run/inspect the
  regression suite, run `cmake --build . --target regression_files` first (a plain
  `cmake --build .` does not copy them).
- **Known pre-existing test failures (from the fork's own code, not the env).**
  A clean `ctest` currently reports 94/99 passing with 5 expected failures:
  - `WindowDesc - ini_key validity` — the fork's `src/civ/civ_gui.cpp` WindowDescs
    declare an `ini_key` without a matching widget.
  - `regression_regression`, `regression_stationlist`, `regression_gs`,
    `regression_gs_compat` — the fork's `StateGameLoop()` change in
    `src/openttd.cpp` deliberately skips vehicle/AI/Game-Script ticks while civ
    gameplay is active, so the regression AI/GS scripts emit no output.
  Do not treat these as environment breakage.
