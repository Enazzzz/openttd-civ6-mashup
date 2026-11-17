/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_tech.cpp Continuous tech ladder. */

#include "../stdafx.h"
#include "civ_tech.h"
#include "civ_city.h"
#include "civ_district.h"
#include "civ_gov.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

/** Research cost to unlock the tech after \a from (None → Agriculture, …). */
static constexpr int CIV_TECH_COST[] = {
	20,  ///< → Agriculture
	35,  ///< → Writing
	50,  ///< → Mathematics
	70,  ///< → Engineering
	90,  ///< → Chemistry
	110, ///< → Electricity
	140, ///< → Computing
	180, ///< → ArtificialIntelligence
};

static CivTech _civ_tech_highest = CivTech::None;
static int32_t _civ_research = 0;

void CivTechReset()
{
	_civ_tech_highest = CivTech::None;
	_civ_research = 0;
}

CivTech CivTechGetHighest()
{
	return _civ_tech_highest;
}

bool CivTechHas(CivTech tech)
{
	if (tech == CivTech::None) return true;
	return static_cast<uint8_t>(_civ_tech_highest) >= static_cast<uint8_t>(tech);
}

const char *CivTechName(CivTech tech)
{
	switch (tech) {
		case CivTech::None: return "None";
		case CivTech::Agriculture: return "Agriculture";
		case CivTech::Writing: return "Writing";
		case CivTech::Mathematics: return "Mathematics";
		case CivTech::Engineering: return "Engineering";
		case CivTech::Chemistry: return "Chemistry";
		case CivTech::Electricity: return "Electricity";
		case CivTech::Computing: return "Computing";
		case CivTech::ArtificialIntelligence: return "Artificial Intelligence";
	}
	NOT_REACHED();
}

/** Next tech being researched, or ArtificialIntelligence if complete. */
static CivTech CivTechNextTarget()
{
	const uint8_t h = static_cast<uint8_t>(_civ_tech_highest);
	if (h >= static_cast<uint8_t>(CivTech::ArtificialIntelligence)) {
		return CivTech::ArtificialIntelligence;
	}
	return static_cast<CivTech>(h + 1);
}

static int CivTechCostForNext()
{
	const uint8_t h = static_cast<uint8_t>(_civ_tech_highest);
	if (h >= static_cast<uint8_t>(CivTech::ArtificialIntelligence)) return 0;
	return CIV_TECH_COST[h];
}

int CivTechFoodBonusPerCity()
{
	return CivTechHas(CivTech::Agriculture) ? 2 : 0;
}

int CivTechGoldBonusPerCity()
{
	int g = 0;
	if (CivTechHas(CivTech::Mathematics)) g += 2;
	if (CivTechHas(CivTech::Electricity)) g += 3;
	return g;
}

int CivTechProductionBonusPerCity()
{
	return CivTechHas(CivTech::Engineering) ? 3 : 0;
}

int CivTechIronBonusOnIron()
{
	return CivTechHas(CivTech::Chemistry) ? 1 : 0;
}

int CivTechFlatResearchBonus()
{
	int b = 0;
	if (CivTechHas(CivTech::Writing)) b += 2;
	if (CivTechHas(CivTech::Computing)) b += 4;
	if (CivTechHas(CivTech::ArtificialIntelligence)) b += 8;
	return b;
}

void CivTechOnEndTurn()
{
	/* Base: 1 science per city + University district yields (already mirrored in city.science). */
	int income = 0;
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		if (CivCityGet(i) != nullptr) income += 1;
	}
	for (CivDistrictID i = 0; i < static_cast<CivDistrictID>(CIV_MAX_DISTRICTS); i++) {
		const CivDistrict *d = CivDistrictGet(i);
		if (d != nullptr && d->type == CivDistrictType::University) income += 6;
	}
	income += CivTechFlatResearchBonus();

	/* Government science multiplier. */
	income = (income * CivGovScienceMultPercent()) / 100;
	if (income < 0) income = 0;

	if (CivTechCostForNext() == 0) {
		/* Ladder complete — still accumulate for UI progress display. */
		_civ_research += income;
		return;
	}

	_civ_research += income;
	while (CivTechCostForNext() > 0 && _civ_research >= CivTechCostForNext()) {
		_civ_research -= CivTechCostForNext();
		_civ_tech_highest = CivTechNextTarget();
	}
}

std::string CivTechGetStatusLabel()
{
	if (CivTechHas(CivTech::ArtificialIntelligence) &&
			static_cast<uint8_t>(_civ_tech_highest) >= static_cast<uint8_t>(CivTech::ArtificialIntelligence)) {
		return fmt::format("Tech: AI complete (+{} rp)", _civ_research);
	}
	const CivTech next = CivTechNextTarget();
	const int cost = CivTechCostForNext();
	const char *have = (_civ_tech_highest == CivTech::None) ? "—" : CivTechName(_civ_tech_highest);
	return fmt::format("Tech: {} → {} ({}/{})", have, CivTechName(next), _civ_research, cost);
}
