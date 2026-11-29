// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/integration.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstdio>

using namespace timemanager;

namespace {
int failures = 0;
void check(bool ok, const char *what)
{
	std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	if (!ok)
		++failures;
}
} // namespace

int main()
{
	Project p = Project::defaults();
	Timer second = p.timers.first();
	second.id = QStringLiteral("timer-2");
	second.name = QStringLiteral("Q&A");
	second.kind = TimerKind::CountUp;
	second.styleId = p.styles[1].id;
	p.timers.append(second);
	p.selectedId = QStringLiteral("timer-2");
	p.onAirId = p.timers.first().id;
	p.timers.first().running = true;

	{
		const auto root = QJsonDocument::fromJson(integration::stateJson(p)).object();
		check(root.value("api").toInt() == integration::apiVersion && integration::apiVersion == 1,
		      "state: carries the interface version");
		check(root.value("ready").toString() == "timer-2" && root.value("onAir").toString() == p.timers.first().id,
		      "state: what is ready (selected) and what is on air, by id");
		const auto timers = root.value("timers").toArray();
		check(timers.size() == 2 && timers[0].toObject().value("id").toString() == p.timers.first().id &&
			      timers[1].toObject().value("id").toString() == "timer-2",
		      "state: every timer, in the panel's order, by its stable id");
		const auto q = timers[1].toObject();
		check(q.value("name").toString() == "Q&A" && q.value("kind").toString() == "countup" &&
			      q.value("style").toString() == p.styles[1].name && !q.value("running").toBool(),
		      "state: name, kind, style name, not running");
		check(timers[0].toObject().value("running").toBool(), "state: the timer that runs");
	}
	{
		Project q = Project::defaults();
		q.selectedId = QStringLiteral("gone");
		const auto root = QJsonDocument::fromJson(integration::stateJson(q)).object();
		check(root.value("ready").toString().isEmpty() && root.value("onAir").toString().isEmpty(),
		      "state: nothing ready when the selection is gone, nothing on air");
	}
	{
		// The TAKE's transition is saved with the collection; empty (Follow Program) is not written.
		Project q = Project::defaults();
		const Now now{0, 1795788000000LL, 0};
		check(!Project::fromJson(q.toJson(now), now).transition.size() && !q.toJson(now).contains("transition"),
		      "transition: Follow Program by default, not written");
		q.transition = QStringLiteral("Fade");
		check(Project::fromJson(q.toJson(now), now).transition == QStringLiteral("Fade"),
		      "transition: the panel's choice, by name");
	}
	std::printf("%s: %d failure(s)\n", failures ? "FAILED" : "OK", failures);
	return failures ? 1 : 0;
}
