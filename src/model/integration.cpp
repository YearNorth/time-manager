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

QByteArray stateJson(const Project &project)
{
	QJsonArray timers;
	for (const auto &t : project.timers) {
		const Style *style = project.styleOf(t);
		timers.append(QJsonObject{{"id", t.id},
					  {"name", t.name},
					  {"kind", QString::fromLatin1(kindName(t.kind))},
					  {"style", style ? style->name : QString()},
					  {"running", t.running}});
	}
	const QJsonObject root{{"api", apiVersion},
			       {"ready", project.find(project.selectedId) ? project.selectedId : QString()},
			       {"onAir", project.onAirId},
			       {"timers", timers}};
	return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

} // namespace timemanager::integration
