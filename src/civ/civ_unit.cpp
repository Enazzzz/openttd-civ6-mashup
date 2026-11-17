/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_unit.cpp Turn-based Scout + Builder (move + improve). */

#include "../stdafx.h"
#include "civ_unit.h"
#include "civ_fog.h"
#include "civ_gui.h"
#include "civ_city.h"
#include "civ_district.h"
#include "civ_map.h"
#include "../map_func.h"
#include "../water_map.h"
#include "../clear_map.h"
#include "../tile_map.h"
#include "../viewport_func.h"
#include "../window_func.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

static CivUnit _civ_units[CIV_MAX_UNITS];

const char *CivUnitTypeName(CivUnitType type)
{
	switch (type) {
		case CivUnitType::Scout: return "Scout";
		case CivUnitType::Builder: return "Builder";
	}
	NOT_REACHED();
}

uint CivUnitMaxMP(CivUnitType type)
{
	switch (type) {
		case CivUnitType::Scout: return CIV_SCOUT_MAX_MP;
		case CivUnitType::Builder: return CIV_BUILDER_MAX_MP;
	}
	NOT_REACHED();
}

uint CivUnitSightRadius(CivUnitType type)
{
	switch (type) {
		case CivUnitType::Scout: return CIV_SCOUT_SIGHT_RADIUS;
		case CivUnitType::Builder: return CIV_BUILDER_SIGHT_RADIUS;
	}
	NOT_REACHED();
}

SpriteID CivUnitSprite(CivUnitType type)
{
	/*
	 * Prefer figurative humanoid / construction sprites — never road vehicles or HQ.
	 * Horserider statue = explorer/scout; office construction stage = builder at work.
	 */
	switch (type) {
		case CivUnitType::Scout: return SPR_STATUE_HORSERIDER_09;
		case CivUnitType::Builder: return SPR_CNST2_OFFICE_01;
	}
	NOT_REACHED();
}

PaletteID CivUnitPalette(CivUnitType type)
{
	switch (type) {
		case CivUnitType::Scout: return PAL_NONE;
		case CivUnitType::Builder: return PAL_NONE;
	}
	NOT_REACHED();
}

const CivUnit *CivUnitGet(CivUnitID id)
{
	if (id < 0 || id >= static_cast<CivUnitID>(CIV_MAX_UNITS)) return nullptr;
	if (!_civ_units[id].exists) return nullptr;
	return &_civ_units[id];
}

const CivUnit *CivUnitGetSelected()
{
	for (const auto &u : _civ_units) {
		if (u.exists && u.selected) return &u;
	}
	return nullptr;
}

CivUnitID CivUnitGetAtTile(TileIndex tile)
{
	if (!IsValidTile(tile)) return -1;
	for (CivUnitID i = 0; i < static_cast<CivUnitID>(CIV_MAX_UNITS); i++) {
		if (_civ_units[i].exists && _civ_units[i].tile == tile) return i;
	}
	return -1;
}

bool CivUnitIsUnitTile(TileIndex tile)
{
	return CivUnitGetAtTile(tile) >= 0;
}

bool CivUnitIsScoutTile(TileIndex tile)
{
	CivUnitID id = CivUnitGetAtTile(tile);
	if (id < 0) return false;
	return _civ_units[id].type == CivUnitType::Scout;
}

/** Deselect every unit in the pool. */
static void CivUnitClearSelection()
{
	for (auto &u : _civ_units) {
		u.selected = false;
	}
}

/** Allocate an empty unit slot, or -1 if full. */
static CivUnitID CivUnitAllocSlot()
{
	for (CivUnitID i = 0; i < static_cast<CivUnitID>(CIV_MAX_UNITS); i++) {
		if (!_civ_units[i].exists) return i;
	}
	return -1;
}

void CivUnitReset()
{
	for (auto &u : _civ_units) {
		if (u.exists) MarkTileDirtyByTile(u.tile);
		u = CivUnit{};
	}
}

