/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_fog.h Per-tile Civ VI-style fog of war. */

#ifndef CIV_FOG_H
#define CIV_FOG_H

#include "../tile_type.h"

/** Exploration state for a single tile (Civ VI model). */
enum class CivFogState : uint8_t {
	Unexplored = 0, ///< Never seen — shroud.
	Explored = 1, ///< Seen before, not currently visible — fog.
	Visible = 2, ///< In sight of a friendly unit this turn.
};

/** Allocate / resize fog side-table to match Map::Size(). */
void CivFogAllocate();

/** Reset all tiles to Unexplored. */
void CivFogReset();

/** Free fog storage. */
void CivFogFree();

CivFogState CivFogGet(TileIndex tile);
void CivFogSet(TileIndex tile, CivFogState state);

/** Drop Visible → Explored, then re-apply sight from units. */
void CivFogRefreshVisibility();

/** Reveal tiles within Chebyshev radius of \a centre. */
void CivFogRevealAround(TileIndex centre, uint radius);

/** True if smallmap / UI should hide this tile's details. */
bool CivFogIsShrouded(TileIndex tile);

#endif /* CIV_FOG_H */
