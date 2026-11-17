/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_disaster.h Famine, disease, and soft collapse (Milestone G). */

#ifndef CIV_DISASTER_H
#define CIV_DISASTER_H

#include <string>

/** Counts of events applied on the last End Turn. */
struct CivDisasterTurnSummary {
	int famine = 0; ///< Cities that lost pop to famine.
	int disease = 0; ///< Cities that lost pop to disease.
	bool collapsed = false; ///< Empire has no remaining population.
};

void CivDisasterReset();

/** Run after city growth; may reduce population and set collapse. */
void CivDisasterOnEndTurn();

const CivDisasterTurnSummary &CivDisasterGetLastSummary();
std::string CivDisasterGetLastSummaryLabel();

bool CivDisasterIsCollapsed();

#endif /* CIV_DISASTER_H */
