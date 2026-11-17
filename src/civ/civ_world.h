/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_world.h Infinite-world Phase 0: seed + active slab settings. */

#ifndef CIV_WORLD_H
#define CIV_WORLD_H

#include <cstdint>
#include <string>

/**
 * Active playable slab size as log2 (1024×1024).
 * Phase 0 still uses OpenTTD's finite Map::Allocate; streaming comes later.
 */
static constexpr uint8_t CIV_ACTIVE_SLAB_BITS = 10;

void CivWorldReset();

/** Apply civ world defaults to new-game settings (no player map-size preset). */
void CivWorldApplyNewGameSettings();

/** Seed used for the current / pending new game (0 = unset). */
uint32_t CivWorldGetSeed();

/** Record seed after generation (GenerateWorld may replace GENERATE_NEW_SEED). */
void CivWorldSetSeed(uint32_t seed);

/** HUD / menu status line. */
std::string CivWorldGetStatusLabel();

#endif /* CIV_WORLD_H */
