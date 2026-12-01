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

QHash<QString, QString> &styleNames()
{
	static QHash<QString, QString> names;
	return names;
}

const char *alignName(Align align)
{
	return align == Align::Left ? "left" : align == Align::Right ? "right" : "center";
}

Align alignFrom(const QString &name)
{
	return name == QLatin1String("left") ? Align::Left : name == QLatin1String("right") ? Align::Right : Align::Center;
}

Element element(ElementKind kind, bool visible, QRectF rect, int size, bool bold, Align align, const char *color)
{
	Element e;
	e.kind = kind;
	e.visible = visible;
	e.rect = rect;
	e.size = size;
	e.bold = bold;
	e.align = align;
	e.color = QString::fromLatin1(color);
	return e;
}

QJsonObject elementToJson(const Element &e)
{
	QJsonObject o;
	o["visible"] = e.visible;
	o["x"] = e.rect.x();
	o["y"] = e.rect.y();
	o["width"] = e.rect.width();
	o["height"] = e.rect.height();
	o["font"] = e.font;
	o["size"] = e.size;
	o["bold"] = e.bold;
	o["align"] = QString::fromLatin1(alignName(e.align));
	o["color"] = e.color;
	if (e.kind == ElementKind::Time) {
		o["warningColor"] = e.warningColor;
		o["dangerColor"] = e.dangerColor;
		o["overtimeColor"] = e.overtimeColor;
	}
	if (e.kind == ElementKind::Clock)
		o["seconds"] = e.seconds;
	return o;
}

// Missing values keep the preset's: a style saved by an older version stays as it was.
Element elementFromJson(const QJsonObject &o, Element e)
{
	e.visible = o["visible"].toBool(e.visible);
	e.rect = QRectF(o["x"].toDouble(e.rect.x()), o["y"].toDouble(e.rect.y()),
			std::max(4.0, o["width"].toDouble(e.rect.width())), std::max(4.0, o["height"].toDouble(e.rect.height())));
	e.font = o["font"].toString(e.font);
	e.size = std::max(1, o["size"].toInt(e.size));
	e.bold = o["bold"].toBool(e.bold);
	if (o.contains("align"))
		e.align = alignFrom(o["align"].toString());
	e.color = o["color"].toString(e.color);
	e.warningColor = o["warningColor"].toString(e.warningColor);
	e.dangerColor = o["dangerColor"].toString(e.dangerColor);
	e.overtimeColor = o["overtimeColor"].toString(e.overtimeColor);
	e.seconds = o["seconds"].toBool(e.seconds);
	return e;
}

