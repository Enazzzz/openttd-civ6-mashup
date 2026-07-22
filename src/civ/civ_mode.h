/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_mode.h Civ-sim mode gate for this fork. */

#ifndef CIV_MODE_H
#define CIV_MODE_H

/**
 * Whether civilization simulation mode is active.
 * This mashup fork keeps civ mode on whenever a normal game is running.
 */
bool IsCivMode();

/**
 * True when civ mode should replace the stock transport game loop.
 * (Normal game, not editor/menu/bootstrap.)
 */
bool IsCivGameplayActive();

/** Initialise civ systems after a new map/game is ready. */
void CivOnNewGame();

/** Tear down / reset civ systems (e.g. leaving a game). */
void CivOnShutdownGame();

#endif /* CIV_MODE_H */
