/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_mode.cpp Civ-sim mode gate. */

#include "../stdafx.h"
#include "civ_mode.h"
#include "civ_fog.h"
#include "civ_turn.h"
#include "civ_unit.h"
#include "civ_city.h"
#include "civ_iron.h"
#include "civ_resource.h"
#include "civ_gui.h"
#include "civ_world.h"
#include "../openttd.h"
#include "../settings_type.h"
#include "../window_func.h"
#include "../safeguards.h"

bool IsCivMode()
{
	/* This fork is always a civ mashup; keep the gate explicit for patches. */
	return true;
}

bool IsCivGameplayActive()
{
	return IsCivMode() && _game_mode == GameMode::Normal;
}

void CivOnNewGame()
{
	if (!IsCivMode()) return;
	CivFogReset();
	CivTurnReset();
	CivCityReset();
	CivResourceGenerate();
	CivUnitReset();
	CivUnitSpawnScoutNearMapCentre();
	CivFogRefreshVisibility();
	CivWorldSetSeed(_settings_game.game_creation.generation_seed);
	/* Ensure OpenTTD chrome stays gone if something re-showed vital windows. */
	HideVitalWindows();
	ShowCivTurnPanel();
}

void CivOnShutdownGame()
{
	CivCityReset();
	CivUnitReset();
	CivWorldReset();
	HideCivTurnPanel();
	HideCivCityPanel();
}
