// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The channels on air, since 1.2.0: the Rundown's, always there, and one for every style that some
// TimeManager source asks for in its properties (timer-source.hpp). TAKE, Clear and the panel's
// transition reach every channel at once, so a timer goes on air in every style together.
//
// A channel for a style is made when a source asks for it and the style exists, and let go when no
// source asks for it any more or the style is deleted: the sources then draw the Rundown's. The
// sources' wishes are read on the UI thread, twice a second and at every change of the project.
// A channel made while a timer is on air shows it at once, without a transition.
#pragma once

#include "obs/channel-renderer.hpp"

#include <QHash>
#include <QObject>
#include <QTimer>

namespace timemanager {

class TimerController;

class ChannelHub : public QObject {
	Q_OBJECT

public:
	explicit ChannelHub(TimerController *controller, QObject *parent = nullptr);
	~ChannelHub() override;

	// As ChannelRenderer's, for every channel.
	void showOnAir(bool cut);
	void refresh();
	void reset();
	void shutdown();
	void followTransition();
	// The Rundown's channel: the panel's bar follows it.
	float progress() const;

Q_SIGNALS:
	void transitionStarted();

private:
	void sync();

	QPointer<TimerController> controller_;
	ChannelRenderer *main_ = nullptr;
	QHash<QString, ChannelRenderer *> styled_; // By style id.
	QTimer poll_;
	bool down_ = false;
};

} // namespace timemanager
