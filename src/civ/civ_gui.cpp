/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_gui.cpp Civ6-esque HUD (top / bottom / end turn) + city panel. */

#include "../stdafx.h"
#include "civ_gui.h"
#include "civ_mode.h"
#include "civ_turn.h"
#include "civ_unit.h"
#include "civ_city.h"
#include "civ_district.h"
#include "civ_terrain.h"
#include "civ_tech.h"
#include "civ_gov.h"
#include "civ_disaster.h"
#include "civ_world.h"
#include "../window_gui.h"
#include "../window_func.h"
#include "../gfx_func.h"
#include "../gfx_type.h"
#include "../sound_func.h"
#include "../strings_func.h"
#include "../core/geometry_func.hpp"
#include "../openttd.h"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

/* —— Top bar —— */
enum CivTopWidgets : WidgetID {
	WID_CT_BAR,
};

/* —— Bottom bar —— */
enum CivBottomWidgets : WidgetID {
	WID_CB_UNIT,
	WID_CB_FOUND,
	WID_CB_IMPROVE,
	WID_CB_MENU,
};

/* —— End Turn —— */
enum CivEndTurnWidgets : WidgetID {
	WID_CE_BUTTON,
};

enum CivCityWidgets : WidgetID {
	WID_CC_CAPTION,
	WID_CC_NAME,
	WID_CC_STAGE,
	WID_CC_POP,
	WID_CC_FOOD,
	WID_CC_YIELD,
	WID_CC_GOLD,
	WID_CC_PROD,
	WID_CC_SCIENCE,
	WID_CC_DEFENSE,
	WID_CC_IRON,
	WID_CC_EQUIP,
	WID_CC_PLACE_HINT,
	WID_CC_RESIDENTIAL,
	WID_CC_INDUSTRIAL,
	WID_CC_UNIVERSITY,
	WID_CC_MILITARY,
};

/** Sum empire stocks for the top yield ribbon. */
static void CivEmpireTotals(int32_t &gold, int32_t &science, int32_t &production, uint32_t &population)
{
	gold = science = production = 0;
	population = 0;
	for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
		const CivCity *c = CivCityGet(i);
		if (c == nullptr) continue;
		gold += c->gold;
		science += c->science;
		production += c->production;
		population += c->population;
	}
}

static void CivInvalidateHud()
{
	InvalidateWindowData(WindowClass::CivTopBar, 0);
	InvalidateWindowData(WindowClass::CivBottomBar, 0);
	InvalidateWindowData(WindowClass::CivEndTurn, 0);
	InvalidateWindowData(WindowClass::CivCityPanel, 0);
}

void CivGuiInvalidateAll()
{
	CivInvalidateHud();
}

/* ========== Top bar ========== */

struct CivTopBarWindow : Window {
	CivTopBarWindow(WindowDesc &desc) : Window(desc)
	{
		this->InitNested();
		this->flags.Reset(WindowFlag::WhiteBorder);
	}

	Point OnInitialPosition([[maybe_unused]] int16_t sm_width, [[maybe_unused]] int16_t sm_height, [[maybe_unused]] int window_number) override
	{
		return { 0, 0 };
	}

	void UpdateWidgetSize(WidgetID widget, Dimension &size, [[maybe_unused]] const Dimension &padding, [[maybe_unused]] Dimension &fill, [[maybe_unused]] Dimension &resize) override
	{
		if (widget == WID_CT_BAR) {
			size.width = std::max<uint>(size.width, static_cast<uint>(_screen.width));
			size.height = std::max<uint>(size.height, 36u);
		}
	}

	void OnPaint() override
	{
		this->DrawWidgets();
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		if (widget != WID_CT_BAR) return;

		int32_t gold = 0, science = 0, production = 0;
		uint32_t population = 0;
		CivEmpireTotals(gold, science, production, population);

		const int line_h = GetCharacterHeight(FontSize::Normal);
		Rect row1 = r.Shrink(WidgetDimensions::scaled.framerect);
		row1.bottom = row1.top + line_h;
		Rect row2 = r.Shrink(WidgetDimensions::scaled.framerect);
		row2.top = row1.bottom + 2;

		DrawString(row1, fmt::format("{}   ·   Gold {}   Science {}   Prod {}   Pop {}",
				CivGetCalendarLabel(), gold, science, production, population),
				TextColour::White, AlignmentH::ForceLeft);

		DrawString(row2, fmt::format("{}   ·   {}   ·   {}   ·   {}",
				CivTechGetStatusLabel(),
				CivGovGetStatusLabel(),
				CivDisasterGetLastSummaryLabel(),
				CivWorldGetStatusLabel()),
				TextColour::Silver, AlignmentH::ForceLeft);
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		if (widget != WID_CT_BAR) return;
		/* Left third of bar cycles government (Civ6-style quick policy). */
		if (pt.x < this->width / 3) {
			SndClickBeep();
			CivGovCycleNext();
			CivInvalidateHud();
		}
	}

