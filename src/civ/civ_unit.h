/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_unit.h Minimal turn-based scout unit. */

#ifndef CIV_UNIT_H
#define CIV_UNIT_H

#include "../tile_type.h"

static constexpr uint CIV_SCOUT_SIGHT_RADIUS = 3;
static constexpr uint CIV_SCOUT_MAX_MP = 4;

struct CivScout {
	bool exists = false;
	TileIndex tile{};
	uint movement_points = 0;
	bool selected = false;
};

const CivScout &CivGetScout();

void CivUnitReset();
void CivUnitSpawnScoutNearMapCentre();
void CivUnitRefillMovement();
void CivUnitRevealAllSight();

/** Select scout if click is on its tile; otherwise try to move selected scout. Returns true if handled. */
bool CivUnitHandleTileClick(TileIndex tile);

/** Keyboard nudge: dx/dy in tile steps. */
bool CivUnitTryMoveBy(int dx, int dy);

bool CivUnitIsScoutTile(TileIndex tile);

#endif /* CIV_UNIT_H */
