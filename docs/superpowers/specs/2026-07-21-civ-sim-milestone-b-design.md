# Design: Civilization Simulation — Milestone B

**Date:** 2026-07-21  
**Status:** Implemented

## Contract

- Found city from selected scout tile (**Found City**); scout is not consumed.
- Abstract population + stages: Settlement → Village → Town → City → Metropolis.
- End Turn grows cities from land-tile food yield (radius 2).
- Red city marker on map; click opens City Info panel.
- Min separation 5 tiles (Chebyshev); max 32 cities.

## Module

`src/civ/civ_city.*` — pool, founding, growth. UI in `civ_gui.cpp`.
