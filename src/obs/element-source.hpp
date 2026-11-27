// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// One element of a style (time, timer name, message, clock) as a source of its own, private and not
// in OBS's list: the scenes A and B of the TimeManager channel are made of these, so OBS's
// transitions, and FlyingLayers, move them as layers. The source is as large as the element's box
// on the canvas; its text is drawn inside, aligned and shrunk to fit, by Qt into a texture (OBS's
// FreeType text source loses glyphs at stage-timer sizes), the same on macOS and Windows.
#pragma once

#include "model/timer.hpp"

#include <obs.h>

#include <QString>

namespace timemanager::elementsource {

constexpr const char *id = "time_manager_element";

void registerSource();

// A new element source; released with obs_source_release(). timerId is empty for the message and
// the clock, which are the same for every timer. With preview, the name and the message show sample
// texts when they have none.
obs_source_t *create(const QString &styleId, ElementKind kind, const QString &timerId, bool preview);

} // namespace timemanager::elementsource
