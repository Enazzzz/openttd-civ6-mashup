/*
 * This file is part of OpenTTD / openttd-civ6-mashup.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 */

/** @file civ_gui.cpp End Turn panel + city founding / info / district UI. */

#include "../stdafx.h"
#include "civ_gui.h"
#include "civ_mode.h"
#include "civ_turn.h"
#include "civ_unit.h"
#include "civ_city.h"
#include "civ_district.h"
#include "../window_gui.h"
#include "../window_func.h"
#include "../gfx_func.h"
#include "../gfx_type.h"
#include "../sound_func.h"
#include "../strings_func.h"
#include "../core/geometry_func.hpp"
#include "../safeguards.h"

#include "../3rdparty/fmt/format.h"

enum CivTurnWidgets : WidgetID {
	WID_CIV_CAPTION,
	WID_CIV_CALENDAR,
	WID_CIV_SCOUT,
	WID_CIV_CITIES,
	WID_CIV_FOUND,
	WID_CIV_END_TURN,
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

struct CivTurnPanelWindow : Window {
	CivTurnPanelWindow(WindowDesc &desc) : Window(desc)
	{
		this->InitNested();
		this->flags.Reset(WindowFlag::WhiteBorder);
	}

	Point OnInitialPosition([[maybe_unused]] int16_t sm_width, [[maybe_unused]] int16_t sm_height, [[maybe_unused]] int window_number) override
	{
		Point pt = { std::max(0, _screen.width - sm_width - 8), 40 };
		return pt;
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
			case WID_CIV_CAPTION:
				DrawString(tr, "Civilization Simulation", TextColour::White, AlignmentH::Centre);
				break;
			case WID_CIV_CALENDAR:
				DrawString(tr, CivGetCalendarLabel(), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CIV_SCOUT: {
				const CivScout &s = CivGetScout();
				std::string line = s.exists
					? fmt::format("Scout MP: {}/{}{}", s.movement_points, CIV_SCOUT_MAX_MP, s.selected ? " (selected)" : "")
					: "No scout";
				DrawString(tr, line, TextColour::White, AlignmentH::Centre);
				break;
			}
			case WID_CIV_CITIES: {
				const uint n = CivCityCount();
				std::string line;
				if (n == 0) {
					line = "Cities: 0";
				} else {
					CivCityID focus = CivCityGetFocused();
					const CivCity *c = CivCityGet(focus >= 0 ? focus : 0);
					/* Prefer capital (id 0 if exists) for summary when nothing focused. */
					if (focus < 0) {
						for (CivCityID i = 0; i < static_cast<CivCityID>(CIV_MAX_CITIES); i++) {
							if (CivCityGet(i) != nullptr) {
								c = CivCityGet(i);
								break;
							}
						}
					}
					if (c != nullptr) {
						line = fmt::format("Cities: {} — {} ({}, {})", n, c->name, CivCityStageName(c->stage), c->population);
					} else {
						line = fmt::format("Cities: {}", n);
					}
				}
				DrawString(tr, line, TextColour::White, AlignmentH::Centre);
				break;
			}
			case WID_CIV_FOUND: {
				const CivScout &s = CivGetScout();
				const bool can = s.exists && s.selected && CivCityCanFoundAt(s.tile);
				DrawString(tr, can ? "Found City" : "Found City (unavailable)", can ? TextColour::White : TextColour::Silver, AlignmentH::Centre);
				break;
			}
			case WID_CIV_END_TURN:
				DrawString(tr, "End Turn", TextColour::White, AlignmentH::Centre);
				break;
			default:
				break;
		}
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		switch (widget) {
			case WID_CIV_END_TURN:
				SndClickBeep();
				CivEndTurn();
				this->SetDirty();
				break;
			case WID_CIV_FOUND: {
				const CivScout &s = CivGetScout();
				if (!s.exists || !s.selected || !CivCityCanFoundAt(s.tile)) break;
				SndClickBeep();
				CivCityTryFoundAt(s.tile);
				this->SetDirty();
				break;
			}
			default:
				break;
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
				return EventState::Handled;
			default:
				return EventState::NotHandled;
		}
	}
};

static constexpr NWidgetPart _nested_civ_turn_widgets[] = {
	NWidget(NWID_HORIZONTAL),
		NWidget(WWT_CLOSEBOX, Colours::DarkGreen),
		NWidget(WWT_PANEL, Colours::DarkGreen, WID_CIV_CAPTION), SetMinimalSize(220, 14), SetFill(1, 0), EndContainer(),
	EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CIV_CALENDAR), SetMinimalSize(260, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CIV_SCOUT), SetMinimalSize(260, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CIV_CITIES), SetMinimalSize(260, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CIV_FOUND), SetMinimalSize(260, 18), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::DarkGreen, WID_CIV_END_TURN), SetMinimalSize(260, 20), SetFill(1, 0), EndContainer(),
};

