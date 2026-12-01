// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Timers, the speaker message and their saved format. QtCore only, no OBS: tested on its own.
//
// Time comes from two clocks, always passed in (Now), never read here:
// - the steady (monotonic) clock runs countdowns and count-ups, so a change of the system time or
//   a slow frame never moves a running timer;
// - the wall clock gives the time of day (clock, "until 14:30") and lets a running timer survive a
//   restart: it is saved as the wall time it started at, and read back against the steady clock.
#pragma once

#include <QByteArray>
#include <QHash>
#include <QStringList>
#include <QRectF>
#include <QString>
#include <QTime>
#include <QVector>

namespace timemanager {

struct Now {
	qint64 steadyMs = 0; // Monotonic milliseconds.
	qint64 wallMs = 0;   // Milliseconds since the epoch, UTC.
	int utcOffsetS = 0;  // Local time minus UTC, for the time of day.
};

enum class TimerKind {
	Countdown, // From a duration down to zero, then over time.
	CountUp,   // From zero up.
	Target,    // Down to a time of day ("until 14:30"): always running.
	Clock,     // The time of day: always running.
};

enum class TimeFormat {
	Auto,                // 05:00, and 1:05:00 from one hour.
	MinutesSeconds,      // 65:00: minutes past 59.
	HoursMinutesSeconds, // 0:05:00 always.
};

// How a timer is doing, for its colour: before the warning, after it, in the last part, over time.
enum class Phase { Normal, Warning, Danger, Overtime };

struct Timer {
	QString id; // Stable: the saved selection and (later) other plugins refer to it.
	QString name;
	TimerKind kind = TimerKind::Countdown;
	qint64 durationMs = 5 * 60 * 1000;
	QTime target = QTime(12, 0);
	qint64 warningMs = 2 * 60 * 1000; // Remaining time that turns it amber; 0 = never.
	qint64 dangerMs = 30 * 1000;      // Remaining time that turns it red; 0 = only over time.
	bool overtime = true;             // After zero: count over time (-00:12), or stop at 00:00.
	TimeFormat format = TimeFormat::Auto;
	bool clockSeconds = true; // The clock with seconds (14:30:05) or without (14:30).
	QString styleId;          // How the TimeManager source shows it.
	bool startOnTake = true;  // TAKE starts it (countdown and stopwatch).

	// Run state: elapsed time before the current run, and the steady time the run started at.
	bool running = false;
	qint64 elapsedBeforeMs = 0;
	qint64 runStartSteadyMs = 0;
	// Speed, in percent of real time: what the timer shows runs this fast. The operator speeds a
	// talk up (110: a shown second lasts 0.91 s) to bring it back into its slot, or slows it down.
	// Countdown and stopwatch only; the time of day never changes speed. Back to 100 at reset.
	static constexpr int minRatePercent = 80;
	static constexpr int maxRatePercent = 125;
	static constexpr int rateStepPercent = 5;
	int ratePercent = 100;
	// The real time it has run, whatever its speed, for the log: a sped-up stopwatch no longer
	// measures the talk. Before the current run, as elapsedBeforeMs.
	qint64 realBeforeMs = 0;

	// Kinds driven by the time of day ignore start, pause and reset.
	bool controllable() const { return kind == TimerKind::Countdown || kind == TimerKind::CountUp; }
	// Countdown and target count towards a limit and change colour; the others do not.
	bool hasLimit() const { return kind == TimerKind::Countdown || kind == TimerKind::Target; }
	// What it shows as elapsed: real time run at its speed, plus the minutes added or taken.
	qint64 elapsedMs(const Now &now) const;
	// The real time it has run, at any speed and without the minutes added or taken.
	qint64 realElapsedMs(const Now &now) const;
	// Time left before zero (negative over time). Countdown and target only.
	qint64 remainingMs(const Now &now) const;
	// Has it been started since the last reset (running or paused)?
	bool started() const { return running || elapsedBeforeMs != 0; }
	Phase phase(const Now &now) const;
	// What the source and the panel show.
	QString display(const Now &now) const;

