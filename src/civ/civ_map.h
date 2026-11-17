/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_map.h East-west wrap helpers for civ gameplay (Milestone F). */

#ifndef CIV_MAP_H
#define CIV_MAP_H

#include "../tile_type.h"
#include "../map_func.h"
#include "../tile_map.h"

/** Wrap X into [0, Map::SizeX()). Y is not wrapped (cylindrical world). */
inline int CivWrapX(int x)
{
	const int sx = static_cast<int>(Map::SizeX());
	if (sx <= 0) return 0;
	x %= sx;
	if (x < 0) x += sx;
	return x;
}

/**
 * Tile at wrapped X / clamped Y.
 * @return INVALID_TILE if Y is off-map.
 */
inline TileIndex CivTileXY(int x, int y)
{
	if (y < 0 || y >= static_cast<int>(Map::SizeY())) return INVALID_TILE;
	return TileXY(CivWrapX(x), y);
}

/** Chebyshev distance with east-west wrap on X. */
inline uint CivDistanceMaxWrap(TileIndex a, TileIndex b)
{
	if (!IsValidTile(a) || !IsValidTile(b)) return UINT_MAX;
	const int sx = static_cast<int>(Map::SizeX());
	int dx = std::abs(static_cast<int>(TileX(a)) - static_cast<int>(TileX(b)));
	if (sx > 0) dx = std::min(dx, sx - dx);
	const int dy = std::abs(static_cast<int>(TileY(a)) - static_cast<int>(TileY(b)));
	return static_cast<uint>(std::max(dx, dy));
}

/** Manhattan distance with east-west wrap on X. */
inline uint CivDistanceManhattanWrap(TileIndex a, TileIndex b)
{
	if (!IsValidTile(a) || !IsValidTile(b)) return UINT_MAX;
	const int sx = static_cast<int>(Map::SizeX());
	int dx = std::abs(static_cast<int>(TileX(a)) - static_cast<int>(TileX(b)));
	if (sx > 0) dx = std::min(dx, sx - dx);
	const int dy = std::abs(static_cast<int>(TileY(a)) - static_cast<int>(TileY(b)));
	return static_cast<uint>(dx + dy);
}

#endif /* CIV_MAP_H */
