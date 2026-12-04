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
// The wall clock minus the steady one, read once per session: a run's start on the wall clock is
// the same every time it is asked, for the state the other plugins and remote clients read.
qint64 steadyToWallMs();

void publish(const Project &project);

// One element of a style, as an element source draws it now: its definition, the style's size,
// and its text. Time and name are a timer's; message and clock are the same for every timer.
struct ElementView {
	bool found = false;
	Element element;
	int styleWidth = 1920;
	int styleHeight = 1080;
	QString text;
	Phase phase = Phase::Normal; // The time's colour.
};
// With preview, the name and the message show sample texts when they have none (the editor).
ElementView element(const QString &styleId, ElementKind kind, const QString &timerId, bool preview, const Now &now);
// The styles as last published, id and name in order: for the source's properties, read on any
// thread without waiting for Qt.
struct StyleName {
	QString id;
	QString name;
};
QVector<StyleName> styles();
// The sample message of the editor's preview, in OBS's language.
void setMessagePlaceholder(const QString &text);

} // namespace timemanager::board
