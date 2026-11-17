/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_tech.h Continuous tech ladder (Milestone G). */

#ifndef CIV_TECH_H
#define CIV_TECH_H

#include <string>

/** Ordered ladder; research unlocks the next entry after None. */
enum class CivTech : uint8_t {
	None = 0, ///< No unlocks yet (researching Agriculture).
	Agriculture,
	Writing,
	Mathematics,
	Engineering,
	Chemistry,
	Electricity,
	Computing,
	ArtificialIntelligence,
};

void CivTechReset();

/** Harvest empire research after district science yields; may unlock techs. */
void CivTechOnEndTurn();

/** Highest tech unlocked (None if none yet). */
CivTech CivTechGetHighest();

bool CivTechHas(CivTech tech);

const char *CivTechName(CivTech tech);

/** Turn-panel line: current research target and progress. */
std::string CivTechGetStatusLabel();

/** Extra food_stock per city when Agriculture is unlocked. */
int CivTechFoodBonusPerCity();

/** Extra gold per city from Mathematics / Electricity. */
int CivTechGoldBonusPerCity();

/** Extra production per city from Engineering. */
int CivTechProductionBonusPerCity();

/** Extra iron when Industrial sits on iron (Chemistry). */
int CivTechIronBonusOnIron();

/** Flat empire research points added each turn from Writing / Computing / AI. */
int CivTechFlatResearchBonus();

#endif /* CIV_TECH_H */
