/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_district.cpp Multi-tile districts. */

#include "../stdafx.h"
#include "civ_district.h"
#include "civ_iron.h"
#include "civ_resource.h"
#include "civ_map.h"
#include "civ_fog.h"
#include "civ_tech.h"
#include "civ_gui.h"
#include "../map_func.h"
#include "../water_map.h"
#include "../viewport_func.h"
#include "../window_func.h"
#include "../error_func.h"
#include "../sound_func.h"
#include "../safeguards.h"

static CivDistrict _civ_districts[CIV_MAX_DISTRICTS];
static bool _civ_placing = false;
static CivCityID _civ_place_city = -1;
static CivDistrictType _civ_place_type = CivDistrictType::Residential;

const char *CivDistrictTypeName(CivDistrictType type)
{
	switch (type) {
		case CivDistrictType::Residential: return "Residential";
		case CivDistrictType::Industrial: return "Industrial";
		case CivDistrictType::University: return "University";
		case CivDistrictType::Military: return "Military";
	}
	NOT_REACHED();
}

PaletteID CivDistrictTypePalette(CivDistrictType type)
{
	switch (type) {
		case CivDistrictType::Residential: return PALETTE_TO_GREEN;
		case CivDistrictType::Industrial: return PALETTE_TO_ORANGE;
		case CivDistrictType::University: return PALETTE_TO_LIGHT_BLUE;
		case CivDistrictType::Military: return PALETTE_TO_RED;
	}
	NOT_REACHED();
}

void CivDistrictReset()
{
	for (auto &d : _civ_districts) {
		if (d.exists) {
			const int ox = static_cast<int>(TileX(d.origin));
			const int oy = static_cast<int>(TileY(d.origin));
			for (int dy = 0; dy < static_cast<int>(CIV_DISTRICT_SIZE); dy++) {
				for (int dx = 0; dx < static_cast<int>(CIV_DISTRICT_SIZE); dx++) {
					TileIndex t = TileXY(ox + dx, oy + dy);
					if (IsValidTile(t)) MarkTileDirtyByTile(t);
				}
			}
		}
		d = CivDistrict{};
	}
	CivDistrictCancelPlace();
}

uint CivDistrictCountForCity(CivCityID city)
{
	uint n = 0;
	for (const auto &d : _civ_districts) {
		if (d.exists && d.city == city) n++;
	}
	return n;
}

bool CivDistrictCityHasType(CivCityID city, CivDistrictType type)
{
	for (const auto &d : _civ_districts) {
		if (d.exists && d.city == city && d.type == type) return true;
	}
	return false;
}

const CivDistrict *CivDistrictGet(CivDistrictID id)
{
	if (id < 0 || id >= static_cast<CivDistrictID>(CIV_MAX_DISTRICTS)) return nullptr;
	if (!_civ_districts[id].exists) return nullptr;
	return &_civ_districts[id];
}

static bool CivDistrictIsLandTile(TileIndex tile)
{
	if (!IsValidTile(tile)) return false;
	if (IsWaterTile(tile) && !IsCoastTile(tile)) return false;
	return true;
}

CivDistrictID CivDistrictGetAtTile(TileIndex tile)
{
	if (!IsValidTile(tile)) return -1;
	const int tx = static_cast<int>(TileX(tile));
	const int ty = static_cast<int>(TileY(tile));
	for (CivDistrictID i = 0; i < static_cast<CivDistrictID>(CIV_MAX_DISTRICTS); i++) {
		const CivDistrict &d = _civ_districts[i];
		if (!d.exists) continue;
		const int ox = static_cast<int>(TileX(d.origin));
		const int oy = static_cast<int>(TileY(d.origin));
		if (tx >= ox && tx < ox + static_cast<int>(CIV_DISTRICT_SIZE) &&
				ty >= oy && ty < oy + static_cast<int>(CIV_DISTRICT_SIZE)) {
			return i;
		}
	}
	return -1;
}

bool CivDistrictIsDistrictTile(TileIndex tile)
{
	return CivDistrictGetAtTile(tile) >= 0;
}

bool CivDistrictCanPlace(CivCityID city, CivDistrictType type, TileIndex origin)
{
	const CivCity *c = CivCityGet(city);
	if (c == nullptr) return false;
	if (CivDistrictCityHasType(city, type)) return false;
	if (c->gold < CIV_DISTRICT_GOLD_COST) return false;

	const int ox = static_cast<int>(TileX(origin));
	const int oy = static_cast<int>(TileY(origin));
	if (ox + static_cast<int>(CIV_DISTRICT_SIZE) > static_cast<int>(Map::SizeX())) return false;
	if (oy + static_cast<int>(CIV_DISTRICT_SIZE) > static_cast<int>(Map::SizeY())) return false;

	for (int dy = 0; dy < static_cast<int>(CIV_DISTRICT_SIZE); dy++) {
		for (int dx = 0; dx < static_cast<int>(CIV_DISTRICT_SIZE); dx++) {
			TileIndex t = TileXY(ox + dx, oy + dy);
			if (!CivDistrictIsLandTile(t)) return false;
			if (CivCityIsCityTile(t)) return false;
			if (CivDistrictIsDistrictTile(t)) return false;
			if (CivDistanceMaxWrap(c->tile, t) > CIV_DISTRICT_MAX_CITY_DIST) return false;
		}
	}
	return true;
}

