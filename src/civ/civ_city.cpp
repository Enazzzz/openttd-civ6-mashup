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
#include "../map_func.h"
#include "../water_map.h"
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
			const int x = cx + dx;
			const int y = cy + dy;
			if (x < 0 || y < 0 || x >= static_cast<int>(Map::SizeX()) || y >= static_cast<int>(Map::SizeY())) continue;
			TileIndex t = TileXY(x, y);
			if (CivCityIsLandTile(t)) count++;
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
		if (DistanceMax(c.tile, tile) < CIV_CITY_MIN_SEPARATION) return false;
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
	CivCitySetFocused(slot);
	InvalidateWindowData(WindowClass::CivTurnPanel, 0);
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
	/* 1) Base land food into stock. */
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		CivCity &c = _civ_cities[i];
		if (!c.exists) continue;
		c.food_stock += static_cast<int32_t>(CivCityCountFoodTiles(c.tile));
		c.gold += CIV_CITY_GOLD_PER_TURN;
	}

	/* 2) District yields (Residential food helps same-turn pop conversion). */
	CivDistrictOnEndTurn();

	/* 3) Convert food stock to population. */
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		CivCity &c = _civ_cities[i];
		if (!c.exists) continue;

		while (c.food_stock >= static_cast<int32_t>(CIV_CITY_FOOD_PER_POP_TICK)) {
			c.food_stock -= static_cast<int32_t>(CIV_CITY_FOOD_PER_POP_TICK);
			c.population += CIV_CITY_POP_PER_FOOD_TICK;
		}
		c.stage = CivCityStageFromPopulation(c.population);
		MarkTileDirtyByTile(c.tile);
	}

	InvalidateWindowData(WindowClass::CivTurnPanel, 0);
	InvalidateWindowData(WindowClass::CivCityPanel, 0);
}

bool CivCityHandleTileClick(TileIndex tile)
{
	CivCityID id = CivCityGetAtTile(tile);
	if (id < 0) return false;
	CivCitySetFocused(id);
	ScrollMainWindowToTile(tile);
	InvalidateWindowData(WindowClass::CivTurnPanel, 0);
	return true;
}
