# Design: Civilization Simulation — Milestone A

**Date:** 2026-07-21  
**Status:** Implementation target

## Product summary

Single-player civilization-scale strategy on an OpenTTD-derived engine. No rival civs. Challenge is world, scale, and consequences of your own decisions. Full vision: settlements → districts → tech → infrastructure → disasters; modding later.

## Technical doctrine

Aggressive **replace-in-place**. Keep OpenTTD map, isometric viewport, UI toolkit, assets. Anything that blocks civ features is removed or patched.

## Milestone A contract (playable)

1. New game on a generated map that is **not** fully known.
2. One **scout** with movement points and sight radius.
3. Fog states per tile: **Unexplored** (shroud), **Explored** (dim), **Visible** (clear).
4. **End Turn** advances early-game calendar (years) and refreshes fog/MP.
5. OpenTTD vehicle/company simulation does **not** run as the main loop in civ mode.

## Out of scope for A

Cities, districts, economy, tech tree, spherical planet, disasters, Python-like mod API, savegame fog persistence (session-correct fog is enough if save surgery is heavy).

## Civ VI exploration model

| State | Render |
|-------|--------|
| Unexplored | Black / void (no terrain detail) |
| Explored | Terrain + grey fog overlay |
| Visible | Full terrain |

Sight uses Chebyshev distance (`DistanceMax`) radius 3. Reveal on move and on End Turn.

## Module layout

`src/civ/` — mode gate, fog side-table, turn/calendar, scout unit, turn UI panel.
