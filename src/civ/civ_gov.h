/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_gov.h Civilization government modifiers (Milestone G). */

#ifndef CIV_GOV_H
#define CIV_GOV_H

#include <string>

/** Government forms — modifiers only, not a political sim. */
enum class CivGov : uint8_t {
	Chiefdom, ///< Starting form: balanced.
	Democracy, ///< Innovation; slightly weaker gold.
	Monarchy, ///< Stability / gold; slower tech.
};

void CivGovReset();

CivGov CivGovGet();

/** Cycle Chiefdom → Democracy → Monarchy → Chiefdom. */
void CivGovCycleNext();

const char *CivGovName(CivGov gov);

/** Science income multiplier (×100 for integer math). */
int CivGovScienceMultPercent();

/** Gold income multiplier (×100). */
int CivGovGoldMultPercent();

/**
 * Subtracted from disaster chance rolls (percentage points).
 * Monarchy is most stable; Democracy least.
 */
int CivGovDisasterResistPercent();

std::string CivGovGetStatusLabel();

#endif /* CIV_GOV_H */
