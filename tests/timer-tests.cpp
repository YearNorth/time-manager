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
	check(parseDuration(QStringLiteral("5")) == 300000 && parseDuration(QStringLiteral("5:30")) == 330000 &&
		      parseDuration(QStringLiteral("1:05:00")) == 3900000 && parseDuration(QStringLiteral(" 90:00 ")) == 5400000,
	      "parse: minutes, mm:ss, h:mm:ss, minutes past 59");
	check(parseDuration(QStringLiteral("5:75")) < 0 && parseDuration(QStringLiteral("abc")) < 0 &&
		      parseDuration(QStringLiteral("24:00:00")) < 0 && parseDuration(QString()) < 0,
	      "parse: bad seconds, text, beyond 23:59:59, empty");
	check(parseTimeOfDay(QStringLiteral("14:30")) == QTime(14, 30) &&
		      parseTimeOfDay(QStringLiteral("9:05:10")) == QTime(9, 5, 10) && !parseTimeOfDay(QStringLiteral("25:00")).isValid(),
	      "parse: time of day");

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

	{
		const Project p = Project::defaults();
		check(p.styles.size() == 2 && p.timers[0].styleId == p.styles[0].id, "styles: presets, the first for the default timer");
		bool complete = true;
		for (const auto &st : p.styles)
			for (int k = 0; k < elementKinds; ++k)
				complete = complete && st.elements.size() == elementKinds && int(st.elements[k].kind) == k;
		check(complete, "styles: every preset has the four elements in order");
	}
	{
		// A style edited, saved and read back; a timer pointing to a missing style gets the first.
		Project p = Project::defaults();
		Style &st = p.styles[1];
		st.name = QStringLiteral("Mine");
		st.element(ElementKind::Message).rect = QRectF(10, 20, 300, 40);
		st.element(ElementKind::Message).align = Align::Left;
		st.element(ElementKind::Clock).visible = true;
		st.element(ElementKind::Clock).seconds = false;
		st.element(ElementKind::Time).warningColor = QStringLiteral("#123456");
		p.timers[0].styleId = st.id;
		const Project q = Project::fromJson(p.toJson(at(0)), at(0));
		const Style *r = q.findStyle(st.id);
		check(r && r->name == QStringLiteral("Mine") && q.timers[0].styleId == st.id, "styles json: name and timer's style");
		check(r && r->element(ElementKind::Message).rect == QRectF(10, 20, 300, 40) &&
			      r->element(ElementKind::Message).align == Align::Left,
		      "styles json: position and alignment");
		check(r && r->element(ElementKind::Clock).visible && !r->element(ElementKind::Clock).seconds &&
			      r->element(ElementKind::Time).warningColor == QStringLiteral("#123456"),
		      "styles json: visibility, seconds and colours");
		const Project v1 = Project::fromJson(R"({"version":1,"timers":[{"id":"a","style":"gone"}]})", at(0));
		check(v1.styles.size() == 2 && v1.timers[0].styleId == v1.styles[0].id,
		      "styles json: a version 1 project gets the presets");
		Timer t;
		t.styleId = QStringLiteral("gone");
		check(p.styleOf(t) == &p.styles[0], "styles: a missing style is the first");
	}
	{
		Project p = Project::defaults();
		Timer second = p.timers[0];
		second.id = QStringLiteral("second");
		second.startOnTake = false;
		p.timers.append(second);
		check(p.onAirId.isEmpty() && p.canTake(), "take: nothing on air, the selected timer is ready");
		check(p.take(at(1000)) && p.onAirId == p.timers[0].id && p.timers[0].running,
		      "take: on air, and started");
		check(!p.canTake() && !p.take(at(2000)), "take: the timer on air again does nothing");
		p.timers[0].styleId = p.styles[1].id;
		check(p.canTake(), "take: its style changed, TAKE puts it on air again");
		p.take(at(3000));
		check(p.onAirStyleId == p.styles[1].id && p.timers[0].running && p.timers[0].elapsedMs(at(3000)) == 2000,
		      "take: a running timer is not restarted");
		p.selectedId = QStringLiteral("second");
		check(p.take(at(4000)) && p.onAirId == QStringLiteral("second") && !p.find(QStringLiteral("second"))->running,
		      "take: without start on TAKE, the timer waits");
		const Project q = Project::fromJson(p.toJson(at(5000)), at(5000));
		check(q.onAirId == QStringLiteral("second") && q.onAirStyleId == p.onAirStyleId && !q.timers[1].startOnTake,
		      "take json: what is on air, start on TAKE");
		check(p.clear() && p.onAirId.isEmpty() && !p.clear(), "clear: nothing on air");
		p.timers.removeLast();
		p.selectedId = p.timers[0].id;
		p.take(at(6000));
		p.onAirId = QStringLiteral("gone");
		const Project r = Project::fromJson(p.toJson(at(7000)), at(7000));
		check(r.onAirId.isEmpty(), "take json: a timer on air that is gone is not on air");
	}
	{
		// Speed: 110% for 60 real seconds shows 66 s gone; a change of speed never makes the time
		// jump; the real time run is kept apart for the log.
		Timer t = countdown(600000);
		t.start(at(0));
		t.setRate(110, at(0));
		check(t.elapsedMs(at(60000)) == 66000 && t.display(at(60000)) == QStringLiteral("08:54"),
		      "speed: +10% for a minute shows 66 s gone");
		const qint64 before = t.elapsedMs(at(60000));
		t.setRate(90, at(60000));
		check(t.elapsedMs(at(60000)) == before, "speed: a change does not move what is shown");
		check(t.elapsedMs(at(70000)) == before + 9000, "speed: then runs at the new speed");
		check(t.realElapsedMs(at(70000)) == 70000, "speed: the real time run is kept");
		t.adjust(60000, at(70000));
		check(t.realElapsedMs(at(70000)) == 70000 && t.elapsedMs(at(70000)) == before + 9000 - 60000,
		      "speed: a minute added changes the time shown, not the real time");
		t.pause(at(80000));
		check(t.elapsedMs(at(999999)) == before + 18000 - 60000 && t.realElapsedMs(at(999999)) == 80000,
		      "speed: a pause holds both");
		t.setRate(500, at(80000));
		check(t.ratePercent == Timer::maxRatePercent, "speed: kept within the limits (up)");
		t.setRate(10, at(80000));
		check(t.ratePercent == Timer::minRatePercent, "speed: kept within the limits (down)");
		t.reset();
		check(t.ratePercent == 100 && t.realElapsedMs(at(0)) == 0, "speed: reset brings it back to normal");
		Timer clock;
		clock.kind = TimerKind::Clock;
		clock.setRate(120, at(0));
		check(clock.ratePercent == 100, "speed: the time of day never changes speed");
	}
	{
		// Speed saved and read back: a running sped-up timer picks up at its speed after a restart,
		// and a running timer saved by 0.1.0 (startedAtWallMs only) still reads.
		Project p = Project::defaults();
		p.timers[0].durationMs = 600000;
		p.timers[0].start(at(0));
		p.timers[0].setRate(120, at(0));
		const QByteArray json = p.toJson(at(50000)); // 60 s shown, 50 s real.
		// Restart 10 s later on the wall clock, with the steady clock from another value.
		const Project q = Project::fromJson(json, at(3, 10000));
		check(q.timers[0].running && q.timers[0].ratePercent == 120 && q.timers[0].elapsedMs(at(3, 10000)) == 72000,
		      "speed json: picks up at its speed");
		check(q.timers[0].realElapsedMs(at(3, 10000)) == 60000, "speed json: and the real time run");
		check(q.timers[0].elapsedMs(at(10003, 20000)) == 84000, "speed json: then runs at its speed");
		const QByteArray old = R"({"version":2,"timers":[{"id":"a","kind":"countdown","durationMs":300000,"state":"running","startedAtWallMs":1795787940000}]})";
		const Project r = Project::fromJson(old, at(0));
		check(r.timers[0].running && r.timers[0].ratePercent == 100 && r.timers[0].display(at(0)) == QStringLiteral("04:00"),
		      "speed json: a running timer saved by 0.1.0");
	}
	{
		// A list the operator emptied stays empty: nothing selected, nothing to TAKE. A collection
		// saved without timers at all (none yet) still gets the default one.
		Project p = Project::defaults();
		p.timers.clear();
		p.selectedId.clear();
		const Project q = Project::fromJson(p.toJson(at(0)), at(0));
		check(q.timers.isEmpty() && q.selectedId.isEmpty() && !q.canTake(), "empty list: stays empty");
		const Project r = Project::fromJson(R"({"version":2})", at(0));
		check(r.timers.size() == 1 && !r.selectedId.isEmpty(), "empty list: none saved yet, the default timer");
	}
	check(clockText(at(0, 5000), false) == QStringLiteral("14:00") && clockText(at(0, 5000), true) == QStringLiteral("14:00:05"),
	      "clock text");

	std::printf("%s: %d failure(s)\n", failures ? "FAILED" : "OK", failures);
	return failures ? 1 : 0;
}