CivDistrictID CivDistrictTryPlace(CivCityID city, CivDistrictType type, TileIndex origin)
{
	if (!CivDistrictCanPlace(city, type, origin)) return -1;

	CivCity *c = CivCityGetMutable(city);
	if (c == nullptr) return -1;

	CivDistrictID slot = -1;
	for (CivDistrictID i = 0; i < static_cast<CivDistrictID>(CIV_MAX_DISTRICTS); i++) {
		if (!_civ_districts[i].exists) {
			slot = i;
			break;
		}
	}
	if (slot < 0) return -1;

	c->gold -= CIV_DISTRICT_GOLD_COST;

	CivDistrict &d = _civ_districts[slot];
	d.exists = true;
	d.city = city;
	d.type = type;
	d.origin = origin;

	const int ox = static_cast<int>(TileX(origin));
	const int oy = static_cast<int>(TileY(origin));
	for (int dy = 0; dy < static_cast<int>(CIV_DISTRICT_SIZE); dy++) {
		for (int dx = 0; dx < static_cast<int>(CIV_DISTRICT_SIZE); dx++) {
			TileIndex t = TileXY(ox + dx, oy + dy);
			CivFogRevealAround(t, 1);
			MarkTileDirtyByTile(t);
		}
	}

	CivDistrictCancelPlace();
	InvalidateWindowData(WindowClass::CivCityPanel, 0);
	CivGuiInvalidateAll();
	return slot;
}

void CivDistrictBeginPlace(CivCityID city, CivDistrictType type)
{
	if (CivCityGet(city) == nullptr) return;
	/* Toggle off if same type already placing. */
	if (_civ_placing && _civ_place_city == city && _civ_place_type == type) {
		CivDistrictCancelPlace();
		return;
	}
	_civ_placing = true;
	_civ_place_city = city;
	_civ_place_type = type;
	InvalidateWindowData(WindowClass::CivCityPanel, 0);
}

void CivDistrictCancelPlace()
{
	_civ_placing = false;
	_civ_place_city = -1;
	InvalidateWindowData(WindowClass::CivCityPanel, 0);
}

bool CivDistrictIsPlacing()
{
	return _civ_placing;
}

CivCityID CivDistrictPlaceCity()
{
	return _civ_place_city;
}

CivDistrictType CivDistrictPlaceType()
{
	return _civ_place_type;
}

bool CivDistrictHandlePlaceClick(TileIndex tile)
{
	if (!_civ_placing) return false;
	if (!IsValidTile(tile)) return true;

	if (CivDistrictTryPlace(_civ_place_city, _civ_place_type, tile) >= 0) {
		SndClickBeep();
		return true;
	}
	/* Invalid placement: consume click, keep place mode. */
	return true;
}

void CivDistrictOnEndTurn()
{
	for (auto &d : _civ_districts) {
		if (!d.exists) continue;
		CivCity *c = CivCityGetMutable(d.city);
		if (c == nullptr) continue;

		switch (d.type) {
			case CivDistrictType::Residential:
				c->food_stock += 5;
				break;
			case CivDistrictType::Industrial: {
				c->production += 8;
				const int ox = static_cast<int>(TileX(d.origin));
				const int oy = static_cast<int>(TileY(d.origin));
				bool on_iron = false;
				bool on_stone = false;
				for (int dy = 0; dy < static_cast<int>(CIV_DISTRICT_SIZE); dy++) {
					for (int dx = 0; dx < static_cast<int>(CIV_DISTRICT_SIZE); dx++) {
						TileIndex t = CivTileXY(ox + dx, oy + dy);
						if (t == INVALID_TILE) continue;
						if (CivResourceHas(t, CivResourceType::Iron)) on_iron = true;
						if (CivResourceHas(t, CivResourceType::Stone)) on_stone = true;
					}
				}
				if (on_iron) c->iron += 2 + CivTechIronBonusOnIron();
				if (on_stone) c->production += 3;
				break;
			}
			case CivDistrictType::University:
				c->science += 6;
				break;
			case CivDistrictType::Military: {
				c->defense += 4;
				/* Horses in/near footprint: cheaper iron→equipment (3 iron instead of 5). */
				bool near_horses = false;
				const int ox = static_cast<int>(TileX(d.origin));
				const int oy = static_cast<int>(TileY(d.origin));
				for (int dy = -1; dy <= static_cast<int>(CIV_DISTRICT_SIZE) && !near_horses; dy++) {
					for (int dx = -1; dx <= static_cast<int>(CIV_DISTRICT_SIZE); dx++) {
						TileIndex t = CivTileXY(ox + dx, oy + dy);
						if (t != INVALID_TILE && CivResourceHas(t, CivResourceType::Horses)) {
							near_horses = true;
							break;
						}
					}
				}
				const int32_t cost = near_horses ? 3 : 5;
				if (c->iron >= cost) {
					c->iron -= cost;
					c->equipment += 1;
				}
				break;
			}
		}
	}
}