const char *elementKey(ElementKind kind)
{
	switch (kind) {
	case ElementKind::Name:
		return "name";
	case ElementKind::Message:
		return "message";
	case ElementKind::Clock:
		return "clock";
	case ElementKind::Time:
		break;
	}
	return "time";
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

QString clockText(const Now &now, bool seconds)
{
	const qint64 s = timeOfDayMs(now) / 1000;
	const QString text = two(s / 3600) + QLatin1Char(':') + two((s / 60) % 60);
	return seconds ? text + QLatin1Char(':') + two(s % 60) : text;
}

qint64 parseDuration(const QString &text)
{
	const QStringList parts = text.trimmed().split(QLatin1Char(':'));
	if (parts.isEmpty() || parts.size() > 3)
		return -1;
	qint64 values[3] = {0, 0, 0};
	for (int i = 0; i < parts.size(); ++i) {
		bool ok = false;
		values[i] = parts[i].trimmed().toLongLong(&ok);
		if (!ok || values[i] < 0 || (i > 0 && values[i] > 59))
			return -1;
	}
	qint64 seconds = 0;
	if (parts.size() == 1)
		seconds = values[0] * 60; // A single number is minutes.
	else if (parts.size() == 2)
		seconds = values[0] * 60 + values[1];
	else
		seconds = values[0] * 3600 + values[1] * 60 + values[2];
	return seconds <= 86399 ? seconds * 1000 : -1;
}

QTime parseTimeOfDay(const QString &text)
{
	const QString t = text.trimmed();
	for (const auto &format : {QStringLiteral("H:mm"), QStringLiteral("H:mm:ss")}) {
		const QTime time = QTime::fromString(t, format);
		if (time.isValid())
			return time;
	}
	return {};
}

qint64 Timer::elapsedMs(const Now &now) const
{
	const qint64 run = running ? std::max<qint64>(0, now.steadyMs - runStartSteadyMs) : 0;
	return elapsedBeforeMs + run * ratePercent / 100;
}

qint64 Timer::realElapsedMs(const Now &now) const
{
	return realBeforeMs + (running ? std::max<qint64>(0, now.steadyMs - runStartSteadyMs) : 0);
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
	case TimerKind::Clock:
		return clockText(now, clockSeconds);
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
	realBeforeMs = realElapsedMs(now);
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
	realBeforeMs = 0;
	runStartSteadyMs = 0;
	ratePercent = 100;
}

void Timer::adjust(qint64 deltaMs, const Now &now)
{
	if (!controllable())
		return;
	// Fold the current run in, so the change applies to what is shown now.
	elapsedBeforeMs = elapsedMs(now);
	realBeforeMs = realElapsedMs(now);
	if (running)
		runStartSteadyMs = now.steadyMs;
	if (kind == TimerKind::Countdown)
		elapsedBeforeMs -= deltaMs;
	else
		elapsedBeforeMs = std::max<qint64>(0, elapsedBeforeMs + deltaMs);
}

void Timer::setRate(int percent, const Now &now)
{
	if (!controllable())
		return;
	percent = std::clamp(percent, minRatePercent, maxRatePercent);
	if (percent == ratePercent)
		return;
	// The run so far at the old speed, the rest at the new one: the time shown does not jump.
	elapsedBeforeMs = elapsedMs(now);
	realBeforeMs = realElapsedMs(now);
	if (running)
		runStartSteadyMs = now.steadyMs;
	ratePercent = percent;
}

QStringList presetStyleKeys()
{
	return {QStringLiteral("speaker"), QStringLiteral("corner")};
}

void setPresetStyleNames(const QHash<QString, QString> &names)
{
	styleNames() = names;
}

Style presetStyle(const QString &key)
{
	Style s;
	s.id = QStringLiteral("preset-") + key;
	s.name = styleNames().value(key, key);
	if (key == QLatin1String("corner")) {
		// Small, bottom right, for the stream; the message along the bottom on the left.
		s.elements = {
			element(ElementKind::Time, true, {1440, 930, 420, 110}, 96, true, Align::Right, "#ffffff"),
			element(ElementKind::Name, true, {1240, 880, 620, 50}, 34, false, Align::Right, "#e9eaf0"),
			element(ElementKind::Message, true, {60, 950, 1340, 90}, 52, true, Align::Left, "#ffffff"),
			element(ElementKind::Clock, false, {1660, 40, 220, 60}, 44, false, Align::Right, "#e9eaf0"),
		};
		return s;
	}
	// A stage timer for the speaker's monitor: the time large in the middle, the timer's name
	// above, the message below, the time of day in a corner.
	s.elements = {
		element(ElementKind::Time, true, {120, 250, 1680, 440}, 380, true, Align::Center, "#ffffff"),
		element(ElementKind::Name, true, {120, 110, 1680, 120}, 72, false, Align::Center, "#a0a3b4"),
		element(ElementKind::Message, true, {120, 760, 1680, 220}, 96, true, Align::Center, "#ffb020"),
		element(ElementKind::Clock, true, {1500, 30, 380, 80}, 52, false, Align::Right, "#a0a3b4"),
	};
	return s;
}

Style *Project::findStyle(const QString &id)
{
	for (auto &s : styles)
		if (s.id == id)
			return &s;
	return nullptr;
}

const Style *Project::findStyle(const QString &id) const
{
	for (const auto &s : styles)
		if (s.id == id)
			return &s;
	return nullptr;
}

const Style *Project::styleOf(const Timer &timer) const
{
	const Style *s = findStyle(timer.styleId);
	return s ? s : styles.isEmpty() ? nullptr : &styles.first();
}

bool Project::canTake() const
{
	const Timer *t = find(selectedId);
	if (!t)
		return false;
	const Style *style = styleOf(*t);
	return t->id != onAirId || (style ? style->id : QString()) != onAirStyleId;
}

bool Project::take(const Now &now)
{
	if (!canTake())
		return false;
	Timer *t = find(selectedId);
	onAirId = t->id;
	onAirStyleId = styleOf(*t) ? styleOf(*t)->id : QString();
	if (t->startOnTake && t->controllable() && !t->running)
		t->start(now);
	return true;
}

bool Project::clear()
{
	if (onAirId.isEmpty())
		return false;
	onAirId.clear();
	onAirStyleId.clear();
	return true;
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
		o["style"] = t.styleId;
		o["startOnTake"] = t.startOnTake;
		if (t.ratePercent != 100)
			o["rate"] = t.ratePercent;
		if (t.running) {
			// What it shows and has run now, and when: read back at its speed. startedAtWallMs, the
			// wall time it would have started at to show what it shows now, is for version 0.1.0.
			o["state"] = QStringLiteral("running");
			o["startedAtWallMs"] = double(now.wallMs - t.elapsedMs(now));
			o["elapsedMs"] = double(t.elapsedMs(now));
			o["realMs"] = double(t.realElapsedMs(now));
			o["savedAtWallMs"] = double(now.wallMs);
		} else if (t.elapsedBeforeMs != 0 || t.realBeforeMs != 0) {
			o["state"] = QStringLiteral("paused");
			o["elapsedMs"] = double(t.elapsedBeforeMs);
			o["realMs"] = double(t.realBeforeMs);
		} else {
			o["state"] = QStringLiteral("stopped");
		}
		list.append(o);
	}
	QJsonArray styleList;
	for (const auto &st : styles) {
		QJsonObject o;
		o["id"] = st.id;
		o["name"] = st.name;
		o["width"] = st.width;
		o["height"] = st.height;
		QJsonObject elements;
		for (const auto &e : st.elements)
			elements[QString::fromLatin1(elementKey(e.kind))] = elementToJson(e);
		o["elements"] = elements;
		styleList.append(o);
	}
	QJsonObject message;
	message["text"] = this->message.text;
	message["visible"] = this->message.visible;
	QJsonObject root;
	root["version"] = formatVersion;
	root["styles"] = styleList;
	root["timers"] = list;
	root["message"] = message;
	root["selected"] = selectedId;
	root["onAir"] = onAirId;
	root["onAirStyle"] = onAirStyleId;
	if (!transition.isEmpty())
		root["transition"] = transition;
	return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

Project Project::fromJson(const QByteArray &json, const Now &now)
{
	const QJsonDocument doc = QJsonDocument::fromJson(json);
	if (!doc.isObject())
		return defaults();
	const QJsonObject root = doc.object();
	Project project;
	for (const auto &value : root["styles"].toArray()) {
		const QJsonObject o = value.toObject();
		// Every element starts from the speaker preset, so a style always has all four.
		Style st = presetStyle(QStringLiteral("speaker"));
		st.id = o["id"].toString();
		if (st.id.isEmpty() || project.findStyle(st.id))
			st.id = newId();
		st.name = o["name"].toString(st.name);
		st.width = std::max(16, o["width"].toInt(st.width));
		st.height = std::max(16, o["height"].toInt(st.height));
		const QJsonObject elements = o["elements"].toObject();
		for (auto &e : st.elements)
			e = elementFromJson(elements[QString::fromLatin1(elementKey(e.kind))].toObject(), e);
		project.styles.append(st);
	}
	// A project without styles (version 1) gets the presets.
	if (project.styles.isEmpty())
		for (const auto &key : presetStyleKeys())
			project.styles.append(presetStyle(key));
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
		t.styleId = o["style"].toString();
		t.startOnTake = o["startOnTake"].toBool(true);
		if (!project.findStyle(t.styleId))
			t.styleId = project.styles.first().id;
		const QString state = o["state"].toString();
		if (t.controllable())
			t.ratePercent = std::clamp(o["rate"].toInt(100), Timer::minRatePercent, Timer::maxRatePercent);
		if (t.controllable() && state == QLatin1String("running")) {
			// Picked up where it is now: the time since it was saved, read on the wall clock, at its
			// speed. Saved by version 0.1.0: the time since it started.
			t.running = true;
			t.runStartSteadyMs = now.steadyMs;
			if (o.contains("savedAtWallMs")) {
				const qint64 since = std::max<qint64>(0, now.wallMs - qint64(o["savedAtWallMs"].toDouble()));
				t.elapsedBeforeMs = qint64(o["elapsedMs"].toDouble()) + since * t.ratePercent / 100;
				t.realBeforeMs = std::max<qint64>(0, qint64(o["realMs"].toDouble())) + since;
			} else {
				t.elapsedBeforeMs = std::max<qint64>(0, now.wallMs - qint64(o["startedAtWallMs"].toDouble()));
				t.realBeforeMs = t.elapsedBeforeMs;
			}
		} else if (t.controllable() && state == QLatin1String("paused")) {
			t.elapsedBeforeMs = qint64(o["elapsedMs"].toDouble());
			t.realBeforeMs = std::max<qint64>(0, qint64(o["realMs"].toDouble(double(t.elapsedBeforeMs))));
		}
		project.timers.append(t);
	}
	const QJsonObject message = root["message"].toObject();
	project.message.text = message["text"].toString();
	project.message.visible = message["visible"].toBool();
	project.selectedId = root["selected"].toString();
	project.onAirId = root["onAir"].toString();
	project.onAirStyleId = root["onAirStyle"].toString();
	project.transition = root["transition"].toString();
	// Only a project saved without timers at all (none yet) gets the default one: a list the
	// operator emptied stays empty.
	if (project.timers.isEmpty() && !root.contains("timers")) {
		Timer t = defaults().timers.first();
		t.styleId = project.styles.first().id;
		project.timers.append(t);
	}
	if (!project.find(project.selectedId))
		project.selectedId = project.timers.isEmpty() ? QString() : project.timers.first().id;
	// What was on air stays on air, unless its timer or its style is gone.
	if (!project.find(project.onAirId) || !project.findStyle(project.onAirStyleId))
		project.clear();
	return project;
}

Project Project::defaults()
{
	Project project;
	for (const auto &key : presetStyleKeys())
		project.styles.append(presetStyle(key));
	Timer t;
	t.id = newId();
	t.name = defaultTimerName();
	t.styleId = project.styles.first().id;
	project.timers.append(t);
	project.selectedId = t.id;
	return project;
}

} // namespace timemanager