	void start(const Now &now);
	void pause(const Now &now);
	void toggle(const Now &now);
	void reset();
	// Adds time to what the timer shows: a countdown gets more time left, a count-up more elapsed.
	void adjust(qint64 deltaMs, const Now &now);
	// A new speed from now on, kept within the limits: what is shown does not jump.
	void setRate(int percent, const Now &now);
};

// "05:00", "1:02:03", "-00:12". Seconds rounded the way a stage timer counts: a countdown shows
// 05:00 until five minutes have fully gone, and reaches 00:00 exactly at zero.
QString formatDuration(qint64 ms, TimeFormat format, bool roundUp);
// A duration typed by hand: "5" (minutes), "5:30", "1:05:00". -1 when it is not one, or beyond
// 23:59:59.
qint64 parseDuration(const QString &text);
// A time of day typed by hand: "14:30" or "14:30:15". Invalid when it is not one.
QTime parseTimeOfDay(const QString &text);

// The time of day, "14:30:05" or "14:30".
QString clockText(const Now &now, bool seconds);

// What a style places on the source: the selected timer's time and name, the message to the
// speaker and the time of day. Every style has the four, each shown or not.
enum class ElementKind { Time, Name, Message, Clock };
constexpr int elementKinds = 4;
enum class Align { Left, Center, Right };

struct Element {
	ElementKind kind = ElementKind::Time;
	bool visible = true;
	QRectF rect; // In the style's pixels. The text is centred vertically and shrunk to fit.
	QString font = QStringLiteral("Arial");
	int size = 120; // Points at the style's size.
	bool bold = true;
	Align align = Align::Center;
	QString color = QStringLiteral("#ffffff");
	// The time only: its colour after the warning, near the end and over time.
	QString warningColor = QStringLiteral("#ffb020");
	QString dangerColor = QStringLiteral("#e0393a");
	QString overtimeColor = QStringLiteral("#e0393a");
	bool seconds = true; // The clock only.
};

// A layout of the source, chosen per timer, as QuickOverlay's styles per rundown row. Positions
// are in the style's pixels (1920 x 1080 by default) and scaled to the OBS canvas.
struct Style {
	QString id;
	QString name;
	int width = 1920;
	int height = 1080;
	QVector<Element> elements; // One per kind, in ElementKind order: also the drawing order.

	Element &element(ElementKind kind) { return elements[int(kind)]; }
	const Element &element(ElementKind kind) const { return elements[int(kind)]; }
};

// The preset styles: "speaker" (a stage timer on the whole screen) and "corner" (small, for the
// stream). Their names in OBS's language are set by the plugin at load.
QStringList presetStyleKeys();
void setPresetStyleNames(const QHash<QString, QString> &names);
Style presetStyle(const QString &key);

struct Message {
	QString text;
	bool visible = false;
};

struct Project {
	static constexpr int formatVersion = 2;
	QVector<Style> styles;
	QVector<Timer> timers;
	Message message;
	QString selectedId; // Ready: the next TAKE puts it on air.
	// On air: the timer the TimeManager source shows, and the style it was put on air with. Empty:
	// nothing on air.
	QString onAirId;
	QString onAirStyleId;
	// The TAKE's transition, as in EasyMatrix and QuickOverlay: one of OBS's transitions by name,
	// chosen in the panel; empty follows the Program's (the one chosen in OBS). The duration is
	// always OBS's.
	QString transition;

	Timer *find(const QString &id);
	const Timer *find(const QString &id) const;
	int indexOf(const QString &id) const;
	Style *findStyle(const QString &id);
	const Style *findStyle(const QString &id) const;
	// The style a timer uses: its own, or the first one if it is gone.
	const Style *styleOf(const Timer &timer) const;

	// TAKE puts the selected timer on air, or the timer on air again in a style changed since; it
	// starts the timer when it should (startOnTake, not running). False: nothing to do.
	bool canTake() const;
	bool take(const Now &now);
	// Nothing on air any more. False: nothing was.
	bool clear();

	// Saved with the scene collection. A running timer is saved as the wall time it started at.
	QByteArray toJson(const Now &now) const;
	// Empty or unreadable data gives the default project: one five-minute countdown, with the
	// preset styles.
	static Project fromJson(const QByteArray &json, const Now &now);
	static Project defaults();
};

QString newId();
// The name of the default timer, in OBS's language (set by the plugin at load).
void setDefaultTimerName(const QString &name);
QString defaultTimerName();

} // namespace timemanager
