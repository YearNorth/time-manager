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
		// The time, for a remote panel: speed, limits and run, with the wall time the run started
		// at; the message; OBS's clock only when asked. The same state gives the same text.
		Project q = Project::defaults();
		Timer &t = q.timers.first();
		t.durationMs = 600000;
		t.start(Now{5000, 0, 0});
		t.setRate(110, Now{65000, 0, 0}); // 60 s at 100%: 60 s shown before this run.
		q.message = {QStringLiteral("Wrap up"), true};
		const qint64 offset = 1795788000000LL; // wall = steady + offset
		const auto root = QJsonDocument::fromJson(integration::stateJson(q, offset, offset + 70000)).object();
		const auto o = root.value("timers").toArray().first().toObject();
		check(o.value("rate").toInt() == 110 && o.value("durationMs").toDouble() == 600000 &&
			      o.value("elapsedMs").toDouble() == 60000 && o.value("runningSinceMs").toDouble() == double(offset + 65000),
		      "state: speed, duration, elapsed before the run and when the run started");
		check(o.value("overtime").toBool() && o.value("warningMs").toDouble() == double(t.warningMs) &&
			      o.contains("dangerMs"),
		      "state: over time and thresholds of a countdown");
		check(root.value("message").toObject().value("text").toString() == "Wrap up" &&
			      root.value("message").toObject().value("visible").toBool(),
		      "state: the message and whether it shows");
		check(root.value("nowMs").toDouble() == double(offset + 70000), "state: OBS's clock when asked");
		check(!QJsonDocument::fromJson(integration::stateJson(q, offset)).object().contains("nowMs") &&
			      integration::stateJson(q, offset) == integration::stateJson(q, offset),
		      "state: without the clock, the same state gives the same text");
		// What a client works out at OBS's 70 s: 60 s + 5 s at 110% = 65.5 s gone.
		const double shown = o.value("elapsedMs").toDouble() +
				     (root.value("nowMs").toDouble() - o.value("runningSinceMs").toDouble()) * 110 / 100;
		check(qint64(shown) == t.elapsedMs(Now{70000, 0, 0}), "state: the client's time is the panel's");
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
