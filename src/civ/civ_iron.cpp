/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_iron.cpp Map iron resource markers. */

#include "../stdafx.h"
#include "civ_iron.h"
#include "../map_func.h"
#include "../water_map.h"
#include "../safeguards.h"

static std::unique_ptr<uint8_t[]> _civ_iron;
static uint _civ_iron_size = 0;

void CivIronAllocate()
{
	_civ_iron_size = Map::Size();
	_civ_iron = std::make_unique<uint8_t[]>(_civ_iron_size);
	CivIronReset();
}

void CivIronReset()
{
	if (_civ_iron == nullptr || _civ_iron_size == 0) return;
	std::fill_n(_civ_iron.get(), _civ_iron_size, 0);
}

void CivIronFree()
{
	_civ_iron.reset();
	_civ_iron_size = 0;
}

void CivIronGenerate()
{
	CivIronReset();
	if (_civ_iron == nullptr) return;

	for (TileIndex tile : Map::Iterate()) {
		if (!IsValidTile(tile)) continue;
		if (IsWaterTile(tile) && !IsCoastTile(tile)) continue;
		/* ~2% of land tiles: hash tile index. */
		const uint32_t h = tile.base() * 2654435761u;
		if ((h % 50) == 0) {
			_civ_iron[tile.base()] = 1;
		}
	}
}

bool CivIronHas(TileIndex tile)
{
	if (_civ_iron == nullptr || !IsValidTile(tile)) return false;
	const uint idx = tile.base();
	if (idx >= _civ_iron_size) return false;
	return _civ_iron[idx] != 0;
}
