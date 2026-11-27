// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The "TimeManager" source, one kind only and as large as the canvas, as QuickOverlay's channel
// source: the operator adds it to the scenes where the timer belongs (the speaker's monitor, the
// stream). It draws the channel's private transition, so what TAKE puts on air, in its style, goes
// wherever the scene goes: OBS's Program, and with EasyMatrix the outputs whose scene contains it.
//
// With nothing on air it draws nothing and has the canvas size.
#pragma once

#include <obs.h>

namespace timemanager::timersource {

// The id of version 0.1.0's first source: kept, so the sources already in scenes stay.
inline constexpr const char *id = "time_manager_timer";

void registerSource();
// What every TimeManager source draws: the channel's transition, or nothing. Held weakly, so a
// source never keeps it alive; any thread may draw while the UI thread changes it.
void setTransition(obs_source_t *transition);

} // namespace timemanager::timersource
