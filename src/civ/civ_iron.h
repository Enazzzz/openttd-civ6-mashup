/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_iron.h Map iron resource markers for Milestone C. */

#ifndef CIV_IRON_H
#define CIV_IRON_H

#include "../tile_type.h"

/** Allocate iron side-table to Map::Size(). */
void CivIronAllocate();

/** Clear and sprinkle ~2% of land tiles with iron (deterministic). */
void CivIronGenerate();

void CivIronReset();
void CivIronFree();

bool CivIronHas(TileIndex tile);

#endif /* CIV_IRON_H */
