// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#pragma once

#include <QPointer>
#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace timemanager {

class StyleEditor;
class TimerController;

// The panel, with EasyMatrix's look: the timers (a green dot when running, orange when paused,
// the time in its colour; dragged to reorder, double click to edit), the selected timer in large,
// its commands (reset, -1 min, +1 min, start/pause), and the message to the speaker with its
// Show button, red while the message is on screen.
class TimerDock : public QWidget {
	Q_OBJECT

public:
	explicit TimerDock(TimerController *controller, QWidget *parent = nullptr);
	// OBS is closing: the editor and its preview go at once, before libobs.
	void shutdown();

private:
	void refresh();
	void tick();
	void rebuildList();
	void showMenu(const QPoint &at);
	void showAbout();
	void addTimer();
	void editTimer(const QString &id);
	void removeTimer(const QString &id);
	void showEditor();

	QPointer<TimerController> controller_;
	QPointer<StyleEditor> editor_;
	QListWidget *list_ = nullptr;
	QLabel *name_ = nullptr;
	QLabel *time_ = nullptr;
	QPushButton *edit_ = nullptr;
	QPushButton *remove_ = nullptr;
	QPushButton *reset_ = nullptr;
	QPushButton *minus_ = nullptr;
	QPushButton *plus_ = nullptr;
	QPushButton *start_ = nullptr;
	QLineEdit *message_ = nullptr;
	QPushButton *showMessage_ = nullptr;
	QByteArray shownList_; // Ids and names the list shows, to rebuild it only when they change.
};

} // namespace timemanager
