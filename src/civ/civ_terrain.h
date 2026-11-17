/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_terrain.h End Turn living terrain (Milestone D). */

#ifndef CIV_TERRAIN_H
#define CIV_TERRAIN_H

#include <string>

static constexpr uint CIV_TERRAIN_RADIUS = 4; ///< Chebyshev radius around city centre
static constexpr uint CIV_TERRAIN_MAX_FOREST_PER_CITY = 2;
static constexpr uint CIV_TERRAIN_MAX_DESERT_PER_CITY = 1;
static constexpr uint CIV_TERRAIN_MAX_FLOOD_PER_CITY = 1;

/** Counts of mutations applied on the last End Turn. */
struct CivTerrainTurnSummary {
	int forest = 0;
	int desert = 0;
	int flood = 0;
};

void CivTerrainReset();
void CivTerrainOnEndTurn();

const CivTerrainTurnSummary &CivTerrainGetLastSummary();
std::string CivTerrainGetLastSummaryLabel();

#endif /* CIV_TERRAIN_H */
