# Design: Civilization Simulation — Milestone C

**Date:** 2026-07-22  
**Status:** Implemented

## Contract

- Four district types with **2×2** footprints: Residential, Industrial, University, Military.
- Place from City Info (pick type → click NW corner tile); cost **50 gold**; cities start with **100 gold**.
- One of each type per city; footprint must be land, free of city centres / other districts, within Chebyshev distance **3** of the owning city centre.
- City stocks: gold, production, science, defense, iron, equipment.
- End Turn order: base food + **+3 gold**/city → district yields → food→pop conversion.
- District yields: Residential +5 food; Industrial +8 production (+2 iron if footprint covers iron); University +6 science; Military +4 defense and convert 5 iron → 1 equipment when possible.
- Map iron on ~2% of land tiles (side-table); grey marker when fog Visible/Explored.
- Esc or second type-click cancels place mode.

## Modules

- `src/civ/civ_district.*` — pool, placement, yields
- `src/civ/civ_iron.*` — map iron side-table
- City stocks on `CivCity`; UI in `civ_gui.cpp`; markers in `viewport.cpp`
