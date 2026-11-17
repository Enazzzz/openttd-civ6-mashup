/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_world.cpp Infinite-world Phase 0 scaffold. */

#include "../stdafx.h"
#include "civ_world.h"
#include "../settings_type.h"
#include "../genworld.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

static uint32_t _civ_world_seed = 0;

void CivWorldReset()
{
	_civ_world_seed = 0;
}

void CivWorldApplyNewGameSettings()
{
	/* No preset size UI: always the active slab. */
	_settings_newgame.game_creation.map_x = CIV_ACTIVE_SLAB_BITS;
	_settings_newgame.game_creation.map_y = CIV_ACTIVE_SLAB_BITS;
	if (_settings_newgame.game_creation.generation_seed == GENERATE_NEW_SEED) {
		/* Leave GENERATE_NEW_SEED; StartNewGameWithoutGUI / GenerateWorld will roll it. */
	}
}

void CivWorldSetSeed(uint32_t seed)
{
	_civ_world_seed = seed;
}

uint32_t CivWorldGetSeed()
{
	return _civ_world_seed;
}

std::string CivWorldGetStatusLabel()
{
	const uint side = 1u << CIV_ACTIVE_SLAB_BITS;
	if (_civ_world_seed == 0) {
		return fmt::format("World: infinite · slab {}×{} (seed pending)", side, side);
	}
	return fmt::format("World: seed {} · slab {}×{} (streaming TBD)", _civ_world_seed, side, side);
}
