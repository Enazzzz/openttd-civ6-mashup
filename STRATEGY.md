---
last_updated: 2026-07-26
---

# Strategy — Civilization Simulation (working title)

## Target problem

Players want the pride and responsibility of growing a civilization over deep time, without the arms race of rival empires. Traditional 4X games center conquest; OpenTTD centers micromanaging vehicles. Neither delivers “guide humanity from a settlement to a planet-spanning society where the enemy is complexity and the world.”

## Our approach

Heavily reshape OpenTTD’s C++ engine into a **grand civilization management / 4X evolution simulator**: turn-based, single civilization, Civ VI–inspired exploration and districts, OpenTTD’s philosophy of infrastructure and moddability. **Aggressive replace-in-place** — keep map, viewport, assets, and shell; remove or patch anything that blocks civ features (vehicle tick loop, company-as-transport-firm win condition, always-visible map, etc.).

## Who it's for

Players who love Civilization’s long-arc decisions and OpenTTD’s “build something lasting” feeling, and prefer solitary mastery of scale over multiplayer competition.

## Key metrics

- Time to first meaningful turn loop (End Turn + calendar) that feels intentional
- Exploration: fog of war feels like Civ VI (unexplored / explored / visible)
- Later: attachment signals (named cities, infrastructure pride) and collapse tension

## Tracks

1. **Foundation** — Turns, fog, scout exploration (Milestone A)
2. **Settlement** — Cities, growth stages, abstract population (Milestone B)
3. **Districts & economy** — Multi-tile districts, production chains (not trucks) (Milestone C)
4. **World**
   - **D — Living terrain** (done): End Turn forest / desert / flood; weighted food
   - **E — Presentation & units** (done): Scout + Builder sprites; city overlays; tile yields
   - **F — World scale** (done): iron / stone / horses; larger default map; east–west wrap
   - **H — Builder improvements** (done): chop forest / plant farm
   - **J — Infinite / procedural** (Phase 0 scaffold): no size preset; active slab + seed; [engine draft](docs/superpowers/specs/2026-07-27-civ-sim-infinite-world-engine-design.md)
   - **Spherical** (long-term)
5. **Progress & peril** (Milestone G done) — Continuous tech ladder, governments-as-modifiers, famine/disease/collapse
5b. **UI shell** (Milestone I done) — Civ6-esque HUD; OpenTTD toolbar/statusbar removed from civ play
6. **Modding** (next) — Front-end scripts/API (OpenTTD-inspired)

## Not working on (for now)

Rival civilizations, individual citizen placement, full OpenTTD vehicle logistics as the core loop, traditional victory screens.
