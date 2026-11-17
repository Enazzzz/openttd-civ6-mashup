/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_city_visual.cpp Small procedural city building overlays (town-house sprites). */

#include "../stdafx.h"
#include "civ_city_visual.h"
#include "civ_district.h"
#include "../map_func.h"
#include "../water_map.h"
#include "../viewport_func.h"
#include "../sprite.h"
#include "../safeguards.h"

/** One overlay building placed for a city. */
struct CivCityBuilding {
	bool exists = false;
	CivCityID city = -1;
	TileIndex tile{};
	SpriteID sprite = 0x58d; ///< Temperate cottage (town_land.h)
	uint8_t extent_xy = 14;
	uint8_t extent_z = 8;
};

static CivCityBuilding _civ_city_buildings[CIV_MAX_CITIES * CIV_CITY_VISUAL_MAX_BUILDINGS];

/**
 * Small temperate house building sprites (from town_land.h).
 * These are real 3D parent sprites — not ground tiles like HQ.
 */
struct CivHouseGfx {
	SpriteID sprite;
	uint8_t extent_xy;
	uint8_t extent_z;
};

static const CivHouseGfx _civ_house_gfx[] = {
	{ 0x58d, 14, 8 },  ///< tiny cottage
	{ 0x596, 12, 6 },  ///< small house
	{ 0x5a0, 15, 5 },  ///< low house
	{ 0x592, 14, 11 }, ///< town house
	{ 0x5a8, 16, 15 }, ///< larger house
};

/** How many overlay buildings to show from existing stage (no new growth logic). */
static uint CivCityVisualDesiredCount(const CivCity &city)
{
	const uint stage_index = static_cast<uint>(city.stage);
	return std::min(1u + stage_index, CIV_CITY_VISUAL_MAX_BUILDINGS);
}

/** True if a building overlay may sit on this land tile. */
static bool CivCityVisualCanPlace(TileIndex tile, CivCityID owner)
{
	if (!IsValidTile(tile)) return false;
	if (IsWaterTile(tile) && !IsCoastTile(tile)) return false;
	if (CivDistrictIsDistrictTile(tile)) return false;
	CivCityID other = CivCityGetAtTile(tile);
	if (other >= 0 && other != owner) return false;
	return true;
}

void CivCityVisualReset()
{
	for (auto &b : _civ_city_buildings) {
		if (b.exists) MarkTileDirtyByTile(b.tile);
		b = CivCityBuilding{};
	}
}

void CivCityVisualRebuild(CivCityID city)
{
	const CivCity *c = CivCityGet(city);
	for (auto &b : _civ_city_buildings) {
		if (!b.exists || b.city != city) continue;
		MarkTileDirtyByTile(b.tile);
		b = CivCityBuilding{};
	}
	if (c == nullptr) return;

	const uint want = CivCityVisualDesiredCount(*c);
	const int cx = static_cast<int>(TileX(c->tile));
	const int cy = static_cast<int>(TileY(c->tile));
	uint placed = 0;

	for (int radius = 0; radius < 8 && placed < want; radius++) {
		for (int dy = -radius; dy <= radius && placed < want; dy++) {
			for (int dx = -radius; dx <= radius && placed < want; dx++) {
				if (std::max(std::abs(dx), std::abs(dy)) != radius && radius != 0) continue;
				const int x = cx + dx;
				const int y = cy + dy;
				if (x < 0 || y < 0 || x >= static_cast<int>(Map::SizeX()) || y >= static_cast<int>(Map::SizeY())) continue;
				TileIndex t = TileXY(x, y);
				if (!CivCityVisualCanPlace(t, city)) continue;

				bool occupied = false;
				for (const auto &b : _civ_city_buildings) {
					if (b.exists && b.tile == t) {
						occupied = true;
						break;
					}
				}
				if (occupied) continue;

				CivCityBuilding *slot = nullptr;
				for (auto &b : _civ_city_buildings) {
					if (!b.exists) {
						slot = &b;
						break;
					}
				}
				if (slot == nullptr) return;

				const CivHouseGfx &gfx = _civ_house_gfx[placed % lengthof(_civ_house_gfx)];
				slot->exists = true;
				slot->city = city;
				slot->tile = t;
				slot->sprite = gfx.sprite;
				slot->extent_xy = gfx.extent_xy;
				slot->extent_z = gfx.extent_z;
				placed++;
				MarkTileDirtyByTile(t);
			}
		}
	}
}

void CivCityVisualRebuildAll()
{
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		if (CivCityGet(i) != nullptr) CivCityVisualRebuild(i);
	}
}

void CivCityVisualDrawTile(TileIndex tile, int x, int y, int z)
{
	for (const auto &b : _civ_city_buildings) {
		if (!b.exists || b.tile != tile) continue;
		/* Town-house parent sprites need sortable draw (same path as DrawTile_Town). */
		const SpriteBounds bounds{
			{0, 0, 0},
			{b.extent_xy, b.extent_xy, b.extent_z},
			{}
		};
		AddSortableSpriteToDraw(b.sprite, PAL_NONE, x, y, z, bounds);
	}

	/* Fallback: city centre always shows at least a cottage. */
	if (CivCityIsCityTile(tile)) {
		bool has = false;
		for (const auto &b : _civ_city_buildings) {
			if (b.exists && b.tile == tile) {
				has = true;
				break;
			}
		}
		if (!has) {
			const SpriteBounds bounds{{0, 0, 0}, {14, 14, 8}, {}};
			AddSortableSpriteToDraw(0x58d, PAL_NONE, x, y, z, bounds);
		}
	}
}
