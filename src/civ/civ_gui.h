/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_gui.h Civ6-esque HUD + city panel. */

#ifndef CIV_GUI_H
#define CIV_GUI_H

#include "civ_city.h"

/** Show top bar + bottom bar + End Turn (Civ HUD). */
void ShowCivTurnPanel();
void HideCivTurnPanel();

/** Refresh all civ HUD windows after gameplay changes. */
void CivGuiInvalidateAll();

void ShowCivCityPanel(CivCityID id);
void HideCivCityPanel();

#endif /* CIV_GUI_H */
