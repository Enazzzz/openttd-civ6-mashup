/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_fog.cpp Per-tile fog of war. */

#include "../stdafx.h"
#include "civ_fog.h"
#include "civ_mode.h"
#include "civ_unit.h"
#include "../map_func.h"
#include "../viewport_func.h"
#include "../gfx_func.h"
#include "../safeguards.h"

static std::unique_ptr<CivFogState[]> _civ_fog;
static uint _civ_fog_size = 0;

void CivFogAllocate()
{
	_civ_fog_size = Map::Size();
	_civ_fog = std::make_unique<CivFogState[]>(_civ_fog_size);
	CivFogReset();
}

void CivFogReset()
{
	if (_civ_fog == nullptr || _civ_fog_size == 0) return;
	std::fill_n(_civ_fog.get(), _civ_fog_size, CivFogState::Unexplored);
}

void CivFogFree()
{
	_civ_fog.reset();
	_civ_fog_size = 0;
}

CivFogState CivFogGet(TileIndex tile)
{
	if (!IsCivMode() || _civ_fog == nullptr || !IsValidTile(tile)) return CivFogState::Visible;
	uint idx = tile.base();
	if (idx >= _civ_fog_size) return CivFogState::Visible;
	return _civ_fog[idx];
}

void CivFogSet(TileIndex tile, CivFogState state)
{
	if (_civ_fog == nullptr || !IsValidTile(tile)) return;
	uint idx = tile.base();
	if (idx >= _civ_fog_size) return;
	if (_civ_fog[idx] == state) return;
	_civ_fog[idx] = state;
	MarkTileDirtyByTile(tile);
}

void CivFogRevealAround(TileIndex centre, uint radius)
{
	if (_civ_fog == nullptr || !IsValidTile(centre)) return;

	const int cx = TileX(centre);
	const int cy = TileY(centre);
	const int r = static_cast<int>(radius);

	for (int dy = -r; dy <= r; dy++) {
		for (int dx = -r; dx <= r; dx++) {
			/* Chebyshev distance (Civ-style diamond/square sight). */
			if (std::max(std::abs(dx), std::abs(dy)) > r) continue;
			const int x = cx + dx;
			const int y = cy + dy;
			if (x < 0 || y < 0 || x >= static_cast<int>(Map::SizeX()) || y >= static_cast<int>(Map::SizeY())) continue;
			TileIndex t = TileXY(x, y);
			if (!IsValidTile(t)) continue;
			CivFogSet(t, CivFogState::Visible);
		}
	}
}

void CivFogRefreshVisibility()
{
	if (_civ_fog == nullptr || _civ_fog_size == 0) return;

	/* Visible → Explored before re-applying current sight. */
	for (uint i = 0; i < _civ_fog_size; i++) {
		if (_civ_fog[i] == CivFogState::Visible) {
			_civ_fog[i] = CivFogState::Explored;
		}
	}

	CivUnitRevealAllSight();
	MarkWholeScreenDirty();
}

bool CivFogIsShrouded(TileIndex tile)
{
	return IsCivGameplayActive() && CivFogGet(tile) == CivFogState::Unexplored;
}
