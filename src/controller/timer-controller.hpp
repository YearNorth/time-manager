// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The timers on the Qt thread: every command from the panel and the hotkeys runs here, changes the
// project and publishes a copy to the sources (board). Each change is saved with the scene
// collection, so a running timer survives a crash of OBS.
#pragma once

#include "model/timer.hpp"

#include <QObject>
#include <QStringList>

#include <functional>

namespace timemanager {

class TimerController : public QObject {
	Q_OBJECT

public:
	explicit TimerController(QObject *parent = nullptr);

	const Project &project() const { return project_; }
	Now now() const;
	void loadProject(const Project &project);
	// The scene collection is going: back to the default timers, nothing on air, nothing saved. A
	// collection with TimeManager's data loads them right after; a new collection (OBS does not
	// call the load for it) starts from the defaults instead of the outgoing collection's timers.
	void forgetProject();

	// The selected timer: the panel's commands and hotkeys act on it, and TAKE puts it on air.
	const Timer *selected() const { return project_.find(project_.selectedId); }
	void select(const QString &id);
	void selectNext();
	void selectPrevious();

	// TAKE puts the selected timer on air (and starts it, unless it says not to); Clear takes
	// what is on air away. Both with OBS's transition.
	bool canTake() const { return project_.canTake(); }
	void take();
	void clear();
	// For EasyMatrix's presets (obs/integration.hpp): make a timer the selected one, or put it on
	// air as TAKE does even if another one is selected. False when the id is not a timer.
	bool prepareTimer(const QString &id);
	bool takeTimer(const QString &id);

	// The TAKE's transition: one of OBS's by name, empty to follow the Program's.
	QString transition() const { return project_.transition; }
	void setTransition(const QString &name);

	void toggle(const QString &id);
	void reset(const QString &id);
	void adjust(const QString &id, qint64 deltaMs);
	// The same on the selected timer, for the hotkeys.
	void toggleSelected();
	// The TAKE row's start/pause and its hotkey: the timer on air, or the selected one when
	// nothing is on air.
	QString runTargetId() const { return project_.find(project_.onAirId) ? project_.onAirId : project_.selectedId; }
	void toggleOnAir() { toggle(runTargetId()); }
	void resetSelected();
	void addMinuteSelected() { adjust(project_.selectedId, 60000); }
	void removeMinuteSelected() { adjust(project_.selectedId, -60000); }

	// Speed, in percent of real time (Timer::ratePercent): from the panel's menu on a timer, and
	// with the hotkeys on the timer on air (or the selected one), as start/pause. Logged with the
	// time shown and the real time run.
	void setRate(const QString &id, int percent);
	void fasterOnAir();
	void slowerOnAir();
	void normalRateOnAir();

	// Definitions: a changed definition keeps the timer's run state.
	void addTimer(Timer timer);
	void updateTimer(const Timer &definition);
	// The same change to several timers at once (the Scaletta's selected rows), saved once.
	void editTimers(const QStringList &ids, const std::function<void(Timer &)> &change);
	void duplicateTimer(const QString &id);
	void removeTimer(const QString &id); // The last one too: the list may be empty.
	void moveTimer(int from, int to);

	// Styles: a copy of an existing one (its new id is returned), changes, removal. A removed
	// style's timers take the first one left; the last style is kept.
	QString duplicateStyle(const QString &id, const QString &name);
	void updateStyle(const Style &style);
	void removeStyle(const QString &id);

	void setMessageText(const QString &text);
	void setMessageVisible(bool visible);
	void toggleMessage() { setMessageVisible(!project_.message.visible); }

Q_SIGNALS:
	void stateChanged();
	// What is on air changed: the channel shows it, with a transition or, with cut, at once.
	void onAirChanged(bool cut);
	// The TAKE's transition was chosen in the panel: the renderer takes it.
	void transitionChosen();
	// Something worth saving now: the collection is saved, so a crash loses nothing.
	void configurationChanged();

private:
	void changed(bool save = true);
	void log(const char *what, const Timer &timer) const;

	Project project_;
};

} // namespace timemanager