static bool CivIsWalkable(TileIndex tile)
{
	if (!IsValidTile(tile)) return false;
	/* Land only (no ocean swimming). Coasts/beaches OK if not pure water. */
	if (IsWaterTile(tile) && !IsCoastTile(tile)) return false;
	return true;
}

const char *CivBuilderWorkName(CivBuilderWork work)
{
	switch (work) {
		case CivBuilderWork::None: return "None";
		case CivBuilderWork::Chop: return "Chop Forest";
		case CivBuilderWork::Farm: return "Plant Farm";
	}
	NOT_REACHED();
}

/** True if tile may become a farm field. */
static bool CivBuilderCanFarmTile(TileIndex tile)
{
	if (!IsValidTile(tile)) return false;
	if (CivCityIsCityTile(tile)) return false;
	if (CivDistrictIsDistrictTile(tile)) return false;
	if (!IsTileType(tile, TileType::Clear)) return false;
	if (IsClearGround(tile, ClearGround::Fields)) return false;
	if (IsClearGround(tile, ClearGround::Desert)) return false;
	if (IsClearGround(tile, ClearGround::Rocks)) return false;
	return true;
}

CivBuilderWork CivUnitBuilderWorkAvailable()
{
	const CivUnit *u = CivUnitGetSelected();
	if (u == nullptr || u->type != CivUnitType::Builder || !u->selected) return CivBuilderWork::None;
	if (u->movement_points < CIV_BUILDER_WORK_MP_COST) return CivBuilderWork::None;

	const TileIndex tile = u->tile;
	if (IsTileType(tile, TileType::Trees)) return CivBuilderWork::Chop;
	if (CivBuilderCanFarmTile(tile)) return CivBuilderWork::Farm;
	return CivBuilderWork::None;
}

std::string CivUnitBuilderWorkButtonLabel()
{
	const CivBuilderWork work = CivUnitBuilderWorkAvailable();
	if (work == CivBuilderWork::None) {
		const CivUnit *u = CivUnitGetSelected();
		if (u != nullptr && u->type == CivUnitType::Builder) {
			return "Improve (unavailable)";
		}
		return "Improve (select Builder)";
	}
	return fmt::format("{} ({} MP)", CivBuilderWorkName(work), CIV_BUILDER_WORK_MP_COST);
}

/** Nearest city within bonus distance, or -1. */
static CivCityID CivUnitNearestCityForBonus(TileIndex tile)
{
	CivCityID best = -1;
	uint best_dist = UINT_MAX;
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		const CivCity *c = CivCityGet(i);
		if (c == nullptr) continue;
		const uint dist = CivDistanceMaxWrap(c->tile, tile);
		if (dist <= CIV_BUILDER_BONUS_CITY_DIST && dist < best_dist) {
			best_dist = dist;
			best = i;
		}
	}
	return best;
}

bool CivUnitBuilderTryWork()
{
	CivUnit *sel = nullptr;
	for (auto &u : _civ_units) {
		if (u.exists && u.selected) {
			sel = &u;
			break;
		}
	}
	if (sel == nullptr || sel->type != CivUnitType::Builder) return false;

	const CivBuilderWork work = CivUnitBuilderWorkAvailable();
	if (work == CivBuilderWork::None) return false;
	if (sel->movement_points < CIV_BUILDER_WORK_MP_COST) return false;

	const TileIndex tile = sel->tile;
	switch (work) {
		case CivBuilderWork::Chop:
			MakeClear(tile, ClearGround::Grass, 3);
			{
				CivCityID cid = CivUnitNearestCityForBonus(tile);
				CivCity *c = CivCityGetMutable(cid);
				if (c != nullptr) c->production += static_cast<int32_t>(CIV_BUILDER_CHOP_PRODUCTION);
			}
			break;
		case CivBuilderWork::Farm:
			MakeClear(tile, ClearGround::Fields, 3);
			break;
		case CivBuilderWork::None:
			return false;
	}

	sel->movement_points -= CIV_BUILDER_WORK_MP_COST;
	MarkTileDirtyByTile(tile);
	CivGuiInvalidateAll();
	return true;
}

