// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// Puts the timer on air, as QuickOverlay's channel. Everything here runs on the UI thread; the
// render thread only sees the transition, through the TimeManager source.
//
// The channel is three private scenes (A, B and an empty one) and a private transition. TAKE builds
// the free scene (element-scene.hpp) for the timer on air in its style and starts the transition to
// it; Clear starts it to the empty scene. The transition is, as in EasyMatrix and QuickOverlay, a
// private copy of one of the user's own, settings included, followed when its settings change: the
// one chosen in TimeManager's panel by name, or the Program's (chosen in OBS) with Follow Program
// or when the chosen one is gone. A Fade when it cannot be copied. OBS's duration, read at every
// TAKE. With FlyingLayers the message and the clock, the same source in A and B, stay still, and
// the rest enters and leaves with its effects.
//
// Since 1.2.0 there is one channel per style the TimeManager sources ask for (channel-hub.hpp): the
// Rundown's, with an empty style key, shows the timer in its own style; another shows it in the
// style of its key, whatever the timer's. All are moved by the same TAKE and Clear.
#pragma once

#include "obs/element-scene.hpp"

#include <obs.h>

#include <QObject>
#include <QPointer>
#include <QTimer>

namespace timemanager {

class TimerController;

class ChannelRenderer : public QObject {
	Q_OBJECT

public:
	ChannelRenderer(TimerController *controller, const QString &styleKey, QObject *parent = nullptr);
	const QString &styleKey() const { return styleKey_; }
	~ChannelRenderer() override;

	// What is on air changed: a transition to it, or with cut a change at once (a collection read).
	void showOnAir(bool cut);
	// The styles or the message changed: the elements on air are placed and shown again, live.
	void refresh();
	// A new scene collection: back to nothing on screen, the transition kept.
	void reset();
	// OBS is closing: every scene, source and the transition released, before libobs goes.
	void shutdown();
	// The panel's transition changed, or OBS's chosen one, or the list, or the collection: the
	// channel takes it, at once or at the end of the transition running. Nothing to do when it is
	// still the same transition.
	void followTransition();
	// How far the transition running is, 0 to 1; -1 when none runs. For the panel's bar.
	float progress() const;

Q_SIGNALS:
	void transitionStarted();

private:
	struct Slot {
		obs_scene_t *scene = nullptr;
		scenes::Built built;
	};

	bool ensure();
	// The user's transition the channel should copy now: the panel's by name, else the Program's.
	// A new reference, or null.
	obs_source_t *wantedOrigin() const;
	obs_source_t *makeTransition();
	void unwatchOrigin();
	void mirrorOrigin();
	static void originUpdated(void *data, calldata_t *call);
	// The panel's transition renamed in OBS: it stays the chosen one, under its new name.
	static void originRenamed(void *data, calldata_t *call);
	void transitionTo(obs_source_t *destination, bool cut);
	void finishTransition();
	void settle();
	void clearSlot(Slot &slot);

	QPointer<TimerController> controller_;
	QString styleKey_; // Empty: the Rundown's channel.
	obs_scene_t *empty_ = nullptr;
	Slot a_;
	Slot b_;
	obs_source_t *transition_ = nullptr;
	obs_source_t *destination_ = nullptr; // Where the transition is going; a scene of ours.
	bool transitioning_ = false;
	bool swapPending_ = false;
	obs_weak_source_t *origin_ = nullptr; // The user's transition the copy follows.
	QTimer settle_;
	scenes::SourceCache cache_; // Every element source, by what it shows: shared by A and B.
};

} // namespace timemanager
