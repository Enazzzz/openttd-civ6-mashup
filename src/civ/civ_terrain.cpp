/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_terrain.cpp End Turn living terrain mutations. */

#include "../stdafx.h"
#include "civ_terrain.h"
#include "civ_city.h"
#include "civ_district.h"
#include "civ_iron.h"
#include "civ_resource.h"
#include "civ_map.h"
#include "civ_turn.h"
#include "civ_unit.h"
#include "../map_func.h"
#include "../tile_map.h"
#include "../clear_map.h"
#include "../water_map.h"
#include "../tree_map.h"
#include "../tree_cmd.h"
#include "../viewport_func.h"
#include "../bridge_map.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

#include <algorithm>
#include <limits>
#include <vector>

static CivTerrainTurnSummary _civ_terrain_last{};

void CivTerrainReset()
{
	_civ_terrain_last = CivTerrainTurnSummary{};
}

const CivTerrainTurnSummary &CivTerrainGetLastSummary()
{
	return _civ_terrain_last;
}

std::string CivTerrainGetLastSummaryLabel()
{
	const CivTerrainTurnSummary &s = _civ_terrain_last;
	if (s.forest == 0 && s.desert == 0 && s.flood == 0) {
		return "Terrain: (no change)";
	}
	return fmt::format("Terrain: +{} forest, +{} desert, +{} flood", s.forest, s.desert, s.flood);
}

/** Deterministic mix for candidate selection. */
static uint32_t CivTerrainHash(TileIndex tile, uint32_t turn, CivCityID city, uint salt)
{
	return (tile.base() * 2654435761u) ^ (turn * 0x9E3779B9u) ^ (static_cast<uint32_t>(city) * 0x85EBCA6Bu) ^ (salt * 0xC2B2AE35u);
}

/** True if tile must not be mutated (city / district / scout). */
static bool CivTerrainIsProtected(TileIndex tile)
{
	if (CivCityIsCityTile(tile)) return true;
	if (CivDistrictIsDistrictTile(tile)) return true;
	/* Protect any unit tile (Scout or Builder) from End Turn mutations. */
	if (CivUnitIsUnitTile(tile)) return true;
	return false;
}

/** Clear grass/rough suitable for planting (mirrors tree_cmd CanPlantTreesOnTile, desert disallowed). */
static bool CivTerrainCanPlantForest(TileIndex tile)
{
	if (!IsValidTile(tile) || IsBridgeAbove(tile)) return false;
	if (!IsTileType(tile, TileType::Clear)) return false;
	if (IsClearGround(tile, ClearGround::Fields) || IsClearGround(tile, ClearGround::Rocks)) return false;
	if (IsClearGround(tile, ClearGround::Desert)) return false;
	return true;
}

/** Clear non-desert grass/rough that can become desert. */
static bool CivTerrainCanBecomeDesert(TileIndex tile)
{
	if (!IsValidTile(tile) || IsBridgeAbove(tile)) return false;
	if (!IsTileType(tile, TileType::Clear)) return false;
	if (IsClearGround(tile, ClearGround::Desert)) return false;
	if (IsClearGround(tile, ClearGround::Fields) || IsClearGround(tile, ClearGround::Rocks)) return false;
	return true;
}

/** Flat clear land next to water/coast suitable for river flood. */
static bool CivTerrainCanFlood(TileIndex tile)
{
	if (!IsValidTile(tile) || IsBridgeAbove(tile)) return false;
	if (!IsTileType(tile, TileType::Clear)) return false;
	if (IsClearGround(tile, ClearGround::Rocks) || IsClearGround(tile, ClearGround::Fields)) return false;
	if (!IsTileFlat(tile)) return false;

	const int x = static_cast<int>(TileX(tile));
	const int y = static_cast<int>(TileY(tile));
	static const int dx[4] = { 1, -1, 0, 0 };
	static const int dy[4] = { 0, 0, 1, -1 };
	for (int i = 0; i < 4; i++) {
		TileIndex n = CivTileXY(x + dx[i], y + dy[i]);
		if (n != INVALID_TILE && (IsWaterTile(n) || IsCoastTile(n))) return true;
	}
	return false;
}

/** Prefer planting near this city's Residential origin; fall back to city centre. */
static TileIndex CivTerrainForestAnchor(CivCityID city, TileIndex city_tile)
{
	for (CivDistrictID i = 0; i < static_cast<CivDistrictID>(CIV_MAX_DISTRICTS); i++) {
		const CivDistrict *d = CivDistrictGet(i);
		if (d != nullptr && d->city == city && d->type == CivDistrictType::Residential) {
			return d->origin;
		}
	}
	return city_tile;
}

static void CivTerrainEraseTile(std::vector<TileIndex> &v, TileIndex pick)
{
	v.erase(std::remove(v.begin(), v.end(), pick), v.end());
}

