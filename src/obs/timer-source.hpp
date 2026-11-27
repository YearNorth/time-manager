// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The "TimeManager" source the operator adds to scenes, one kind only and as large as the canvas,
// as QuickOverlay's: it draws the timer selected in the panel in that timer's style (time, name,
// message to the speaker, time of day, each where the style editor put it). Texts are drawn by Qt
// into textures, the same on macOS and Windows.
#pragma once

#include <obs.h>

#include <QString>

namespace timemanager::timersource {

constexpr const char *id = "time_manager_timer";

void registerSource();

// A private source for the style editor's preview: that style, with sample texts where the timer
// or the message have none. Released with obs_source_release().
obs_source_t *createPreview(const QString &styleId);

} // namespace timemanager::timersource
