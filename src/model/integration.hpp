// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// What TimeManager tells the other plugins of the suite, EasyMatrix's presets first: the timers by
// stable id, which one is ready (selected) and which one is on air. Without OBS, so it is tested on
// its own; obs/integration.hpp puts it behind OBS's proc handler. See docs/INTEGRATION.md. The same
// shape as QuickOverlay's.
#pragma once

#include "model/timer.hpp"

#include <QByteArray>

namespace timemanager::integration {

// Raised only when a call or a field changes meaning; new fields keep the version.
constexpr int apiVersion = 1;

// {"api":1,"ready":"<id>","onAir":"<id>","timers":[{"id","name","kind","style","running"…}…],
// "message":{…}}, in the panel's order. Each timer also carries what a remote panel needs to show
// its time without asking again (docs/INTEGRATION.md): its speed, limits and run, with the wall
// time the current run started at. steadyToWallMs turns the steady clock into the wall clock; it
// is fixed for a session, so the same state always gives the same text. nowWallMs, when not 0,
// adds "nowMs", OBS's wall clock at that moment, for a client whose clock differs.
QByteArray stateJson(const Project &project, qint64 steadyToWallMs = 0, qint64 nowWallMs = 0);

} // namespace timemanager::integration