	void OnInvalidateData([[maybe_unused]] int data = 0, [[maybe_unused]] bool gui_scope = true) override
	{
		if (!gui_scope) return;
		this->SetDirty();
	}

	EventState OnKeyPress([[maybe_unused]] char32_t key, uint16_t keycode) override
	{
		switch (keycode) {
			case WKC_ESC:
				if (CivDistrictIsPlacing()) {
					CivDistrictCancelPlace();
					return EventState::Handled;
				}
				return EventState::NotHandled;
			case WKC_LEFT:
				return CivUnitTryMoveBy(-1, 0) ? EventState::Handled : EventState::NotHandled;
			case WKC_RIGHT:
				return CivUnitTryMoveBy(1, 0) ? EventState::Handled : EventState::NotHandled;
			case WKC_UP:
				return CivUnitTryMoveBy(0, -1) ? EventState::Handled : EventState::NotHandled;
			case WKC_DOWN:
				return CivUnitTryMoveBy(0, 1) ? EventState::Handled : EventState::NotHandled;
			case WKC_RETURN:
			case WKC_NUM_ENTER:
				CivEndTurn();
				CivInvalidateHud();
				return EventState::Handled;
			default:
				return EventState::NotHandled;
		}
	}
};

static constexpr NWidgetPart _nested_civ_top_widgets[] = {
	NWidget(WWT_PANEL, Colours::DarkBlue, WID_CT_BAR), SetMinimalSize(640, 36), SetFill(1, 0), SetResize(1, 0), EndContainer(),
};

static WindowDesc _civ_top_desc(
	WindowPosition::Manual, {}, 0, 0,
	WindowClass::CivTopBar, WindowClass::None,
	{},
	_nested_civ_top_widgets
);

/* ========== Bottom bar ========== */

struct CivBottomBarWindow : Window {
	CivBottomBarWindow(WindowDesc &desc) : Window(desc)
	{
		this->InitNested();
		this->flags.Reset(WindowFlag::WhiteBorder);
	}

	Point OnInitialPosition([[maybe_unused]] int16_t sm_width, [[maybe_unused]] int16_t sm_height, [[maybe_unused]] int window_number) override
	{
		return { 0, std::max(0, _screen.height - sm_height) };
	}

	void OnPaint() override
	{
		this->DrawWidgets();
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		Rect tr = r.Shrink(WidgetDimensions::scaled.framerect);
		tr.top = CentreBounds(r.top, r.bottom, GetCharacterHeight(FontSize::Normal));
		switch (widget) {
			case WID_CB_UNIT: {
				const CivUnit *u = CivUnitGetSelected();
				std::string line;
				if (u == nullptr) {
					line = "No unit selected — click a unit on the map";
				} else {
					line = fmt::format("{}  MP {}/{}", CivUnitTypeName(u->type), u->movement_points, CivUnitMaxMP(u->type));
				}
				DrawString(tr, line, TextColour::White, AlignmentH::ForceLeft);
				break;
			}
			case WID_CB_FOUND: {
				const CivUnit *u = CivUnitGetSelected();
				const bool can = u != nullptr && u->type == CivUnitType::Scout && u->selected && CivCityCanFoundAt(u->tile);
				DrawString(tr, can ? "Found City" : "Found City", can ? TextColour::White : TextColour::Silver, AlignmentH::Centre);
				break;
			}
			case WID_CB_IMPROVE: {
				const CivBuilderWork work = CivUnitBuilderWorkAvailable();
				DrawString(tr, CivUnitBuilderWorkButtonLabel(),
						work != CivBuilderWork::None ? TextColour::White : TextColour::Silver, AlignmentH::Centre);
				break;
			}
			case WID_CB_MENU:
				DrawString(tr, "Menu", TextColour::White, AlignmentH::Centre);
				break;
			default:
				break;
		}
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		switch (widget) {
			case WID_CB_FOUND: {
				const CivUnit *u = CivUnitGetSelected();
				if (u == nullptr || u->type != CivUnitType::Scout || !u->selected || !CivCityCanFoundAt(u->tile)) break;
				SndClickBeep();
				CivCityTryFoundAt(u->tile);
				CivInvalidateHud();
				break;
			}
			case WID_CB_IMPROVE:
				if (CivUnitBuilderWorkAvailable() == CivBuilderWork::None) break;
				SndClickBeep();
				CivUnitBuilderTryWork();
				CivInvalidateHud();
				break;
			case WID_CB_MENU:
				SndClickBeep();
				AskExitToGameMenu();
				break;
			default:
				break;
		}
	}