/** Spiral-search for a walkable land tile near \a cx,\a cy. */
static TileIndex CivUnitFindWalkableNear(int cx, int cy)
{
	TileIndex found = INVALID_TILE;
	for (int radius = 0; radius < static_cast<int>(std::max(Map::SizeX(), Map::SizeY())) && found == INVALID_TILE; radius++) {
		for (int dy = -radius; dy <= radius && found == INVALID_TILE; dy++) {
			for (int dx = -radius; dx <= radius && found == INVALID_TILE; dx++) {
				if (std::max(std::abs(dx), std::abs(dy)) != radius && radius != 0) continue;
				const int x = cx + dx;
				const int y = cy + dy;
				if (x < 1 || y < 1 || x >= static_cast<int>(Map::MaxX()) || y >= static_cast<int>(Map::MaxY())) continue;
				TileIndex t = TileXY(x, y);
				if (CivIsWalkable(t) && !CivUnitIsUnitTile(t) && !CivCityIsCityTile(t)) found = t;
			}
		}
	}
	return found;
}

void CivUnitSpawnScoutNearMapCentre()
{
	CivUnitReset();

	const int cx = static_cast<int>(Map::SizeX() / 2);
	const int cy = static_cast<int>(Map::SizeY() / 2);

	TileIndex found = CivUnitFindWalkableNear(cx, cy);
	if (found == INVALID_TILE) {
		found = TileXY(std::min(cx, static_cast<int>(Map::MaxX()) - 1), std::min(cy, static_cast<int>(Map::MaxY()) - 1));
	}

	CivUnitID slot = CivUnitAllocSlot();
	if (slot < 0) return;

	CivUnit &u = _civ_units[slot];
	u.exists = true;
	u.type = CivUnitType::Scout;
	u.tile = found;
	u.movement_points = CivUnitMaxMP(u.type);
	u.selected = true;
	CivFogRevealAround(u.tile, CivUnitSightRadius(u.type));
	MarkTileDirtyByTile(u.tile);
	ScrollMainWindowToTile(u.tile);
}

void CivUnitSpawnBuilderNear(TileIndex near)
{
	if (!IsValidTile(near)) return;

	CivUnitID slot = CivUnitAllocSlot();
	if (slot < 0) return;

	TileIndex found = CivUnitFindWalkableNear(static_cast<int>(TileX(near)), static_cast<int>(TileY(near)));
	/* Prefer a neighbour of the city when possible; fall back to spiral result. */
	if (found == INVALID_TILE || found == near) {
		found = INVALID_TILE;
		for (int dy = -1; dy <= 1 && found == INVALID_TILE; dy++) {
			for (int dx = -1; dx <= 1 && found == INVALID_TILE; dx++) {
				if (dx == 0 && dy == 0) continue;
				const int x = static_cast<int>(TileX(near)) + dx;
				const int y = static_cast<int>(TileY(near)) + dy;
				if (x < 1 || y < 1 || x >= static_cast<int>(Map::MaxX()) || y >= static_cast<int>(Map::MaxY())) continue;
				TileIndex t = TileXY(x, y);
				if (CivIsWalkable(t) && !CivUnitIsUnitTile(t) && !CivCityIsCityTile(t)) found = t;
			}
		}
	}
	if (found == INVALID_TILE) return;

	CivUnit &u = _civ_units[slot];
	u.exists = true;
	u.type = CivUnitType::Builder;
	u.tile = found;
	u.movement_points = CivUnitMaxMP(u.type);
	u.selected = false;
	CivFogRevealAround(u.tile, CivUnitSightRadius(u.type));
	MarkTileDirtyByTile(u.tile);
}

