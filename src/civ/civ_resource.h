/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_resource.h Map strategic resources (Milestone F). */

#ifndef CIV_RESOURCE_H
#define CIV_RESOURCE_H

#include "../tile_type.h"
#include "../table/sprites.h"

/** Strategic resources sprinkled on land (at most one per tile). */
enum class CivResourceType : uint8_t {
	None = 0,
	Iron,
	Stone,
	Horses,
};

/** Allocate resource side-table to Map::Size(). */
void CivResourceAllocate();

/** Clear and sprinkle iron / stone / horses on land (deterministic, exclusive). */
void CivResourceGenerate();

void CivResourceReset();
void CivResourceFree();

CivResourceType CivResourceGet(TileIndex tile);
bool CivResourceHas(TileIndex tile, CivResourceType type);
bool CivResourceHasAny(TileIndex tile);

/** Remove resource from a tile (e.g. after flood). */
void CivResourceClear(TileIndex tile);

const char *CivResourceTypeName(CivResourceType type);
SpriteID CivResourceSprite(CivResourceType type);

/* --- Back-compat aliases used by older Milestone C call sites --- */
inline void CivIronAllocate() { CivResourceAllocate(); }
inline void CivIronGenerate() { CivResourceGenerate(); }
inline void CivIronReset() { CivResourceReset(); }
inline void CivIronFree() { CivResourceFree(); }
inline bool CivIronHas(TileIndex tile) { return CivResourceHas(tile, CivResourceType::Iron); }
inline void CivIronClear(TileIndex tile) { CivResourceClear(tile); }

#endif /* CIV_RESOURCE_H */
