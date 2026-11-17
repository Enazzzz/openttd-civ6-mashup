/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_turn.cpp Turn-based calendar. */

#include "../stdafx.h"
#include "civ_turn.h"
#include "civ_fog.h"
#include "civ_unit.h"
#include "civ_city.h"
#include "civ_terrain.h"
#include "civ_gui.h"
#include "../window_func.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

static uint32_t _civ_turn = 0;
static int32_t _civ_year = CIV_START_YEAR;

void CivTurnReset()
{
	_civ_turn = 0;
	_civ_year = CIV_START_YEAR;
	CivTerrainReset();
	CivGuiInvalidateAll();
}

void CivEndTurn()
{
	_civ_turn++;
	_civ_year += CIV_EARLY_YEARS_PER_TURN;
	CivUnitRefillMovement();
	/* Terrain first so food / districts see the same-turn landscape. */
	CivTerrainOnEndTurn();
	CivCityOnEndTurn();
	CivFogRefreshVisibility();
	CivGuiInvalidateAll();
	InvalidateWindowData(WindowClass::CivCityPanel, 0);
	InvalidateWindowData(WindowClass::Statusbar, 0);
}

uint32_t CivGetTurnNumber()
{
	return _civ_turn;
}

int32_t CivGetYear()
{
	return _civ_year;
}

std::string CivGetCalendarLabel()
{
	if (_civ_year < 0) {
		return fmt::format("Turn {} — {} BC", _civ_turn, -_civ_year);
	}
	if (_civ_year == 0) {
		return fmt::format("Turn {} — 1 BC/AD", _civ_turn);
	}
	return fmt::format("Turn {} — {} AD", _civ_turn, _civ_year);
}