static WindowDesc _civ_turn_desc(
	WindowPosition::Manual, "civ_turn_panel", 0, 0,
	WindowClass::CivTurnPanel, WindowClass::None,
	{},
	_nested_civ_turn_widgets
);

struct CivCityPanelWindow : Window {
	CivCityID city_id = -1;

	CivCityPanelWindow(WindowDesc &desc, CivCityID id) : Window(desc), city_id(id)
	{
		this->InitNested(id);
		this->flags.Reset(WindowFlag::WhiteBorder);
	}

	Point OnInitialPosition([[maybe_unused]] int16_t sm_width, [[maybe_unused]] int16_t sm_height, [[maybe_unused]] int window_number) override
	{
		Point pt = { 8, 40 };
		return pt;
	}

	void OnPaint() override
	{
		this->DrawWidgets();
	}

	/** Label for a district place button. */
	static std::string PlaceButtonLabel(CivCityID city, CivDistrictType type, const char *name)
	{
		const bool placing = CivDistrictIsPlacing() && CivDistrictPlaceCity() == city && CivDistrictPlaceType() == type;
		const bool owned = CivDistrictCityHasType(city, type);
		if (owned) return fmt::format("{} (built)", name);
		if (placing) return fmt::format("{} (placing…)", name);
		return fmt::format("{} (50g)", name);
	}

