/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_city_visual.h Procedural small building overlays for cities (growth-ready). */

#ifndef CIV_CITY_VISUAL_H
#define CIV_CITY_VISUAL_H

#include "civ_city.h"
#include "../tile_type.h"

static constexpr uint CIV_CITY_VISUAL_MAX_BUILDINGS = 9;

/** Clear all overlay placements (on city reset / new game). */
void CivCityVisualReset();

/**
 * Rebuild building list for \a city from existing population/stage only.
 * Count = min(1 + stage_index, 9); no new growth simulation.
 */
void CivCityVisualRebuild(CivCityID city);

/** Rebuild overlays for every existing city. */
void CivCityVisualRebuildAll();

/**
 * Draw any city-building overlay on \a tile during viewport paint.
 * Uses temperate town-house parent sprites — does not MakeHouse / change tile type.
 */
void CivCityVisualDrawTile(TileIndex tile, int x, int y, int z);

#endif /* CIV_CITY_VISUAL_H */