	void OnInvalidateData([[maybe_unused]] int data = 0, [[maybe_unused]] bool gui_scope = true) override
	{
		if (!gui_scope) return;
		this->SetDirty();
	}
};

static constexpr NWidgetPart _nested_civ_bottom_widgets[] = {
	NWidget(NWID_HORIZONTAL),
		NWidget(WWT_PANEL, Colours::DarkBlue, WID_CB_UNIT), SetMinimalSize(320, 28), SetFill(1, 0), SetResize(1, 0), EndContainer(),
		NWidget(WWT_PANEL, Colours::DarkGreen, WID_CB_FOUND), SetMinimalSize(120, 28), SetFill(0, 0), EndContainer(),
		NWidget(WWT_PANEL, Colours::DarkGreen, WID_CB_IMPROVE), SetMinimalSize(180, 28), SetFill(0, 0), EndContainer(),
		NWidget(WWT_PANEL, Colours::Grey, WID_CB_MENU), SetMinimalSize(64, 28), SetFill(0, 0), EndContainer(),
	EndContainer(),
};

static WindowDesc _civ_bottom_desc(
	WindowPosition::Manual, {}, 0, 0,
	WindowClass::CivBottomBar, WindowClass::None,
	{},
	_nested_civ_bottom_widgets
);

/* ========== End Turn ========== */

struct CivEndTurnWindow : Window {
	CivEndTurnWindow(WindowDesc &desc) : Window(desc)
	{
		this->InitNested();
		this->flags.Reset(WindowFlag::WhiteBorder);
	}

	Point OnInitialPosition([[maybe_unused]] int16_t sm_width, [[maybe_unused]] int16_t sm_height, [[maybe_unused]] int window_number) override
	{
		return { std::max(0, _screen.width - sm_width - 8), std::max(0, _screen.height - sm_height - 36) };
	}

	void OnPaint() override
	{
		this->DrawWidgets();
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		if (widget != WID_CE_BUTTON) return;
		Rect tr = r.Shrink(WidgetDimensions::scaled.framerect);
		tr.top = CentreBounds(r.top, r.bottom, GetCharacterHeight(FontSize::Normal));
		DrawString(tr, "END TURN", TextColour::White, AlignmentH::Centre);
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		if (widget != WID_CE_BUTTON) return;
		SndClickBeep();
		CivEndTurn();
		CivInvalidateHud();
	}

	void OnInvalidateData([[maybe_unused]] int data = 0, [[maybe_unused]] bool gui_scope = true) override
	{
		if (!gui_scope) return;
		this->SetDirty();
	}
};

static constexpr NWidgetPart _nested_civ_end_widgets[] = {
	NWidget(WWT_PANEL, Colours::Orange, WID_CE_BUTTON), SetMinimalSize(140, 40), SetFill(0, 0), EndContainer(),
};

static WindowDesc _civ_end_desc(
	WindowPosition::Manual, {}, 0, 0,
	WindowClass::CivEndTurn, WindowClass::None,
	{},
	_nested_civ_end_widgets
);

/* ========== City panel (kept) ========== */

struct CivCityPanelWindow : Window {
	CivCityID city_id = -1;

	CivCityPanelWindow(WindowDesc &desc, CivCityID id) : Window(desc), city_id(id)
	{
		this->InitNested();
		this->flags.Reset(WindowFlag::WhiteBorder);
	}

