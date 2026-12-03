// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/integration.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace timemanager::integration {

namespace {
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
} // namespace

QByteArray stateJson(const Project &project, qint64 steadyToWallMs, qint64 nowWallMs)
{
	QJsonArray timers;
	for (const auto &t : project.timers) {
		const Style *style = project.styleOf(t);
		QJsonObject o{{"id", t.id},
			      {"name", t.name},
			      {"kind", QString::fromLatin1(kindName(t.kind))},
			      {"style", style ? style->name : QString()},
			      {"running", t.running}};
		// The time, as the panel works it out: elapsed shown = elapsedMs, plus, while it runs,
		// the wall time since runningSinceMs at rate percent. A countdown shows durationMs minus
		// that; "until a time of day" counts to target; the clock is the time of day.
		switch (t.kind) {
		case TimerKind::Countdown:
			o.insert("durationMs", double(t.durationMs));
			o.insert("overtime", t.overtime);
			[[fallthrough]];
		case TimerKind::CountUp:
			o.insert("rate", t.ratePercent);
			o.insert("elapsedMs", double(t.elapsedBeforeMs));
			if (t.running)
				o.insert("runningSinceMs", double(t.runStartSteadyMs + steadyToWallMs));
			break;
		case TimerKind::Target:
			o.insert("target", t.target.toString(QStringLiteral("HH:mm:ss")));
			break;
		case TimerKind::Clock:
			break;
		}
		if (t.hasLimit()) {
			o.insert("warningMs", double(t.warningMs));
			o.insert("dangerMs", double(t.dangerMs));
		}
		timers.append(o);
	}
	QJsonObject root{{"api", apiVersion},
			 {"ready", project.find(project.selectedId) ? project.selectedId : QString()},
			 {"onAir", project.onAirId},
			 {"timers", timers},
			 {"message", QJsonObject{{"text", project.message.text}, {"visible", project.message.visible}}}};
	if (nowWallMs != 0)
		root.insert("nowMs", double(nowWallMs));
	return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

} // namespace timemanager::integration
