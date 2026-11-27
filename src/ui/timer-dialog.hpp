// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// A timer's definition: name, kind, style, duration or time of day, colour thresholds, over time
// and format. Only the rows of the chosen kind are shown.
#pragma once

#include "model/timer.hpp"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QFormLayout;
class QLineEdit;
class QTimeEdit;

namespace timemanager {

class TimerDialog : public QDialog {
	Q_OBJECT

public:
	TimerDialog(const Timer &timer, const QVector<Style> &styles, const QString &title, QWidget *parent = nullptr);
	Timer timer() const;

private:
	void showKindRows();

	Timer timer_;
	QFormLayout *form_ = nullptr;
	QLineEdit *name_ = nullptr;
	QComboBox *kind_ = nullptr;
	QComboBox *style_ = nullptr;
	QTimeEdit *duration_ = nullptr;
	QTimeEdit *target_ = nullptr;
	QTimeEdit *warning_ = nullptr;
	QTimeEdit *danger_ = nullptr;
	QCheckBox *overtime_ = nullptr;
	QCheckBox *startOnTake_ = nullptr;
	QComboBox *format_ = nullptr;
	QCheckBox *seconds_ = nullptr;
};

} // namespace timemanager