	void OnPaint() override
	{
		this->DrawWidgets();
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		const CivCity *c = CivCityGet(this->city_id);
		Rect tr = r.Shrink(WidgetDimensions::scaled.framerect);
		tr.top = CentreBounds(r.top, r.bottom, GetCharacterHeight(FontSize::Normal));
		if (c == nullptr && widget != WID_CC_CAPTION) {
			DrawString(tr, "—", TextColour::Silver, AlignmentH::Centre);
			return;
		}
		switch (widget) {
			case WID_CC_CAPTION:
				DrawString(tr, "City Info", TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_NAME:
				DrawString(tr, c->name, TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_STAGE:
				DrawString(tr, CivCityStageName(c->stage), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_POP:
				DrawString(tr, fmt::format("Population: {}", c->population), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_FOOD:
				DrawString(tr, fmt::format("Food stock: {}", c->food_stock), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_YIELD:
				DrawString(tr, fmt::format("Food yield ~{}", CivCityEstimateFoodYield(this->city_id)), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_GOLD:
				DrawString(tr, fmt::format("Gold: {}", c->gold), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_PROD:
				DrawString(tr, fmt::format("Production: {}", c->production), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_SCIENCE:
				DrawString(tr, fmt::format("Science: {}", c->science), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_DEFENSE:
				DrawString(tr, fmt::format("Defense: {}", c->defense), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_IRON:
				DrawString(tr, fmt::format("Iron: {}", c->iron), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_EQUIP:
				DrawString(tr, fmt::format("Equipment: {}", c->equipment), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_PLACE_HINT:
				if (CivDistrictIsPlacing() && CivDistrictPlaceCity() == this->city_id) {
					DrawString(tr, fmt::format("Place {}: click NW tile (Esc cancel)", CivDistrictTypeName(CivDistrictPlaceType())), TextColour::Orange, AlignmentH::Centre);
				} else {
					DrawString(tr, "Districts (50 gold) — pick type, then NW tile", TextColour::Silver, AlignmentH::Centre);
				}
				break;
			case WID_CC_RESIDENTIAL:
				DrawString(tr, "Residential", TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_INDUSTRIAL:
				DrawString(tr, "Industrial", TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_UNIVERSITY:
				DrawString(tr, "University", TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_MILITARY:
				DrawString(tr, "Military", TextColour::White, AlignmentH::Centre);
				break;
			default:
				break;
		}
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		CivDistrictType type = CivDistrictType::Residential;
		bool place = false;
		switch (widget) {
			case WID_CC_RESIDENTIAL: type = CivDistrictType::Residential; place = true; break;
			case WID_CC_INDUSTRIAL: type = CivDistrictType::Industrial; place = true; break;
			case WID_CC_UNIVERSITY: type = CivDistrictType::University; place = true; break;
			case WID_CC_MILITARY: type = CivDistrictType::Military; place = true; break;
			default: break;
		}
		if (!place) return;
		SndClickBeep();
		if (CivDistrictIsPlacing() && CivDistrictPlaceCity() == this->city_id && CivDistrictPlaceType() == type) {
			CivDistrictCancelPlace();
		} else {
			CivDistrictBeginPlace(this->city_id, type);
		}
		this->SetDirty();
	}

	void OnInvalidateData([[maybe_unused]] int data = 0, [[maybe_unused]] bool gui_scope = true) override
	{
		if (!gui_scope) return;
		if (CivCityGet(this->city_id) == nullptr) {
			this->Close();
			return;
		}
		this->SetDirty();
	}
};

static constexpr NWidgetPart _nested_civ_city_widgets[] = {
	NWidget(NWID_HORIZONTAL),
		NWidget(WWT_CLOSEBOX, Colours::DarkGreen),
		NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_CAPTION), SetMinimalSize(200, 14), SetFill(1, 0), EndContainer(),
	EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_NAME), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_STAGE), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_POP), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_FOOD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_YIELD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_GOLD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_PROD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_SCIENCE), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_DEFENSE), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_IRON), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_EQUIP), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_PLACE_HINT), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_RESIDENTIAL), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_INDUSTRIAL), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_UNIVERSITY), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CC_MILITARY), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
};

static WindowDesc _civ_city_desc(
	WindowPosition::Center, {}, 0, 0,
	WindowClass::CivCityPanel, WindowClass::None,
	{},
	_nested_civ_city_widgets
);

void ShowCivTurnPanel()
{
	if (FindWindowById(WindowClass::CivTopBar, 0) == nullptr) {
		new CivTopBarWindow(_civ_top_desc);
	}
	if (FindWindowById(WindowClass::CivBottomBar, 0) == nullptr) {
		new CivBottomBarWindow(_civ_bottom_desc);
	}
	if (FindWindowById(WindowClass::CivEndTurn, 0) == nullptr) {
		new CivEndTurnWindow(_civ_end_desc);
	}
}

void HideCivTurnPanel()
{
	CloseWindowById(WindowClass::CivTopBar, 0);
	CloseWindowById(WindowClass::CivBottomBar, 0);
	CloseWindowById(WindowClass::CivEndTurn, 0);
	CloseWindowById(WindowClass::CivTurnPanel, 0);
}

void ShowCivCityPanel(CivCityID id)
{
	Window *w = FindWindowById(WindowClass::CivCityPanel, 0);
	if (w != nullptr) {
		CloseWindowById(WindowClass::CivCityPanel, 0);
	}
	new CivCityPanelWindow(_civ_city_desc, id);
}

void HideCivCityPanel()
{
	CloseWindowById(WindowClass::CivCityPanel, 0);
}
