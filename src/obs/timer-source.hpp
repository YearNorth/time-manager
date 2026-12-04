// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The "TimeManager" source, one kind only and as large as the canvas, as QuickOverlay's channel
// source: the operator adds it to the scenes where the timer belongs (the speaker's monitor, the
// stream). It draws a channel's private transition, so what TAKE puts on air goes wherever the scene
// goes: OBS's Program, and with EasyMatrix the outputs whose scene contains it.
//
// Since 1.2.0 a source has a style in its properties: "Follow Rundown" (empty, the default: the
// timer's own style, as before) or one of the styles. Each style asked by some source has a channel
// of its own (channel-hub.hpp), moved by the same TAKE and Clear; a source draws the channel of its
// style, or the Rundown's while that one does not exist (just asked, or the style was deleted).
//
// With nothing on air it draws nothing and has the canvas size.
#pragma once

#include <obs.h>

#include <QSet>
#include <QString>

namespace timemanager::timersource {

// The id of version 0.1.0's first source: kept, so the sources already in scenes stay.
inline constexpr const char *id = "time_manager_timer";
// The source's setting: a style id, or empty for "Follow Rundown".
inline constexpr const char *styleSetting = "style";

void registerSource();
// What the sources of `styleKey` draw: that channel's transition, or nothing. Empty key: the
// Rundown's channel. Held weakly, so a source never keeps it alive; any thread may draw while the
// UI thread changes it.
void setTransition(const QString &styleKey, obs_source_t *transition);
// The styles the sources ask for now, the Rundown's (empty) left out. Any thread.
QSet<QString> wantedStyles();

} // namespace timemanager::timersource
