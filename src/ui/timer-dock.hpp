// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#pragma once

#include <QPointer>
#include <QWidget>

class QTimer;

class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace timemanager {

class ChannelRenderer;
class StyleEditor;
class TakeBar;
class TimerTable;
class TimerController;

// The panel, with EasyMatrix's look and QuickOverlay's TAKE. At the top, on the left, the selected
// timer's reset, -1 min and +1 min, and the Push Message's bubble (red while the message is on
// air; it opens a small window with the text and OBS's eye); on the right information, Scaletta
// and style editor. The timers: a red dot on the one on air, an orange one on the one ready; a
// play or pause mark when it has run; the time in its colour; dragged to reorder, double click
// for its row in the Scaletta, right click for its commands. Last the suite's TAKE row, only for
// putting on air: the TAKE's transition (Follow Program or one of OBS's), TAKE, start/pause of
// the timer on air and Clear, one gap between them, and a thin bar following the transition.
class TimerDock : public QWidget {
	Q_OBJECT

public:
	explicit TimerDock(TimerController *controller, QWidget *parent = nullptr);
	// OBS is closing: the editor and its preview go at once, before libobs.
	void shutdown();
	// The channel's renderer: the transition bar follows it.
	void setRenderer(ChannelRenderer *renderer);
	// OBS's transitions or its chosen one changed: the transition list follows.
	void refreshTransition();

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
	TimerTable *showTable(); // The Scaletta, opened or brought to the front.

	QPointer<TimerController> controller_;
	QPointer<StyleEditor> editor_;
	QPointer<TimerTable> table_;
	QListWidget *list_ = nullptr;
	QPushButton *reset_ = nullptr;
	QPushButton *minus_ = nullptr;
	QPushButton *plus_ = nullptr;
	QPushButton *start_ = nullptr;
	QPushButton *take_ = nullptr;
	QPushButton *clear_ = nullptr;
	QComboBox *transition_ = nullptr; // Follow Program, or one of OBS's transitions.
	TakeBar *progress_ = nullptr;
	QTimer *progressTimer_ = nullptr;
	QPointer<ChannelRenderer> renderer_;
	QPushButton *messageButton_ = nullptr; // The bubble in the header.
	QFrame *messagePopup_ = nullptr;
	QLineEdit *message_ = nullptr;
	QPushButton *showMessage_ = nullptr;
	QByteArray shownList_; // Ids and names the list shows, to rebuild it only when they change.
};

} // namespace timemanager
