/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_city.cpp Abstract civ cities. */

#include "../stdafx.h"
#include "civ_city.h"
#include "civ_fog.h"
#include "civ_gui.h"
#include "civ_district.h"
#include "civ_unit.h"
#include "civ_city_visual.h"
#include "civ_iron.h"
#include "civ_resource.h"
#include "civ_map.h"
#include "civ_mode.h"
#include "civ_tech.h"
#include "civ_gov.h"
#include "civ_disaster.h"
#include "../map_func.h"
#include "../water_map.h"
#include "../clear_map.h"
#include "../tree_map.h"
#include "../tile_map.h"
#include "../viewport_func.h"
#include "../window_func.h"
#include "../error_func.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

static CivCity _civ_cities[CIV_MAX_CITIES];
static CivCityID _civ_city_focused = -1;
static uint _civ_settlement_serial = 1;

CivCityStage CivCityStageFromPopulation(uint32_t population)
{
	if (population < 500) return CivCityStage::Settlement;
	if (population < 5000) return CivCityStage::Village;
	if (population < 50000) return CivCityStage::Town;
	if (population < 500000) return CivCityStage::City;
	return CivCityStage::Metropolis;
}

const char *CivCityStageName(CivCityStage stage)
{
	switch (stage) {
		case CivCityStage::Settlement: return "Settlement";
		case CivCityStage::Village: return "Village";
		case CivCityStage::Town: return "Town";
		case CivCityStage::City: return "City";
		case CivCityStage::Metropolis: return "Metropolis";
	}
	NOT_REACHED();
}

void CivCityReset()
{
	CivDistrictReset();
	CivCityVisualReset();
	CivTechReset();
	CivGovReset();
	CivDisasterReset();
	for (auto &c : _civ_cities) {
		if (c.exists) MarkTileDirtyByTile(c.tile);
		c = CivCity{};
	}
	_civ_city_focused = -1;
	_civ_settlement_serial = 1;
	HideCivCityPanel();
}

uint CivCityCount()
{
	uint n = 0;
	for (const auto &c : _civ_cities) {
		if (c.exists) n++;
	}
	return n;
}

const CivCity *CivCityGet(CivCityID id)
{
	if (id < 0 || id >= static_cast<CivCityID>(CIV_MAX_CITIES)) return nullptr;
	if (!_civ_cities[id].exists) return nullptr;
	return &_civ_cities[id];
}

CivCity *CivCityGetMutable(CivCityID id)
{
	if (id < 0 || id >= static_cast<CivCityID>(CIV_MAX_CITIES)) return nullptr;
	if (!_civ_cities[id].exists) return nullptr;
	return &_civ_cities[id];
}

CivCityID CivCityGetAtTile(TileIndex tile)
{
	if (!IsValidTile(tile)) return -1;
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		if (_civ_cities[i].exists && _civ_cities[i].tile == tile) return i;
	}
	return -1;
}

bool CivCityIsCityTile(TileIndex tile)
{
	return CivCityGetAtTile(tile) >= 0;
}

CivCityID CivCityGetFocused()
{
	return _civ_city_focused;
}

void CivCitySetFocused(CivCityID id)
{
	_civ_city_focused = id;
	if (id >= 0) ShowCivCityPanel(id);
}

static bool CivCityIsLandTile(TileIndex tile)
{
	if (!IsValidTile(tile)) return false;
	if (IsWaterTile(tile) && !IsCoastTile(tile)) return false;
	return true;
}

uint CivTileFoodYield(TileIndex tile)
{
	if (!IsValidTile(tile)) return 0;
	if (IsWaterTile(tile) && !IsCoastTile(tile)) return 0;
	if (IsTileType(tile, TileType::Trees)) return 2;
	if (IsTileType(tile, TileType::Clear)) {
		if (IsClearGround(tile, ClearGround::Desert)) return 0;
		/* Builder-planted farms are richer than wild grassland. */
		if (IsClearGround(tile, ClearGround::Fields)) return 3;
	}
	if (GetTropicZone(tile) == TropicZone::Desert) return 0;
	if (!CivCityIsLandTile(tile)) return 0;
	return 1;
}

/** Nearest city whose food radius covers \a tile, or -1. */
static CivCityID CivTileOwningCity(TileIndex tile)
{
	if (!IsValidTile(tile)) return -1;
	CivCityID best = -1;
	uint best_dist = UINT_MAX;
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		const CivCity *c = CivCityGet(i);
		if (c == nullptr) continue;
		const uint dist = CivDistanceMaxWrap(c->tile, tile);
		if (dist <= CIV_CITY_FOOD_RADIUS && dist < best_dist) {
			best_dist = dist;
			best = i;
		}
	}
	return best;
}

std::string CivTileYieldLabel(TileIndex tile)
{
	if (!IsValidTile(tile)) return "Unexplored";
	if (IsCivGameplayActive() && CivFogGet(tile) == CivFogState::Unexplored) {
		return "Unexplored";
	}

	std::string line = fmt::format("Food {}", CivTileFoodYield(tile));
	if (IsTileType(tile, TileType::Clear) && IsClearGround(tile, ClearGround::Fields)) {
		line += " · Farm";
	}
	CivResourceType res = CivResourceGet(tile);
	if (res != CivResourceType::None) {
		line += fmt::format(" · {}", CivResourceTypeName(res));
	}

	CivDistrictID did = CivDistrictGetAtTile(tile);
	if (did >= 0) {
		const CivDistrict *d = CivDistrictGet(did);
		if (d != nullptr) line += fmt::format(" · {}", CivDistrictTypeName(d->type));
	}

	CivCityID owner = CivTileOwningCity(tile);
	if (owner >= 0) {
		const CivCity *c = CivCityGet(owner);
		if (c != nullptr) line += fmt::format(" · {}", c->name);
	}
	return line;
}

