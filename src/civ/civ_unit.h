/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_unit.h Turn-based civ units (Scout + Builder with improve actions). */

#ifndef CIV_UNIT_H
#define CIV_UNIT_H

#include "../tile_type.h"
#include "../table/sprites.h"

#include <string>

static constexpr uint CIV_MAX_UNITS = 16;

static constexpr uint CIV_SCOUT_SIGHT_RADIUS = 3;
static constexpr uint CIV_SCOUT_MAX_MP = 4;

static constexpr uint CIV_BUILDER_SIGHT_RADIUS = 2;
static constexpr uint CIV_BUILDER_MAX_MP = 3;
static constexpr uint CIV_BUILDER_WORK_MP_COST = 2; ///< Chop / farm costs this much MP.
static constexpr uint CIV_BUILDER_CHOP_PRODUCTION = 4; ///< Production granted to nearest city on chop.
static constexpr uint CIV_BUILDER_BONUS_CITY_DIST = 8; ///< Max Chebyshev wrap distance for chop bonus.

/** Unit kinds; Builder can chop forests and plant farms (Milestone H). */
enum class CivUnitType : uint8_t {
	Scout,
	Builder,
};

/** Context-sensitive Builder improve on its current tile. */
enum class CivBuilderWork : uint8_t {
	None,
	Chop, ///< Trees → clear grass; +production to nearby city.
	Farm, ///< Clear grass/rough → fields; higher food yield.
};

struct CivUnit {
	bool exists = false;
	CivUnitType type = CivUnitType::Scout;
	TileIndex tile{};
	uint movement_points = 0;
	bool selected = false;
};

using CivUnitID = int;

void CivUnitReset();
void CivUnitSpawnScoutNearMapCentre();
/** Spawn a Builder on a land tile next to \a near (first city). */
void CivUnitSpawnBuilderNear(TileIndex near);
void CivUnitRefillMovement();
void CivUnitRevealAllSight();

const CivUnit *CivUnitGet(CivUnitID id);
const CivUnit *CivUnitGetSelected();
CivUnitID CivUnitGetAtTile(TileIndex tile);

/** True if any unit occupies \a tile. */
bool CivUnitIsUnitTile(TileIndex tile);
/** True if a Scout occupies \a tile (terrain protection / found-city helpers). */
bool CivUnitIsScoutTile(TileIndex tile);

const char *CivUnitTypeName(CivUnitType type);
uint CivUnitMaxMP(CivUnitType type);
uint CivUnitSightRadius(CivUnitType type);
/** Figurative base sprite for viewport drawing (distinct per type). */
SpriteID CivUnitSprite(CivUnitType type);
PaletteID CivUnitPalette(CivUnitType type);

/** What improve action the selected Builder can perform on its tile, or None. */
CivBuilderWork CivUnitBuilderWorkAvailable();
const char *CivBuilderWorkName(CivBuilderWork work);
/** Short turn-panel label for the Improve button. */
std::string CivUnitBuilderWorkButtonLabel();
/** Perform chop/farm for the selected Builder. Returns true on success. */
bool CivUnitBuilderTryWork();

/** Select unit if click is on its tile; otherwise try to move selected unit. Returns true if handled. */
bool CivUnitHandleTileClick(TileIndex tile);

/** Keyboard nudge: dx/dy in tile steps for the selected unit. */
bool CivUnitTryMoveBy(int dx, int dy);

/** Draw unit overlay on \a tile during viewport paint (Visible fog only). */
void CivUnitDrawTile(TileIndex tile, int x, int y, int z);

#endif /* CIV_UNIT_H */
