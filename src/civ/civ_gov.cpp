/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_gov.cpp Government modifiers. */

#include "../stdafx.h"
#include "civ_gov.h"
#include "civ_gui.h"
#include "../window_func.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

static CivGov _civ_gov = CivGov::Chiefdom;

void CivGovReset()
{
	_civ_gov = CivGov::Chiefdom;
}

CivGov CivGovGet()
{
	return _civ_gov;
}

void CivGovCycleNext()
{
	switch (_civ_gov) {
		case CivGov::Chiefdom:
			_civ_gov = CivGov::Democracy;
			break;
		case CivGov::Democracy:
			_civ_gov = CivGov::Monarchy;
			break;
		case CivGov::Monarchy:
			_civ_gov = CivGov::Chiefdom;
			break;
	}
	CivGuiInvalidateAll();
}

const char *CivGovName(CivGov gov)
{
	switch (gov) {
		case CivGov::Chiefdom: return "Chiefdom";
		case CivGov::Democracy: return "Democracy";
		case CivGov::Monarchy: return "Monarchy";
	}
	NOT_REACHED();
}

int CivGovScienceMultPercent()
{
	switch (_civ_gov) {
		case CivGov::Chiefdom: return 100;
		case CivGov::Democracy: return 125; ///< Innovation
		case CivGov::Monarchy: return 75; ///< Slower tech adaptation
	}
	NOT_REACHED();
}

int CivGovGoldMultPercent()
{
	switch (_civ_gov) {
		case CivGov::Chiefdom: return 100;
		case CivGov::Democracy: return 90;
		case CivGov::Monarchy: return 125; ///< Central control
	}
	NOT_REACHED();
}

int CivGovDisasterResistPercent()
{
	switch (_civ_gov) {
		case CivGov::Chiefdom: return 5;
		case CivGov::Democracy: return 0;
		case CivGov::Monarchy: return 15; ///< Stability
	}
	NOT_REACHED();
}

std::string CivGovGetStatusLabel()
{
	return fmt::format("Gov: {} (click to change)", CivGovName(_civ_gov));
}