static uint CivCityCountFoodTiles(TileIndex centre)
{
	if (!IsValidTile(centre)) return 0;
	const int cx = static_cast<int>(TileX(centre));
	const int cy = static_cast<int>(TileY(centre));
	const int r = static_cast<int>(CIV_CITY_FOOD_RADIUS);
	uint count = 0;

	for (int dy = -r; dy <= r; dy++) {
		for (int dx = -r; dx <= r; dx++) {
			if (std::max(std::abs(dx), std::abs(dy)) > r) continue;
			TileIndex t = CivTileXY(cx + dx, cy + dy);
			if (t == INVALID_TILE) continue;
			count += CivTileFoodYield(t);
		}
	}
	return std::min(count, CIV_CITY_FOOD_YIELD_CAP);
}

bool CivCityCanFoundAt(TileIndex tile)
{
	if (!CivCityIsLandTile(tile)) return false;
	if (CivCityCount() >= CIV_MAX_CITIES) return false;
	if (CivCityIsCityTile(tile)) return false;

	for (const auto &c : _civ_cities) {
		if (!c.exists) continue;
		if (CivDistanceMaxWrap(c.tile, tile) < CIV_CITY_MIN_SEPARATION) return false;
	}
	return true;
}

CivCityID CivCityTryFoundAt(TileIndex tile)
{
	if (!CivCityCanFoundAt(tile)) return -1;

	CivCityID slot = -1;
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		if (!_civ_cities[i].exists) {
			slot = i;
			break;
		}
	}
	if (slot < 0) return -1;

	CivCity &city = _civ_cities[slot];
	const bool is_first_city = (CivCityCount() == 0);
	city.exists = true;
	city.tile = tile;
	city.population = CIV_CITY_FOUNDING_POP;
	city.food_stock = 0;
	city.gold = CIV_CITY_STARTING_GOLD;
	city.production = 0;
	city.science = 0;
	city.defense = 0;
	city.iron = 0;
	city.equipment = 0;
	city.stage = CivCityStageFromPopulation(city.population);
	city.name = is_first_city ? "Capital" : fmt::format("Settlement {}", _civ_settlement_serial++);

	CivFogRevealAround(tile, CIV_CITY_SIGHT_RADIUS);
	MarkTileDirtyByTile(tile);
	CivCityVisualRebuild(slot);
	/* Prototype: one Builder appears beside the Capital when first founded. */
	if (is_first_city) CivUnitSpawnBuilderNear(tile);
	CivCitySetFocused(slot);
	CivGuiInvalidateAll();
	InvalidateWindowData(WindowClass::CivCityPanel, 0);
	return slot;
}

uint CivCityEstimateFoodYield(CivCityID id)
{
	const CivCity *c = CivCityGet(id);
	if (c == nullptr) return 0;
	return CivCityCountFoodTiles(c->tile);
}

void CivCityOnEndTurn()
{
	/* 1) Base land food + gold (gov / tech modifiers). */
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		CivCity &c = _civ_cities[i];
		if (!c.exists) continue;
		c.food_stock += static_cast<int32_t>(CivCityCountFoodTiles(c.tile));
		c.food_stock += CivTechFoodBonusPerCity();

		int32_t gold = CIV_CITY_GOLD_PER_TURN + CivTechGoldBonusPerCity();
		gold = (gold * CivGovGoldMultPercent()) / 100;
		c.gold += gold;
		c.production += CivTechProductionBonusPerCity();
	}

	/* 2) District yields (Residential food helps same-turn pop conversion). */
	CivDistrictOnEndTurn();

	/* 3) Empire research from science generation. */
	CivTechOnEndTurn();

	/* 4) Convert food stock to population. */
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		CivCity &c = _civ_cities[i];
		if (!c.exists) continue;

		while (c.food_stock >= static_cast<int32_t>(CIV_CITY_FOOD_PER_POP_TICK)) {
			c.food_stock -= static_cast<int32_t>(CIV_CITY_FOOD_PER_POP_TICK);
			c.population += CIV_CITY_POP_PER_FOOD_TICK;
		}
		c.stage = CivCityStageFromPopulation(c.population);
		MarkTileDirtyByTile(c.tile);
		/* Rebuild overlays from existing pop/stage (no new growth logic). */
		CivCityVisualRebuild(i);
	}

	/* 5) Famine / disease / collapse after growth. */
	CivDisasterOnEndTurn();

	CivGuiInvalidateAll();
}

bool CivCityHandleTileClick(TileIndex tile)
{
	CivCityID id = CivCityGetAtTile(tile);
	if (id < 0) return false;
	CivCitySetFocused(id);
	ScrollMainWindowToTile(tile);
	CivGuiInvalidateAll();
	return true;
}
