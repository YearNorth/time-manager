// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// What the sources show, shared between the Qt thread (the controller writes a copy of the
// timers and the message on every change) and OBS's graphics thread (the sources read it at every
// frame). A timer's text depends only on its copy and the clocks, so a source never waits for Qt.
#pragma once

#include "model/timer.hpp"

#include <QString>

namespace timemanager::board {

// The clocks now: steady, wall and local offset.
Now now();

void publish(const Project &project);

// What the source draws now: the style and the text of each element.
struct Frame {
	bool hasStyle = false;
	Style style;
	QString texts[elementKinds]; // Empty: nothing drawn for that element.
	Phase phase = Phase::Normal; // The time's colour.
};
// The timer selected in the panel, in its style. With styleId, that style instead (the editor's
// preview); with placeholders, the name and the message show sample texts when they have none.
Frame frame(const Now &now, const QString &styleId = QString(), bool placeholders = false);
// The sample message of the editor's preview, in OBS's language.
void setMessagePlaceholder(const QString &text);

} // namespace timemanager::board
