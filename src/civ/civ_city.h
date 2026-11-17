/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_city.h Abstract civ cities (Milestone B/C). */

#ifndef CIV_CITY_H
#define CIV_CITY_H

#include "../tile_type.h"
#include <string>

static constexpr uint CIV_MAX_CITIES = 32;
static constexpr uint CIV_CITY_MIN_SEPARATION = 5; ///< Chebyshev distance between city centres.
static constexpr uint CIV_CITY_FOOD_RADIUS = 2;
static constexpr uint CIV_CITY_FOOD_YIELD_CAP = 25;
static constexpr uint CIV_CITY_FOOD_PER_POP_TICK = 10;
static constexpr uint CIV_CITY_POP_PER_FOOD_TICK = 50;
static constexpr uint CIV_CITY_FOUNDING_POP = 100;
static constexpr uint CIV_CITY_SIGHT_RADIUS = 2;
static constexpr int32_t CIV_CITY_STARTING_GOLD = 100;
static constexpr int32_t CIV_CITY_GOLD_PER_TURN = 3;

/** Growth stage derived from abstract population. */
enum class CivCityStage : uint8_t {
	Settlement, ///< < 500
	Village, ///< < 5_000
	Town, ///< < 50_000
	City, ///< < 500_000
	Metropolis, ///< >= 500_000
};

struct CivCity {
	bool exists = false;
	TileIndex tile{};
	std::string name;
	uint32_t population = 0;
	CivCityStage stage = CivCityStage::Settlement;
	int32_t food_stock = 0;
	/* Milestone C economy stocks */
	int32_t gold = 0;
	int32_t production = 0;
	int32_t science = 0;
	int32_t defense = 0;
	int32_t iron = 0;
	int32_t equipment = 0;
};

using CivCityID = int;

void CivCityReset();
void CivCityOnEndTurn();

uint CivCityCount();
const CivCity *CivCityGet(CivCityID id);
CivCity *CivCityGetMutable(CivCityID id);
CivCityID CivCityGetAtTile(TileIndex tile);
bool CivCityIsCityTile(TileIndex tile);

/** True if scout may found a city on this land tile. */
bool CivCityCanFoundAt(TileIndex tile);

/**
 * Found a city at \a tile.
 * @return City id on success, or -1 on failure.
 */
CivCityID CivCityTryFoundAt(TileIndex tile);

/** Estimated food yield for a city this turn (land tiles only). */
uint CivCityEstimateFoodYield(CivCityID id);

/**
 * Per-tile food weight for civ yields: trees 2, normal land 1, desert/water 0.
 * Shared by city growth and tile-info UI.
 */
uint CivTileFoodYield(TileIndex tile);

/**
 * Civ-style yield line for hover / Land Info.
 * Unexplored → "Unexplored"; else "Food N · Iron · District · City…".
 */
std::string CivTileYieldLabel(TileIndex tile);

CivCityStage CivCityStageFromPopulation(uint32_t population);
const char *CivCityStageName(CivCityStage stage);

/** Open/focus city info for this tile if it is a city centre. Returns true if handled. */
bool CivCityHandleTileClick(TileIndex tile);

/** Currently focused city in the city info panel (-1 = none). */
CivCityID CivCityGetFocused();
void CivCitySetFocused(CivCityID id);

#endif /* CIV_CITY_H */
