/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_unit.cpp Minimal turn-based scout. */

#include "../stdafx.h"
#include "civ_unit.h"
#include "civ_fog.h"
#include "civ_gui.h"
#include "civ_city.h"
#include "../map_func.h"
#include "../water_map.h"
#include "../viewport_func.h"
#include "../window_func.h"
#include "../safeguards.h"

static CivScout _civ_scout;

const CivScout &CivGetScout()
{
	return _civ_scout;
}

void CivUnitReset()
{
	if (_civ_scout.exists) MarkTileDirtyByTile(_civ_scout.tile);
	_civ_scout = CivScout{};
}

static bool CivIsWalkable(TileIndex tile)
{
	if (!IsValidTile(tile)) return false;
	/* Milestone A: land only (no ocean swimming). Coasts/beaches OK if not pure water. */
	if (IsWaterTile(tile) && !IsCoastTile(tile)) return false;
	return true;
}

void CivUnitSpawnScoutNearMapCentre()
{
	CivUnitReset();

	const int cx = static_cast<int>(Map::SizeX() / 2);
	const int cy = static_cast<int>(Map::SizeY() / 2);

	TileIndex found = INVALID_TILE;
	/* Spiral search for a walkable land tile near centre. */
	for (int radius = 0; radius < static_cast<int>(std::max(Map::SizeX(), Map::SizeY())) && found == INVALID_TILE; radius++) {
		for (int dy = -radius; dy <= radius && found == INVALID_TILE; dy++) {
			for (int dx = -radius; dx <= radius && found == INVALID_TILE; dx++) {
				if (std::max(std::abs(dx), std::abs(dy)) != radius && radius != 0) continue;
				const int x = cx + dx;
				const int y = cy + dy;
				if (x < 1 || y < 1 || x >= static_cast<int>(Map::MaxX()) || y >= static_cast<int>(Map::MaxY())) continue;
				TileIndex t = TileXY(x, y);
				if (CivIsWalkable(t)) found = t;
			}
		}
	}

	if (found == INVALID_TILE) {
		found = TileXY(std::min(cx, static_cast<int>(Map::MaxX()) - 1), std::min(cy, static_cast<int>(Map::MaxY()) - 1));
	}

	_civ_scout.exists = true;
	_civ_scout.tile = found;
	_civ_scout.movement_points = CIV_SCOUT_MAX_MP;
	_civ_scout.selected = true;
	CivFogRevealAround(_civ_scout.tile, CIV_SCOUT_SIGHT_RADIUS);
	MarkTileDirtyByTile(_civ_scout.tile);
	ScrollMainWindowToTile(_civ_scout.tile);
}

void CivUnitRefillMovement()
{
	if (!_civ_scout.exists) return;
	_civ_scout.movement_points = CIV_SCOUT_MAX_MP;
	InvalidateWindowData(WindowClass::CivTurnPanel, 0);
}

void CivUnitRevealAllSight()
{
	if (!_civ_scout.exists) return;
	CivFogRevealAround(_civ_scout.tile, CIV_SCOUT_SIGHT_RADIUS);
}

static bool CivUnitTryMoveTo(TileIndex dest)
{
	if (!_civ_scout.exists || !_civ_scout.selected) return false;
	if (!IsValidTile(dest) || !CivIsWalkable(dest)) return false;
	if (_civ_scout.movement_points == 0) return false;

	const uint dist = DistanceManhattan(_civ_scout.tile, dest);
	if (dist == 0) return true;
	/* Adjacent (including diagonal) only — one MP per step. */
	if (DistanceMax(_civ_scout.tile, dest) != 1) return false;
	if (dist > _civ_scout.movement_points) return false;

	MarkTileDirtyByTile(_civ_scout.tile);
	_civ_scout.tile = dest;
	_civ_scout.movement_points -= dist;
	CivFogRevealAround(_civ_scout.tile, CIV_SCOUT_SIGHT_RADIUS);
	MarkTileDirtyByTile(_civ_scout.tile);
	InvalidateWindowData(WindowClass::CivTurnPanel, 0);
	return true;
}

bool CivUnitHandleTileClick(TileIndex tile)
{
	if (!IsValidTile(tile)) return false;

	/* City centres are handled by CivCityHandleTileClick first in the viewport. */

	if (!_civ_scout.exists) return false;

	if (tile == _civ_scout.tile) {
		_civ_scout.selected = true;
		InvalidateWindowData(WindowClass::CivTurnPanel, 0);
		return true;
	}

	if (_civ_scout.selected) {
		/* Do not path onto a city tile via click-move; open city instead is handled above. */
		if (CivCityIsCityTile(tile)) return false;
		return CivUnitTryMoveTo(tile);
	}
	return false;
}

bool CivUnitTryMoveBy(int dx, int dy)
{
	if (!_civ_scout.exists) return false;
	_civ_scout.selected = true;
	const int x = static_cast<int>(TileX(_civ_scout.tile)) + dx;
	const int y = static_cast<int>(TileY(_civ_scout.tile)) + dy;
	if (x < 0 || y < 0 || x >= static_cast<int>(Map::SizeX()) || y >= static_cast<int>(Map::SizeY())) return false;
	return CivUnitTryMoveTo(TileXY(x, y));
}

bool CivUnitIsScoutTile(TileIndex tile)
{
	return _civ_scout.exists && tile == _civ_scout.tile;
}
