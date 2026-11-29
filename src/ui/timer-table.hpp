// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The Scaletta, as QuickOverlay's: the event's timers as a table, one row per talk. A box to select
// the row, then its name, kind, style, duration or end time, warning, end, over time, start on TAKE
// and format, all edited in place.
//
// Rows are selected with their box; the box in the column's title selects every row, or none when
// they all are. A value given to a selected row goes to every selected row (the name excepted).
// Rows are dragged by their number to reorder; cells a timer's kind does not use are greyed.
//
// The panel puts on air, the style editor decides how things look; this window decides what and
// in which order.
#pragma once

#include <QDialog>
#include <QPointer>
#include <QSet>

class QPushButton;
class QTableWidget;

namespace timemanager {

class TimerController;

class TimerTable final : public QDialog {
	Q_OBJECT

public:
	explicit TimerTable(TimerController *controller, QWidget *parent = nullptr);
	// Shows the row of this timer, current (the panel's double click).
	void focusTimer(const QString &timerId);

private:
	void rebuild();
	void refreshSelection();
	QString timerAt(int row) const;
	QStringList checkedTimers() const;
	QStringList targetsFor(const QString &timerId) const; // The selection when the row is in it.
	void addRow();
	void removeRows(const QStringList &ids);
	void showCellMenu(const QPoint &at);

	QPointer<TimerController> controller_;
	QTableWidget *table_ = nullptr;
	QPushButton *removeRows_ = nullptr;
	QSet<QString> checked_; // Selected timers, kept through rebuilds.
	QByteArray shown_;      // What the table shows: rebuilt only when the timers say otherwise.
	bool updating_ = false;
};

} // namespace timemanager