	void DrawWidget(const Rect &r, WidgetID widget) const override
	{
		Rect tr = r.Shrink(WidgetDimensions::scaled.framerect);
		tr.top = CentreBounds(r.top, r.bottom, GetCharacterHeight(FontSize::Normal));
		const CivCity *c = CivCityGet(this->city_id);
		if (c == nullptr) {
			if (widget == WID_CC_CAPTION) DrawString(tr, "City Info", TextColour::White, AlignmentH::Centre);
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
				DrawString(tr, fmt::format("Stage: {}", CivCityStageName(c->stage)), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_POP:
				DrawString(tr, fmt::format("Population: {}", c->population), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_FOOD:
				DrawString(tr, fmt::format("Food stock: {}", c->food_stock), TextColour::White, AlignmentH::Centre);
				break;
			case WID_CC_YIELD:
				DrawString(tr, fmt::format("Food / turn: ~{}", CivCityEstimateFoodYield(this->city_id)), TextColour::White, AlignmentH::Centre);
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
			case WID_CC_PLACE_HINT: {
				std::string hint = CivDistrictIsPlacing() && CivDistrictPlaceCity() == this->city_id
					? fmt::format("Click NW tile for {} (Esc cancels)", CivDistrictTypeName(CivDistrictPlaceType()))
					: "Districts: pick type, click map NW corner";
				DrawString(tr, hint, TextColour::White, AlignmentH::Centre);
				break;
			}
			case WID_CC_RESIDENTIAL: {
				const bool ok = !CivDistrictCityHasType(this->city_id, CivDistrictType::Residential) && c->gold >= CIV_DISTRICT_GOLD_COST;
				DrawString(tr, PlaceButtonLabel(this->city_id, CivDistrictType::Residential, "Residential"),
						ok || (CivDistrictIsPlacing() && CivDistrictPlaceType() == CivDistrictType::Residential) ? TextColour::White : TextColour::Silver,
						AlignmentH::Centre);
				break;
			}
			case WID_CC_INDUSTRIAL: {
				const bool ok = !CivDistrictCityHasType(this->city_id, CivDistrictType::Industrial) && c->gold >= CIV_DISTRICT_GOLD_COST;
				DrawString(tr, PlaceButtonLabel(this->city_id, CivDistrictType::Industrial, "Industrial"),
						ok || (CivDistrictIsPlacing() && CivDistrictPlaceType() == CivDistrictType::Industrial) ? TextColour::White : TextColour::Silver,
						AlignmentH::Centre);
				break;
			}
			case WID_CC_UNIVERSITY: {
				const bool ok = !CivDistrictCityHasType(this->city_id, CivDistrictType::University) && c->gold >= CIV_DISTRICT_GOLD_COST;
				DrawString(tr, PlaceButtonLabel(this->city_id, CivDistrictType::University, "University"),
						ok || (CivDistrictIsPlacing() && CivDistrictPlaceType() == CivDistrictType::University) ? TextColour::White : TextColour::Silver,
						AlignmentH::Centre);
				break;
			}
			case WID_CC_MILITARY: {
				const bool ok = !CivDistrictCityHasType(this->city_id, CivDistrictType::Military) && c->gold >= CIV_DISTRICT_GOLD_COST;
				DrawString(tr, PlaceButtonLabel(this->city_id, CivDistrictType::Military, "Military"),
						ok || (CivDistrictIsPlacing() && CivDistrictPlaceType() == CivDistrictType::Military) ? TextColour::White : TextColour::Silver,
						AlignmentH::Centre);
				break;
			}
			default:
				break;
		}
	}

	void OnClick([[maybe_unused]] Point pt, WidgetID widget, [[maybe_unused]] int click_count) override
	{
		const CivCity *c = CivCityGet(this->city_id);
		if (c == nullptr) return;

		CivDistrictType type = CivDistrictType::Residential;
		bool place = false;
		switch (widget) {
			case WID_CC_RESIDENTIAL:
				type = CivDistrictType::Residential;
				place = true;
				break;
			case WID_CC_INDUSTRIAL:
				type = CivDistrictType::Industrial;
				place = true;
				break;
			case WID_CC_UNIVERSITY:
				type = CivDistrictType::University;
				place = true;
				break;
			case WID_CC_MILITARY:
				type = CivDistrictType::Military;
				place = true;
				break;
			default:
				break;
		}
		if (!place) return;
		if (CivDistrictCityHasType(this->city_id, type)) return;
		SndClickBeep();
		CivDistrictBeginPlace(this->city_id, type);
		this->SetDirty();
	}

	void OnInvalidateData([[maybe_unused]] int data = 0, [[maybe_unused]] bool gui_scope = true) override
	{
		if (!gui_scope) return;
		/* Keep panel pointed at focused city when focus changes. */
		CivCityID focus = CivCityGetFocused();
		if (focus >= 0 && focus != this->city_id && CivCityGet(focus) != nullptr) {
			this->city_id = focus;
		}
		if (CivCityGet(this->city_id) == nullptr) {
			CivDistrictCancelPlace();
			this->Close();
			return;
		}
		this->SetDirty();
	}

	EventState OnKeyPress([[maybe_unused]] char32_t key, uint16_t keycode) override
	{
		if (keycode == WKC_ESC && CivDistrictIsPlacing()) {
			CivDistrictCancelPlace();
			this->SetDirty();
			return EventState::Handled;
		}
		return EventState::NotHandled;
	}

	void Close(int data = 0) override
	{
		if (CivDistrictIsPlacing() && CivDistrictPlaceCity() == this->city_id) {
			CivDistrictCancelPlace();
		}
		this->Window::Close(data);
	}
};

static constexpr NWidgetPart _nested_civ_city_widgets[] = {
	NWidget(NWID_HORIZONTAL),
		NWidget(WWT_CLOSEBOX, Colours::Brown),
		NWidget(WWT_PANEL, Colours::Brown, WID_CC_CAPTION), SetMinimalSize(200, 14), SetFill(1, 0), EndContainer(),
	EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_NAME), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_STAGE), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_POP), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_FOOD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_YIELD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_GOLD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_PROD), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_SCIENCE), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_DEFENSE), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_IRON), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_EQUIP), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_PLACE_HINT), SetMinimalSize(240, 16), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_RESIDENTIAL), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_INDUSTRIAL), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_UNIVERSITY), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
	NWidget(WWT_PANEL, Colours::Brown, WID_CC_MILITARY), SetMinimalSize(240, 18), SetFill(1, 0), EndContainer(),
};

static WindowDesc _civ_city_desc(
	WindowPosition::Manual, "civ_city_panel", 0, 0,
	WindowClass::CivCityPanel, WindowClass::None,
	{},
	_nested_civ_city_widgets
);

void ShowCivTurnPanel()
{
	if (!IsCivGameplayActive()) return;
	if (FindWindowById(WindowClass::CivTurnPanel, 0) != nullptr) return;
	new CivTurnPanelWindow(_civ_turn_desc);
}

void HideCivTurnPanel()
{
	CloseWindowById(WindowClass::CivTurnPanel, 0);
}

void ShowCivCityPanel(CivCityID id)
{
	if (!IsCivGameplayActive() || CivCityGet(id) == nullptr) return;
	Window *w = FindWindowById(WindowClass::CivCityPanel, 0);
	if (w != nullptr) {
		InvalidateWindowData(WindowClass::CivCityPanel, 0);
		w->SetDirty();
		return;
	}
	new CivCityPanelWindow(_civ_city_desc, id);
}

void HideCivCityPanel()
{
	CloseWindowById(WindowClass::CivCityPanel, 0);
}
