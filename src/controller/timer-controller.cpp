// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "controller/timer-controller.hpp"
#include "obs/board.hpp"

#include <obs-module.h>

#include <algorithm>

namespace timemanager {

TimerController::TimerController(QObject *parent) : QObject(parent), project_(Project::defaults())
{
	board::publish(project_);
}

Now TimerController::now() const
{
	return board::now();
}

void TimerController::loadProject(const Project &project)
{
	project_ = project;
	changed(false); // Just read: nothing new to save.
	Q_EMIT onAirChanged(true);
}

void TimerController::forgetProject()
{
	project_ = Project::defaults();
	changed(false);
}

void TimerController::take()
{
	if (!project_.take(now()))
		return;
	changed();
	Q_EMIT onAirChanged(false);
}

bool TimerController::prepareTimer(const QString &id)
{
	if (!project_.find(id))
		return false;
	select(id);
	return true;
}

bool TimerController::takeTimer(const QString &id)
{
	if (!project_.find(id))
		return false;
	select(id);
	take(); // On air already in its style: nothing to do.
	return true;
}

void TimerController::setTransition(const QString &name)
{
	if (name == project_.transition)
		return;
	project_.transition = name;
	blog(LOG_INFO, "[time-manager] TAKE transition: %s", name.isEmpty() ? "Follow Program" : name.toUtf8().constData());
	Q_EMIT transitionChosen();
	changed();
}

void TimerController::clear()
{
	// The talk's real length next to what the timer showed: they differ after a change of speed
	// or a minute added or taken.
	if (const Timer *t = project_.find(project_.onAirId); t && t->controllable() && t->started())
		blog(LOG_INFO, "[time-manager] %s: off air at %s, run %s in real time, speed %d%%",
		     t->name.toUtf8().constData(), t->display(now()).toUtf8().constData(),
		     formatDuration(t->realElapsedMs(now()), TimeFormat::Auto, false).toUtf8().constData(), t->ratePercent);
	if (!project_.clear())
		return;
	changed();
	Q_EMIT onAirChanged(false);
}

void TimerController::select(const QString &id)
{
	if (id == project_.selectedId || !project_.find(id))
		return;
	project_.selectedId = id;
	changed();
}

void TimerController::selectNext()
{
	const int i = project_.indexOf(project_.selectedId);
	if (i + 1 < project_.timers.size())
		select(project_.timers[i + 1].id);
}

void TimerController::selectPrevious()
{
	const int i = project_.indexOf(project_.selectedId);
	if (i > 0)
		select(project_.timers[i - 1].id);
}

void TimerController::toggle(const QString &id)
{
	Timer *t = project_.find(id);
	if (!t || !t->controllable())
		return;
	t->toggle(now());
	log(t->running ? "start" : "pause", *t);
	changed();
}

void TimerController::reset(const QString &id)
{
	Timer *t = project_.find(id);
	if (!t || !t->controllable())
		return;
	t->reset();
	log("reset", *t);
	changed();
}

void TimerController::adjust(const QString &id, qint64 deltaMs)
{
	Timer *t = project_.find(id);
	if (!t || !t->controllable())
		return;
	t->adjust(deltaMs, now());
	blog(LOG_INFO, "[time-manager] %s: %+lld s", t->name.toUtf8().constData(), (long long)(deltaMs / 1000));
	changed();
}

void TimerController::setRate(const QString &id, int percent)
{
	Timer *t = project_.find(id);
	if (!t || !t->controllable())
		return;
	const int before = t->ratePercent;
	t->setRate(percent, now());
	if (t->ratePercent == before)
		return;
	blog(LOG_INFO, "[time-manager] %s: speed %d%% at %s (real time run %s)", t->name.toUtf8().constData(),
	     t->ratePercent, t->display(now()).toUtf8().constData(),
	     formatDuration(t->realElapsedMs(now()), TimeFormat::Auto, false).toUtf8().constData());
	changed();
}

void TimerController::fasterOnAir()
{
	if (const Timer *t = project_.find(runTargetId()))
		setRate(t->id, t->ratePercent + Timer::rateStepPercent);
}

void TimerController::slowerOnAir()
{
	if (const Timer *t = project_.find(runTargetId()))
		setRate(t->id, t->ratePercent - Timer::rateStepPercent);
}

void TimerController::normalRateOnAir()
{
	setRate(runTargetId(), 100);
}

void TimerController::toggleSelected()
{
	toggle(project_.selectedId);
}

void TimerController::resetSelected()
{
	reset(project_.selectedId);
}

void TimerController::addTimer(Timer timer)
{
	timer.id = newId();
	timer.reset();
	if (!project_.findStyle(timer.styleId))
		timer.styleId = selected() ? selected()->styleId : project_.styles.first().id;
	// After the selected one, which becomes the new one: ready to start.
	const int at = project_.indexOf(project_.selectedId) + 1;
	project_.timers.insert(at > 0 ? at : project_.timers.size(), timer);
	project_.selectedId = timer.id;
	changed();
}

namespace {
// A new definition over a timer: of the same kind the run goes on (a new duration applies to the
// time already gone); of another kind it starts from the beginning.
void applyDefinition(Timer &t, const Timer &definition)
{
	Timer updated = definition;
	updated.id = t.id;
	if (definition.kind == t.kind && t.controllable()) {
		updated.running = t.running;
		updated.elapsedBeforeMs = t.elapsedBeforeMs;
		updated.runStartSteadyMs = t.runStartSteadyMs;
		updated.realBeforeMs = t.realBeforeMs;
		updated.ratePercent = t.ratePercent; // Its speed is part of the run, not of the definition.
	} else {
		updated.reset();
	}
	t = updated;
}
} // namespace

void TimerController::updateTimer(const Timer &definition)
{
	Timer *t = project_.find(definition.id);
	if (!t)
		return;
	applyDefinition(*t, definition);
	changed();
}

void TimerController::editTimers(const QStringList &ids, const std::function<void(Timer &)> &change)
{
	bool any = false;
	for (const auto &id : ids)
		if (Timer *t = project_.find(id)) {
			Timer definition = *t;
			change(definition);
			applyDefinition(*t, definition);
			any = true;
		}
	if (any)
		changed();
}

void TimerController::duplicateTimer(const QString &id)
{
	const Timer *t = project_.find(id);
	if (!t)
		return;
	Timer copy = *t;
	const int at = project_.indexOf(id) + 1;
	copy.id = newId();
	copy.reset();
	project_.timers.insert(at, copy);
	project_.selectedId = copy.id;
	changed();
}

void TimerController::removeTimer(const QString &id)
{
	const int i = project_.indexOf(id);
	if (i < 0)
		return;
	project_.timers.removeAt(i);
	// The next one becomes the selected one; with the last timer gone the list is empty.
	if (project_.selectedId == id)
		project_.selectedId =
			project_.timers.isEmpty() ? QString() : project_.timers[qMin(i, int(project_.timers.size()) - 1)].id;
	// The timer on air goes off air with it.
	const bool wasOnAir = project_.onAirId == id && project_.clear();
	changed();
	if (wasOnAir)
		Q_EMIT onAirChanged(false);
}

void TimerController::moveTimer(int from, int to)
{
	if (from == to || from < 0 || to < 0 || from >= project_.timers.size() || to >= project_.timers.size())
		return;
	project_.timers.move(from, to);
	changed();
}

QString TimerController::duplicateStyle(const QString &id, const QString &name)
{
	const Style *source = project_.findStyle(id);
	if (!source)
		return {};
	Style copy = *source;
	copy.id = newId();
	copy.name = name;
	project_.styles.append(copy);
	changed();
	return copy.id;
}

void TimerController::updateStyle(const Style &style)
{
	Style *s = project_.findStyle(style.id);
	if (!s)
		return;
	*s = style;
	changed();
}

void TimerController::removeStyle(const QString &id)
{
	if (project_.styles.size() <= 1 || !project_.findStyle(id))
		return;
	project_.styles.erase(std::remove_if(project_.styles.begin(), project_.styles.end(),
					     [&](const Style &s) { return s.id == id; }),
			      project_.styles.end());
	for (auto &t : project_.timers)
		if (t.styleId == id)
			t.styleId = project_.styles.first().id;
	// The timer on air stays on air, at once in the style it has now.
	const bool onAirStyle = project_.onAirStyleId == id;
	if (onAirStyle)
		if (const Timer *t = project_.find(project_.onAirId))
			project_.onAirStyleId = t->styleId;
	changed();
	if (onAirStyle)
		Q_EMIT onAirChanged(true);
}

void TimerController::setMessageText(const QString &text)
{
	if (text == project_.message.text)
		return;
	project_.message.text = text;
	changed();
}

void TimerController::setMessageVisible(bool visible)
{
	if (visible == project_.message.visible)
		return;
	project_.message.visible = visible;
	blog(LOG_INFO, "[time-manager] message %s", visible ? "shown" : "hidden");
	changed();
}

void TimerController::changed(bool save)
{
	board::publish(project_);
	Q_EMIT stateChanged();
	if (save)
		Q_EMIT configurationChanged();
}

void TimerController::log(const char *what, const Timer &timer) const
{
	blog(LOG_INFO, "[time-manager] %s: %s at %s", timer.name.toUtf8().constData(), what,
	     timer.display(now()).toUtf8().constData());
}

} // namespace timemanager
