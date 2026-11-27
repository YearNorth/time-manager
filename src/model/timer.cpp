// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/timer.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

#include <algorithm>

namespace timemanager {

namespace {
constexpr qint64 dayMs = 24LL * 60 * 60 * 1000;

QString &defaultName()
{
	static QString name = QStringLiteral("Timer");
	return name;
}

// Milliseconds since local midnight.
qint64 timeOfDayMs(const Now &now)
{
	const qint64 local = now.wallMs + qint64(now.utcOffsetS) * 1000;
	return ((local % dayMs) + dayMs) % dayMs;
}

const char *kindName(TimerKind kind)
{
	switch (kind) {
	case TimerKind::CountUp:
		return "countup";
	case TimerKind::Target:
		return "target";
	case TimerKind::Clock:
		return "clock";
	case TimerKind::Countdown:
		break;
	}
	return "countdown";
}

TimerKind kindFrom(const QString &name)
{
	if (name == QLatin1String("countup"))
		return TimerKind::CountUp;
	if (name == QLatin1String("target"))
		return TimerKind::Target;
	if (name == QLatin1String("clock"))
		return TimerKind::Clock;
	return TimerKind::Countdown;
}

const char *formatName(TimeFormat format)
{
	switch (format) {
	case TimeFormat::MinutesSeconds:
		return "mm:ss";
	case TimeFormat::HoursMinutesSeconds:
		return "h:mm:ss";
	case TimeFormat::Auto:
		break;
	}
	return "auto";
}

TimeFormat formatFrom(const QString &name)
{
	if (name == QLatin1String("mm:ss"))
		return TimeFormat::MinutesSeconds;
	if (name == QLatin1String("h:mm:ss"))
		return TimeFormat::HoursMinutesSeconds;
	return TimeFormat::Auto;
}

QString two(qint64 value)
{
	return QStringLiteral("%1").arg(value, 2, 10, QLatin1Char('0'));
}
} // namespace

QString newId()
{
	return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void setDefaultTimerName(const QString &name)
{
	if (!name.isEmpty())
		defaultName() = name;
}

QString defaultTimerName()
{
	return defaultName();
}

QString formatDuration(qint64 ms, TimeFormat format, bool roundUp)
{
	const bool negative = ms < 0;
	const qint64 magnitude = negative ? -ms : ms;
	const qint64 seconds = roundUp ? (magnitude + 999) / 1000 : magnitude / 1000;
	const qint64 h = seconds / 3600, m = (seconds / 60) % 60, s = seconds % 60;
	QString text;
	if (format == TimeFormat::MinutesSeconds)
		text = two(seconds / 60) + QLatin1Char(':') + two(s);
	else if (format == TimeFormat::HoursMinutesSeconds || h > 0)
		text = QString::number(h) + QLatin1Char(':') + two(m) + QLatin1Char(':') + two(s);
	else
		text = two(m) + QLatin1Char(':') + two(s);
	// "-00:00" never shows: a negative value under a second is zero.
	return negative && seconds > 0 ? QLatin1Char('-') + text : text;
}

qint64 Timer::elapsedMs(const Now &now) const
{
	return elapsedBeforeMs + (running ? std::max<qint64>(0, now.steadyMs - runStartSteadyMs) : 0);
}

qint64 Timer::remainingMs(const Now &now) const
{
	if (kind == TimerKind::Target) {
		// The nearest occurrence of the time of day: within twelve hours before or after now.
		qint64 diff = qint64(target.msecsSinceStartOfDay()) - timeOfDayMs(now);
		if (diff < -dayMs / 2)
			diff += dayMs;
		else if (diff > dayMs / 2)
			diff -= dayMs;
		return diff;
	}
	return durationMs - elapsedMs(now);
}

Phase Timer::phase(const Now &now) const
{
	if (!hasLimit() || (kind == TimerKind::Countdown && !started()))
		return Phase::Normal;
	const qint64 left = remainingMs(now);
	if (left <= 0)
		return Phase::Overtime;
	if (dangerMs > 0 && left <= dangerMs)
		return Phase::Danger;
	if (warningMs > 0 && left <= warningMs)
		return Phase::Warning;
	return Phase::Normal;
}

QString Timer::display(const Now &now) const
{
	switch (kind) {
	case TimerKind::Clock: {
		const qint64 seconds = timeOfDayMs(now) / 1000;
		QString text = two(seconds / 3600) + QLatin1Char(':') + two((seconds / 60) % 60);
		return clockSeconds ? text + QLatin1Char(':') + two(seconds % 60) : text;
	}
	case TimerKind::CountUp:
		return formatDuration(elapsedMs(now), format, false);
	case TimerKind::Countdown:
	case TimerKind::Target:
		break;
	}
	const qint64 left = remainingMs(now);
	if (left > 0)
		return formatDuration(left, format, true);
	// Over time counts up from zero, a whole second at a time: -00:01 after one second.
	return formatDuration(overtime ? left : 0, format, false);
}

void Timer::start(const Now &now)
{
	if (!controllable() || running)
		return;
	running = true;
	runStartSteadyMs = now.steadyMs;
}

void Timer::pause(const Now &now)
{
	if (!running)
		return;
	elapsedBeforeMs = elapsedMs(now);
	running = false;
}

void Timer::toggle(const Now &now)
{
	if (running)
		pause(now);
	else
		start(now);
}

void Timer::reset()
{
	running = false;
	elapsedBeforeMs = 0;
	runStartSteadyMs = 0;
}

void Timer::adjust(qint64 deltaMs, const Now &now)
{
	if (!controllable())
		return;
	// Fold the current run in, so the change applies to what is shown now.
	elapsedBeforeMs = elapsedMs(now);
	if (running)
		runStartSteadyMs = now.steadyMs;
	if (kind == TimerKind::Countdown)
		elapsedBeforeMs -= deltaMs;
	else
		elapsedBeforeMs = std::max<qint64>(0, elapsedBeforeMs + deltaMs);
}

Timer *Project::find(const QString &id)
{
	const int i = indexOf(id);
	return i >= 0 ? &timers[i] : nullptr;
}

const Timer *Project::find(const QString &id) const
{
	const int i = indexOf(id);
	return i >= 0 ? &timers[i] : nullptr;
}

int Project::indexOf(const QString &id) const
{
	for (int i = 0; i < timers.size(); ++i)
		if (timers[i].id == id)
			return i;
	return -1;
}

QByteArray Project::toJson(const Now &now) const
{
	QJsonArray list;
	for (const auto &t : timers) {
		QJsonObject o;
		o["id"] = t.id;
		o["name"] = t.name;
		o["kind"] = QString::fromLatin1(kindName(t.kind));
		o["durationMs"] = double(t.durationMs);
		o["target"] = t.target.toString(QStringLiteral("HH:mm:ss"));
		o["warningMs"] = double(t.warningMs);
		o["dangerMs"] = double(t.dangerMs);
		o["overtime"] = t.overtime;
		o["format"] = QString::fromLatin1(formatName(t.format));
		o["clockSeconds"] = t.clockSeconds;
		if (t.running) {
			// The wall time it would have started at to show what it shows now.
			o["state"] = QStringLiteral("running");
			o["startedAtWallMs"] = double(now.wallMs - t.elapsedMs(now));
		} else if (t.elapsedBeforeMs != 0) {
			o["state"] = QStringLiteral("paused");
			o["elapsedMs"] = double(t.elapsedBeforeMs);
		} else {
			o["state"] = QStringLiteral("stopped");
		}
		list.append(o);
	}
	QJsonObject message;
	message["text"] = this->message.text;
	message["visible"] = this->message.visible;
	QJsonObject root;
	root["version"] = formatVersion;
	root["timers"] = list;
	root["message"] = message;
	root["selected"] = selectedId;
	return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

Project Project::fromJson(const QByteArray &json, const Now &now)
{
	const QJsonDocument doc = QJsonDocument::fromJson(json);
	if (!doc.isObject())
		return defaults();
	const QJsonObject root = doc.object();
	Project project;
	for (const auto &value : root["timers"].toArray()) {
		const QJsonObject o = value.toObject();
		Timer t;
		t.id = o["id"].toString();
		if (t.id.isEmpty() || project.find(t.id))
			t.id = newId();
		t.name = o["name"].toString();
		t.kind = kindFrom(o["kind"].toString());
		t.durationMs = std::max<qint64>(0, qint64(o["durationMs"].toDouble(double(t.durationMs))));
		const QTime target = QTime::fromString(o["target"].toString(), QStringLiteral("HH:mm:ss"));
		if (target.isValid())
			t.target = target;
		t.warningMs = std::max<qint64>(0, qint64(o["warningMs"].toDouble(double(t.warningMs))));
		t.dangerMs = std::max<qint64>(0, qint64(o["dangerMs"].toDouble(double(t.dangerMs))));
		t.overtime = o["overtime"].toBool(true);
		t.format = formatFrom(o["format"].toString());
		t.clockSeconds = o["clockSeconds"].toBool(true);
		const QString state = o["state"].toString();
		if (t.controllable() && state == QLatin1String("running")) {
			// Picked up where it is now: the time since it started, read on the wall clock.
			t.running = true;
			t.elapsedBeforeMs = std::max<qint64>(0, now.wallMs - qint64(o["startedAtWallMs"].toDouble()));
			t.runStartSteadyMs = now.steadyMs;
		} else if (t.controllable() && state == QLatin1String("paused")) {
			t.elapsedBeforeMs = qint64(o["elapsedMs"].toDouble());
		}
		project.timers.append(t);
	}
	const QJsonObject message = root["message"].toObject();
	project.message.text = message["text"].toString();
	project.message.visible = message["visible"].toBool();
	project.selectedId = root["selected"].toString();
	if (project.timers.isEmpty())
		project.timers = defaults().timers;
	if (!project.find(project.selectedId))
		project.selectedId = project.timers.first().id;
	return project;
}

Project Project::defaults()
{
	Project project;
	Timer t;
	t.id = newId();
	t.name = defaultTimerName();
	project.timers.append(t);
	project.selectedId = t.id;
	return project;
}

} // namespace timemanager
