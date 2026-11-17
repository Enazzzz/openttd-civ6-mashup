/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_disaster.cpp Famine, disease, soft collapse. */

#include "../stdafx.h"
#include "civ_disaster.h"
#include "civ_city.h"
#include "civ_gov.h"
#include "civ_turn.h"
#include "civ_city_visual.h"
#include "../viewport_func.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

#include <algorithm>

static CivDisasterTurnSummary _civ_disaster_last{};
static bool _civ_collapsed = false;
static bool _civ_ever_had_pop = false;

void CivDisasterReset()
{
	_civ_disaster_last = CivDisasterTurnSummary{};
	_civ_collapsed = false;
	_civ_ever_had_pop = false;
}

const CivDisasterTurnSummary &CivDisasterGetLastSummary()
{
	return _civ_disaster_last;
}

bool CivDisasterIsCollapsed()
{
	return _civ_collapsed;
}

/** Deterministic mix for chance rolls. */
static uint32_t CivDisasterHash(uint32_t turn, CivCityID city, uint salt)
{
	return (turn * 0x9E3779B9u) ^ (static_cast<uint32_t>(city) * 0x85EBCA6Bu) ^ (salt * 0xC2B2AE35u);
}

static void CivDisasterApplyPopLoss(CivCity &c, CivCityID id, uint32_t lost)
{
	if (lost == 0) return;
	if (lost >= c.population) {
		c.population = 0;
	} else {
		c.population -= lost;
	}
	c.stage = CivCityStageFromPopulation(c.population);
	MarkTileDirtyByTile(c.tile);
	CivCityVisualRebuild(id);
}

void CivDisasterOnEndTurn()
{
	_civ_disaster_last = CivDisasterTurnSummary{};
	const uint32_t turn = CivGetTurnNumber();
	const int resist = CivGovDisasterResistPercent();

	uint64_t total_pop = 0;

	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		CivCity *c = CivCityGetMutable(i);
		if (c == nullptr) continue;

		if (c->population > 0) _civ_ever_had_pop = true;
		total_pop += c->population;

		/* Famine: starved leftover stock + weak land yield at size. */
		const uint food_yield = CivCityEstimateFoodYield(i);
		const bool hungry = c->food_stock < 5 && food_yield < 6 && c->population >= 300;
		if (hungry) {
			const uint32_t h = CivDisasterHash(turn, i, 1);
			int chance = 55 - resist;
			if (chance < 10) chance = 10;
			if ((h % 100u) < static_cast<uint32_t>(chance)) {
				const uint32_t lost = std::max<uint32_t>(50, c->population / 10);
				CivDisasterApplyPopLoss(*c, i, lost);
				_civ_disaster_last.famine++;
			}
		}

		/* Disease: larger settlements only. */
		if (c->population >= 5000) {
			const uint32_t h = CivDisasterHash(turn, i, 2);
			int chance = 18 - resist;
			if (chance < 3) chance = 3;
			if ((h % 100u) < static_cast<uint32_t>(chance)) {
				const uint32_t lost = std::max<uint32_t>(100, c->population / 8);
				CivDisasterApplyPopLoss(*c, i, lost);
				if (c->production > 0) c->production = std::max(0, c->production - 5);
				_civ_disaster_last.disease++;
			}
		}
	}

	/* Recompute total after losses. */
	total_pop = 0;
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		const CivCity *c = CivCityGet(i);
		if (c != nullptr) total_pop += c->population;
	}

	if (_civ_ever_had_pop && total_pop == 0) {
		_civ_collapsed = true;
		_civ_disaster_last.collapsed = true;
	}
}

std::string CivDisasterGetLastSummaryLabel()
{
	if (_civ_collapsed) {
		return "Peril: CIVILIZATION COLLAPSED";
	}
	const CivDisasterTurnSummary &s = _civ_disaster_last;
	if (s.famine == 0 && s.disease == 0) {
		return "Peril: (quiet)";
	}
	return fmt::format("Peril: {} famine, {} disease", s.famine, s.disease);
}
