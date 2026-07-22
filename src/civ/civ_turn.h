/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_turn.h Turn-based calendar for civ sim. */

#ifndef CIV_TURN_H
#define CIV_TURN_H

#include <string>

/** Reset to turn 0 / ancient start year. */
void CivTurnReset();

/** Advance one turn (calendar + fog refresh + scout MP). */
void CivEndTurn();

uint32_t CivGetTurnNumber();
int32_t CivGetYear(); /**< Display year (negative = BC). */

/** Human-readable status line, e.g. "Turn 12 — 3760 BC". */
std::string CivGetCalendarLabel();

/** Years advanced per End Turn in the early game (Milestone A). */
static constexpr int CIV_EARLY_YEARS_PER_TURN = 40;
static constexpr int32_t CIV_START_YEAR = -4000;

#endif /* CIV_TURN_H */
