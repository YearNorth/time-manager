// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// What the sources show, shared between the Qt thread (the controller writes a copy of the
// timers and the message on every change) and OBS's graphics thread (the sources read it at every
// frame). A timer's text depends only on its copy and the clocks, so a source never waits for Qt.
#pragma once

#include "model/timer.hpp"

#include <QPair>
#include <QString>
#include <QVector>

namespace timemanager::board {

// The clocks now: steady, wall and local offset.
Now now();

void publish(const Project &project);

struct TimerView {
	bool found = false;
	QString text;
	Phase phase = Phase::Normal;
};
// An empty id is the timer selected in the panel.
TimerView timer(const QString &id, const Now &now);
Message message();
// Id and name of every timer, in the panel's order: the sources' lists.
QVector<QPair<QString, QString>> timers();

} // namespace timemanager::board