/** Pick candidate maximizing score; ties broken by hash. */
static TileIndex CivTerrainPickClosest(const std::vector<TileIndex> &cands, TileIndex anchor, uint32_t turn, CivCityID city, uint salt)
{
	TileIndex best = INVALID_TILE;
	int best_dist = std::numeric_limits<int>::max();
	uint32_t best_h = 0;
	for (TileIndex t : cands) {
		const int dist = static_cast<int>(CivDistanceMaxWrap(anchor, t));
		const uint32_t h = CivTerrainHash(t, turn, city, salt);
		if (best == INVALID_TILE || dist < best_dist || (dist == best_dist && h > best_h)) {
			best = t;
			best_dist = dist;
			best_h = h;
		}
	}
	return best;
}

static TileIndex CivTerrainPickFarthest(const std::vector<TileIndex> &cands, TileIndex anchor, uint32_t turn, CivCityID city, uint salt)
{
	TileIndex best = INVALID_TILE;
	int best_dist = -1;
	uint32_t best_h = 0;
	for (TileIndex t : cands) {
		const int dist = static_cast<int>(CivDistanceMaxWrap(anchor, t));
		const uint32_t h = CivTerrainHash(t, turn, city, salt);
		if (best == INVALID_TILE || dist > best_dist || (dist == best_dist && h > best_h)) {
			best = t;
			best_dist = dist;
			best_h = h;
		}
	}
	return best;
}

static TileIndex CivTerrainPickByHash(const std::vector<TileIndex> &cands, uint32_t turn, CivCityID city, uint salt)
{
	TileIndex best = INVALID_TILE;
	uint32_t best_h = 0;
	for (TileIndex t : cands) {
		const uint32_t h = CivTerrainHash(t, turn, city, salt);
		if (best == INVALID_TILE || h > best_h) {
			best = t;
			best_h = h;
		}
	}
	return best;
}

void CivTerrainOnEndTurn()
{
	_civ_terrain_last = CivTerrainTurnSummary{};
	const uint32_t turn = CivGetTurnNumber();

	for (CivCityID city = 0; city < static_cast<CivCityID>(CIV_MAX_CITIES); city++) {
		const CivCity *c = CivCityGet(city);
		if (c == nullptr) continue;

		const int cx = static_cast<int>(TileX(c->tile));
		const int cy = static_cast<int>(TileY(c->tile));
		const int r = static_cast<int>(CIV_TERRAIN_RADIUS);
		const TileIndex forest_anchor = CivTerrainForestAnchor(city, c->tile);

		std::vector<TileIndex> forest_cands;
		std::vector<TileIndex> desert_cands;
		std::vector<TileIndex> flood_cands;
		forest_cands.reserve(64);
		desert_cands.reserve(64);
		flood_cands.reserve(64);

		for (int dy = -r; dy <= r; dy++) {
			for (int dx = -r; dx <= r; dx++) {
				if (std::max(std::abs(dx), std::abs(dy)) > r) continue;
				TileIndex t = CivTileXY(cx + dx, cy + dy);
				if (t == INVALID_TILE) continue;
				if (CivTerrainIsProtected(t)) continue;

				/* Sparse acceptance so maps change gradually. */
				const uint32_t h = CivTerrainHash(t, turn, city, 1);
				if ((h % 7) != 0) continue;

				if (CivTerrainCanPlantForest(t)) forest_cands.push_back(t);
				if (CivTerrainCanBecomeDesert(t)) desert_cands.push_back(t);
				if (CivTerrainCanFlood(t)) flood_cands.push_back(t);
			}
		}

		/* Forest: prefer closer to Residential / city. */
		for (uint n = 0; n < CIV_TERRAIN_MAX_FOREST_PER_CITY && !forest_cands.empty(); n++) {
			TileIndex pick = CivTerrainPickClosest(forest_cands, forest_anchor, turn, city, 10 + n);
			if (pick == INVALID_TILE) break;
			PlaceTree(pick, CivTerrainHash(pick, turn, city, 20 + n), true);
			if (!IsTileType(pick, TileType::Trees)) {
				CivTerrainEraseTile(forest_cands, pick);
				continue;
			}
			_civ_terrain_last.forest++;
			CivTerrainEraseTile(forest_cands, pick);
			CivTerrainEraseTile(desert_cands, pick);
			CivTerrainEraseTile(flood_cands, pick);
		}

		/* Desert: prefer farther from Residential / city. Max 1. */
		if (!desert_cands.empty()) {
			TileIndex pick = CivTerrainPickFarthest(desert_cands, forest_anchor, turn, city, 30);
			if (pick != INVALID_TILE) {
				SetTropicZone(pick, TropicZone::Desert);
				MakeClear(pick, ClearGround::Desert, 3);
				MarkTileDirtyByTile(pick);
				_civ_terrain_last.desert++;
				CivTerrainEraseTile(flood_cands, pick);
			}
		}

		/* Flood: flat neighbour of water. Max 1. */
		if (!flood_cands.empty()) {
			TileIndex pick = CivTerrainPickByHash(flood_cands, turn, city, 40);
			if (pick != INVALID_TILE) {
				MakeRiver(pick, static_cast<uint8_t>(CivTerrainHash(pick, turn, city, 42) & 0xFF));
				CivResourceClear(pick);
				MarkTileDirtyByTile(pick);
				_civ_terrain_last.flood++;
			}
		}
	}
}
