/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_resource.cpp Map strategic resources. */

#include "../stdafx.h"
#include "civ_resource.h"
#include "../map_func.h"
#include "../water_map.h"
#include "../safeguards.h"

static std::unique_ptr<uint8_t[]> _civ_res;
static uint _civ_res_size = 0;

const char *CivResourceTypeName(CivResourceType type)
{
	switch (type) {
		case CivResourceType::None: return "None";
		case CivResourceType::Iron: return "Iron";
		case CivResourceType::Stone: return "Stone";
		case CivResourceType::Horses: return "Horses";
	}
	NOT_REACHED();
}

SpriteID CivResourceSprite(CivResourceType type)
{
	switch (type) {
		case CivResourceType::None: return 0;
		case CivResourceType::Iron: return SPR_CARGO_IRON_ORE;
		case CivResourceType::Stone: return SPR_CARGO_STEEL;
		case CivResourceType::Horses: return SPR_CARGO_LIVESTOCK;
	}
	NOT_REACHED();
}

void CivResourceAllocate()
{
	_civ_res_size = Map::Size();
	_civ_res = std::make_unique<uint8_t[]>(_civ_res_size);
	CivResourceReset();
}

void CivResourceReset()
{
	if (_civ_res == nullptr || _civ_res_size == 0) return;
	std::fill_n(_civ_res.get(), _civ_res_size, static_cast<uint8_t>(CivResourceType::None));
}

void CivResourceFree()
{
	_civ_res.reset();
	_civ_res_size = 0;
}

void CivResourceGenerate()
{
	CivResourceReset();
	if (_civ_res == nullptr) return;

	for (TileIndex tile : Map::Iterate()) {
		if (!IsValidTile(tile)) continue;
		if (IsWaterTile(tile) && !IsCoastTile(tile)) continue;

		/* Exclusive buckets from tile hash: ~2% iron, ~2% stone, ~1.5% horses. */
		const uint32_t h = tile.base() * 2654435761u;
		const uint32_t bucket = h % 67;
		if (bucket == 0) {
			_civ_res[tile.base()] = static_cast<uint8_t>(CivResourceType::Iron);
		} else if (bucket == 1) {
			_civ_res[tile.base()] = static_cast<uint8_t>(CivResourceType::Stone);
		} else if (bucket == 2 || bucket == 3) {
			/* Slightly rarer horses: only half of these two buckets (~1.5%). */
			if ((h / 67) % 2 == 0) {
				_civ_res[tile.base()] = static_cast<uint8_t>(CivResourceType::Horses);
			}
		}
	}
}

CivResourceType CivResourceGet(TileIndex tile)
{
	if (_civ_res == nullptr || !IsValidTile(tile)) return CivResourceType::None;
	const uint idx = tile.base();
	if (idx >= _civ_res_size) return CivResourceType::None;
	return static_cast<CivResourceType>(_civ_res[idx]);
}

bool CivResourceHas(TileIndex tile, CivResourceType type)
{
	return CivResourceGet(tile) == type;
}

bool CivResourceHasAny(TileIndex tile)
{
	return CivResourceGet(tile) != CivResourceType::None;
}

void CivResourceClear(TileIndex tile)
{
	if (_civ_res == nullptr || !IsValidTile(tile)) return;
	const uint idx = tile.base();
	if (idx >= _civ_res_size) return;
	_civ_res[idx] = static_cast<uint8_t>(CivResourceType::None);
}