void CivUnitRefillMovement()
{
	for (auto &u : _civ_units) {
		if (!u.exists) continue;
		u.movement_points = CivUnitMaxMP(u.type);
	}
	CivGuiInvalidateAll();
}

void CivUnitRevealAllSight()
{
	for (const auto &u : _civ_units) {
		if (!u.exists) continue;
		CivFogRevealAround(u.tile, CivUnitSightRadius(u.type));
	}
}

static bool CivUnitTryMoveTo(CivUnit &u, TileIndex dest)
{
	if (!u.exists || !u.selected) return false;
	if (!IsValidTile(dest) || !CivIsWalkable(dest)) return false;
	if (u.movement_points == 0) return false;
	/* Do not stack units on the same tile. */
	CivUnitID occupant = CivUnitGetAtTile(dest);
	if (occupant >= 0 && &_civ_units[occupant] != &u) return false;

	const uint dist = CivDistanceManhattanWrap(u.tile, dest);
	if (dist == 0) return true;
	/* Adjacent (including diagonal) only — one MP per Manhattan step; X wraps. */
	if (CivDistanceMaxWrap(u.tile, dest) != 1) return false;
	if (dist > u.movement_points) return false;

	MarkTileDirtyByTile(u.tile);
	u.tile = dest;
	u.movement_points -= dist;
	CivFogRevealAround(u.tile, CivUnitSightRadius(u.type));
	MarkTileDirtyByTile(u.tile);
	CivGuiInvalidateAll();
	return true;
}

bool CivUnitHandleTileClick(TileIndex tile)
{
	if (!IsValidTile(tile)) return false;

	CivUnitID on_tile = CivUnitGetAtTile(tile);
	if (on_tile >= 0) {
		CivUnitClearSelection();
		_civ_units[on_tile].selected = true;
		CivGuiInvalidateAll();
		return true;
	}

	CivUnit *sel = nullptr;
	for (auto &u : _civ_units) {
		if (u.exists && u.selected) {
			sel = &u;
			break;
		}
	}
	if (sel == nullptr) return false;

	/* Do not path onto a city tile via click-move; city open is handled above. */
	if (CivCityIsCityTile(tile)) return false;
	return CivUnitTryMoveTo(*sel, tile);
}

bool CivUnitTryMoveBy(int dx, int dy)
{
	CivUnit *sel = nullptr;
	for (auto &u : _civ_units) {
		if (u.exists && u.selected) {
			sel = &u;
			break;
		}
	}
	if (sel == nullptr) {
		/* Prefer scout, else first existing unit. */
		for (auto &u : _civ_units) {
			if (u.exists && u.type == CivUnitType::Scout) {
				sel = &u;
				break;
			}
		}
		if (sel == nullptr) {
			for (auto &u : _civ_units) {
				if (u.exists) {
					sel = &u;
					break;
				}
			}
		}
		if (sel == nullptr) return false;
		CivUnitClearSelection();
		sel->selected = true;
	}

	const int x = CivWrapX(static_cast<int>(TileX(sel->tile)) + dx);
	const int y = static_cast<int>(TileY(sel->tile)) + dy;
	if (y < 0 || y >= static_cast<int>(Map::SizeY())) return false;
	return CivUnitTryMoveTo(*sel, TileXY(x, y));
}

void CivUnitDrawTile(TileIndex tile, int x, int y, int z)
{
	CivUnitID id = CivUnitGetAtTile(tile);
	if (id < 0) return;
	const CivUnit &u = _civ_units[id];

	/* Statue / tool sprites sit near tile centre with a tall bounding box. */
	const int vx = x + 4;
	const int vy = y + 4;
	const SpriteBounds bounds{{0, 0, 0}, {8, 8, 32}, {}};
	AddSortableSpriteToDraw(CivUnitSprite(u.type), CivUnitPalette(u.type), vx, vy, z, bounds);

	if (u.selected) {
		DrawGroundSprite(SPR_FLAT_BARE_LAND, PALETTE_SEL_TILE_BLUE);
	}
}
