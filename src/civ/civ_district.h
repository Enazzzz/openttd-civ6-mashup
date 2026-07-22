/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_district.h Multi-tile districts + placement (Milestone C). */

#ifndef CIV_DISTRICT_H
#define CIV_DISTRICT_H

#include "civ_city.h"
#include "../tile_type.h"
#include "../table/sprites.h"

static constexpr uint CIV_MAX_DISTRICTS = 128;
static constexpr uint CIV_DISTRICT_SIZE = 2; ///< 2x2 footprint
static constexpr uint CIV_DISTRICT_MAX_CITY_DIST = 3; ///< Chebyshev from city centre to any footprint tile
static constexpr int32_t CIV_DISTRICT_GOLD_COST = 50;

enum class CivDistrictType : uint8_t {
	Residential,
	Industrial,
	University,
	Military,
};

struct CivDistrict {
	bool exists = false;
	CivCityID city = -1;
	CivDistrictType type = CivDistrictType::Residential;
	TileIndex origin{}; ///< NW corner of 2x2
};

using CivDistrictID = int;

void CivDistrictReset();
void CivDistrictOnEndTurn();

uint CivDistrictCountForCity(CivCityID city);
bool CivDistrictCityHasType(CivCityID city, CivDistrictType type);
const CivDistrict *CivDistrictGet(CivDistrictID id);

/** Returns district covering this tile, or -1. */
CivDistrictID CivDistrictGetAtTile(TileIndex tile);
bool CivDistrictIsDistrictTile(TileIndex tile);

const char *CivDistrictTypeName(CivDistrictType type);
PaletteID CivDistrictTypePalette(CivDistrictType type);

bool CivDistrictCanPlace(CivCityID city, CivDistrictType type, TileIndex origin);
CivDistrictID CivDistrictTryPlace(CivCityID city, CivDistrictType type, TileIndex origin);

/** Place-mode: player picked a type in the city panel. */
void CivDistrictBeginPlace(CivCityID city, CivDistrictType type);
void CivDistrictCancelPlace();
bool CivDistrictIsPlacing();
CivCityID CivDistrictPlaceCity();
CivDistrictType CivDistrictPlaceType();

/** Handle map click while placing; returns true if consumed. */
bool CivDistrictHandlePlaceClick(TileIndex tile);

#endif /* CIV_DISTRICT_H */
