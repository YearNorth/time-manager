// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "model/timer.hpp"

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

// 27 Nov 2026 14:00:00 UTC, with the steady clock at an unrelated value.
Now at(qint64 steadyMs, qint64 wallOffsetMs = 0, int utcOffsetS = 0)
{
	return Now{steadyMs, 1795788000000LL + wallOffsetMs, utcOffsetS};
}

Timer countdown(qint64 ms)
{
	Timer t;
	t.id = QStringLiteral("t");
	t.durationMs = ms;
	return t;
}
} // namespace

int main()
{
	// Formatting.
	check(formatDuration(300000, TimeFormat::Auto, true) == QStringLiteral("05:00"), "format: 05:00");
	check(formatDuration(299001, TimeFormat::Auto, true) == QStringLiteral("05:00"),
	      "format: a countdown shows 05:00 until five minutes have fully gone");
	check(formatDuration(299001, TimeFormat::Auto, false) == QStringLiteral("04:59"), "format: count-up floors");
	check(formatDuration(3723000, TimeFormat::Auto, true) == QStringLiteral("1:02:03"), "format: hours from one hour");
	check(formatDuration(3723000, TimeFormat::MinutesSeconds, true) == QStringLiteral("62:03"),
	      "format: minutes past 59");
	check(formatDuration(5000, TimeFormat::HoursMinutesSeconds, true) == QStringLiteral("0:00:05"),
	      "format: hours always");
	check(formatDuration(-12000, TimeFormat::Auto, false) == QStringLiteral("-00:12"), "format: over time");
	check(formatDuration(-400, TimeFormat::Auto, false) == QStringLiteral("00:00"), "format: never -00:00");

	{
		Timer t = countdown(300000);
		check(t.display(at(0)) == QStringLiteral("05:00") && t.phase(at(0)) == Phase::Normal,
		      "countdown: not started shows its duration, normal colour");
		t.start(at(1000));
		check(t.running && t.display(at(1500)) == QStringLiteral("05:00"), "countdown: 05:00 in the first second");
		check(t.display(at(2000)) == QStringLiteral("04:59"), "countdown: 04:59 after one second");
		t.pause(at(61000));
		check(!t.running && t.elapsedBeforeMs == 60000 && t.display(at(999999)) == QStringLiteral("04:00"),
		      "countdown: paused keeps its time");
		t.start(at(100000));
		check(t.display(at(160000)) == QStringLiteral("03:00"), "countdown: resumes from where it paused");
		check(t.phase(at(160000 + 61000)) == Phase::Warning, "countdown: amber from two minutes");
		check(t.phase(at(160000 + 151000)) == Phase::Danger, "countdown: red from thirty seconds");
		check(t.display(at(160000 + 180000)) == QStringLiteral("00:00") &&
			      t.phase(at(160000 + 180000)) == Phase::Overtime,
		      "countdown: 00:00 at zero, over time");
		check(t.display(at(160000 + 192000)) == QStringLiteral("-00:12"), "countdown: counts over time");
		t.overtime = false;
		check(t.display(at(160000 + 192000)) == QStringLiteral("00:00"), "countdown: or stops at 00:00");
		t.reset();
		check(!t.started() && t.display(at(0)) == QStringLiteral("05:00"), "countdown: reset");
	}
	{
		Timer t = countdown(300000);
		t.start(at(0));
		t.adjust(60000, at(30000));
		check(t.display(at(30000)) == QStringLiteral("05:30") && t.running, "adjust: +1 min while running");
		t.adjust(-120000, at(30000));
		check(t.display(at(30000)) == QStringLiteral("03:30"), "adjust: -2 min");
		Timer u = countdown(60000);
		u.adjust(60000, at(0));
		check(u.started() && u.display(at(5000)) == QStringLiteral("02:00") && !u.running,
		      "adjust: before the start, it changes the time it will start from");
	}
	{
		Timer t;
		t.kind = TimerKind::CountUp;
		t.start(at(0));
		check(t.display(at(65500)) == QStringLiteral("01:05") && t.phase(at(65500)) == Phase::Normal,
		      "count-up: counts, no colours");
		t.adjust(-600000, at(65500));
		check(t.display(at(65500)) == QStringLiteral("00:00"), "count-up: never below zero");
	}
	{
		Timer t;
		t.kind = TimerKind::Clock;
		check(t.display(at(0)) == QStringLiteral("14:00:00"), "clock: time of day (UTC)");
		check(t.display(at(0, 0, 3600)) == QStringLiteral("15:00:00"), "clock: local time");
		t.clockSeconds = false;
		check(t.display(at(0, 61000)) == QStringLiteral("14:01"), "clock: without seconds");
		t.start(at(0));
		check(!t.running, "clock: start does nothing");
	}
	{
		Timer t;
		t.kind = TimerKind::Target;
		t.target = QTime(14, 30);
		check(t.display(at(0)) == QStringLiteral("30:00") && t.phase(at(0)) == Phase::Normal,
		      "target: thirty minutes to 14:30");
		check(t.display(at(0, 31 * 60000)) == QStringLiteral("-01:00") && t.phase(at(0, 31 * 60000)) == Phase::Overtime,
		      "target: over time after 14:30");
		t.target = QTime(0, 15);
		check(t.remainingMs(at(0, 10 * 3600000LL + 5 * 60000)) == 10 * 60000,
		      "target: past midnight, the next occurrence");
	}
	{
		// Saved and read back: a running timer keeps running from the right time, even after a
		// restart where the steady clock starts again from another value.
		Project p = Project::defaults();
		p.timers[0].start(at(5000));
		Timer paused = countdown(600000);
		paused.id = QStringLiteral("paused");
		paused.name = QStringLiteral("Q&A");
		paused.start(at(0));
		paused.pause(at(90000));
		p.timers.append(paused);
		p.message = {QStringLiteral("Wrap up"), true};
		const QByteArray json = p.toJson(at(65000));
		const Project q = Project::fromJson(json, at(7, 60000)); // 60 s later on the wall clock.
		check(q.timers.size() == 2 && q.timers[0].id == p.timers[0].id && q.selectedId == p.selectedId,
		      "json: timers and selection");
		check(q.timers[0].running && q.timers[0].display(at(7, 60000)) == QStringLiteral("03:00"),
		      "json: a running timer picks up where it is now");
		check(q.timers[0].display(at(1007, 61000)) == QStringLiteral("02:59"),
		      "json: and runs on the steady clock");
		check(!q.timers[1].running && q.timers[1].elapsedBeforeMs == 90000 && q.timers[1].name == QStringLiteral("Q&A"),
		      "json: a paused timer stays paused");
		check(q.message.text == QStringLiteral("Wrap up") && q.message.visible, "json: message");
	}
	{
		const Project p = Project::fromJson("not json", at(0));
		check(p.timers.size() == 1 && p.selectedId == p.timers[0].id, "json: unreadable gives the default");
		const Project q = Project::fromJson(R"({"version":1,"timers":[{"id":"a"},{"id":"a"}]})", at(0));
		check(q.timers.size() == 2 && q.timers[0].id != q.timers[1].id, "json: duplicate ids are replaced");
	}

	std::printf("%s: %d failure(s)\n", failures ? "FAILED" : "OK", failures);
	return failures ? 1 : 0;
}
