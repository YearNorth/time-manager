// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/timer-dialog.hpp"
#include "ui/look.hpp"

#include <obs-module.h>

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace timemanager {

namespace {
QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

// Durations up to 23:59:59 are edited as a time: hours, minutes and seconds in one field.
QTimeEdit *durationEdit(qint64 ms, const QString &format)
{
	auto *edit = new QTimeEdit;
	edit->setDisplayFormat(format);
	edit->setTime(QTime(0, 0).addMSecs(int(qBound(qint64(0), ms, qint64(86399000)))));
	return edit;
}

qint64 msOf(const QTimeEdit *edit)
{
	return edit->time().msecsSinceStartOfDay();
}
} // namespace

TimerDialog::TimerDialog(const Timer &timer, const QVector<Style> &styles, const QString &title, QWidget *parent)
	: QDialog(parent), timer_(timer)
{
	setWindowTitle(title);
	setStyleSheet(look::styleSheet());
	auto *column = new QVBoxLayout(this);
	column->setContentsMargins(10, 10, 10, 10); // The suite's dialog: 10 px margins, 8 between blocks.
	column->setSpacing(8);
	form_ = new QFormLayout;
	form_->setHorizontalSpacing(8);
	form_->setVerticalSpacing(4);
	form_->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

	name_ = new QLineEdit(timer.name);
	kind_ = new QComboBox;
	kind_->addItem(text("Timer.Kind.Countdown"), int(TimerKind::Countdown));
	kind_->addItem(text("Timer.Kind.CountUp"), int(TimerKind::CountUp));
	kind_->addItem(text("Timer.Kind.Target"), int(TimerKind::Target));
	kind_->addItem(text("Timer.Kind.Clock"), int(TimerKind::Clock));
	kind_->setCurrentIndex(kind_->findData(int(timer.kind)));
	style_ = new QComboBox;
	style_->setToolTip(text("Timer.Style.Tip"));
	for (const auto &s : styles)
		style_->addItem(s.name, s.id);
	style_->setCurrentIndex(qMax(0, style_->findData(timer.styleId)));
	duration_ = durationEdit(timer.durationMs, QStringLiteral("HH:mm:ss"));
	target_ = new QTimeEdit(timer.target);
	target_->setDisplayFormat(QStringLiteral("HH:mm:ss"));
	warning_ = durationEdit(timer.warningMs, QStringLiteral("mm:ss"));
	warning_->setToolTip(text("Timer.Warning.Tip"));
	danger_ = durationEdit(timer.dangerMs, QStringLiteral("mm:ss"));
	danger_->setToolTip(text("Timer.Danger.Tip"));
	overtime_ = new QCheckBox(text("Timer.Overtime.Check"));
	overtime_->setChecked(timer.overtime);
	startOnTake_ = new QCheckBox(text("Timer.StartOnTake.Check"));
	startOnTake_->setChecked(timer.startOnTake);
	format_ = new QComboBox;
	format_->addItem(text("Timer.Format.Auto"), int(TimeFormat::Auto));
	format_->addItem(text("Timer.Format.MinutesSeconds"), int(TimeFormat::MinutesSeconds));
	format_->addItem(text("Timer.Format.HoursMinutesSeconds"), int(TimeFormat::HoursMinutesSeconds));
	format_->setCurrentIndex(format_->findData(int(timer.format)));
	seconds_ = new QCheckBox(text("Timer.Seconds.Check"));
	seconds_->setChecked(timer.clockSeconds);

	form_->addRow(text("Timer.Name"), name_);
	form_->addRow(text("Timer.Kind"), kind_);
	form_->addRow(text("Timer.Style"), style_);
	form_->addRow(text("Timer.Duration"), duration_);
	form_->addRow(text("Timer.Target"), target_);
	form_->addRow(text("Timer.Warning"), warning_);
	form_->addRow(text("Timer.Danger"), danger_);
	form_->addRow(text("Timer.Overtime"), overtime_);
	form_->addRow(text("Timer.StartOnTake"), startOnTake_);
	form_->addRow(text("Timer.Format"), format_);
	form_->addRow(text("Timer.Seconds"), seconds_);
	column->addLayout(form_);

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
	column->addWidget(buttons);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(kind_, &QComboBox::currentIndexChanged, this, &TimerDialog::showKindRows);
	showKindRows();
	name_->setFocus();
	name_->selectAll();
}

void TimerDialog::showKindRows()
{
	const auto kind = TimerKind(kind_->currentData().toInt());
	const bool limit = kind == TimerKind::Countdown || kind == TimerKind::Target;
	form_->setRowVisible(duration_, kind == TimerKind::Countdown);
	form_->setRowVisible(target_, kind == TimerKind::Target);
	form_->setRowVisible(warning_, limit);
	form_->setRowVisible(danger_, limit);
	form_->setRowVisible(overtime_, limit);
	form_->setRowVisible(startOnTake_, kind == TimerKind::Countdown || kind == TimerKind::CountUp);
	form_->setRowVisible(format_, kind != TimerKind::Clock);
	form_->setRowVisible(seconds_, kind == TimerKind::Clock);
	adjustSize();
}

Timer TimerDialog::timer() const
{
	Timer t = timer_;
	t.name = name_->text().trimmed().isEmpty() ? timer_.name : name_->text().trimmed();
	t.kind = TimerKind(kind_->currentData().toInt());
	t.styleId = style_->currentData().toString();
	t.durationMs = msOf(duration_);
	t.target = target_->time();
	t.warningMs = msOf(warning_);
	t.dangerMs = msOf(danger_);
	t.overtime = overtime_->isChecked();
	t.startOnTake = startOnTake_->isChecked();
	t.format = TimeFormat(format_->currentData().toInt());
	t.clockSeconds = seconds_->isChecked();
	return t;
}

} // namespace timemanager
