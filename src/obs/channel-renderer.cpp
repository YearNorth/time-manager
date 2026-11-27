// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// From QuickOverlay's overlay-renderer.cpp: the same transition copy, end and following.
#include "obs/channel-renderer.hpp"
#include "controller/timer-controller.hpp"
#include "obs/timer-source.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

namespace timemanager {

namespace {
constexpr const char *transitionName = "TimeManager transition";
} // namespace

ChannelRenderer::ChannelRenderer(TimerController *controller, QObject *parent)
	: QObject(parent),
	  controller_(controller)
{
	// As EasyMatrix: a private transition never ends by itself (libobs waits for its audio, which
	// only OBS's mixer moves on), so its end is read from its time.
	settle_.setInterval(50);
	connect(&settle_, &QTimer::timeout, this, &ChannelRenderer::settle);
}

ChannelRenderer::~ChannelRenderer()
{
	shutdown();
}

bool ChannelRenderer::ensure()
{
	if (transition_)
		return true;
	transition_ = makeTransition();
	if (!transition_)
		return false;
	empty_ = obs_scene_create_private("TimeManager (empty)");
	a_.scene = obs_scene_create_private("TimeManager A");
	b_.scene = obs_scene_create_private("TimeManager B");
	obs_video_info video{};
	if (obs_get_video_info(&video))
		obs_transition_set_size(transition_, video.base_width, video.base_height);
	destination_ = obs_scene_get_source(empty_);
	obs_transition_set(transition_, destination_);
	timersource::setTransition(transition_);
	return true;
}

obs_source_t *ChannelRenderer::makeTransition()
{
	unwatchOrigin();
	obs_source_t *t = nullptr;
	if (obs_source_t *user = obs_frontend_get_current_transition()) {
		t = obs_source_duplicate(user, transitionName, true);
		if (t == user) { // Not duplicable: it comes back as itself, and is OBS's own.
			obs_source_release(t);
			t = nullptr;
		}
		if (t) {
			origin_ = obs_source_get_weak_source(user);
			signal_handler_connect(obs_source_get_signal_handler(user), "update", originUpdated, this);
			blog(LOG_INFO, "[time-manager] channel transition: OBS: %s (%s)", obs_source_get_name(user),
			     obs_source_get_id(user));
		}
		obs_source_release(user);
	}
	if (!t && obs_source_get_display_name("fade_transition")) {
		t = obs_source_create_private("fade_transition", transitionName, nullptr);
		blog(LOG_INFO, "[time-manager] channel transition: Fade");
	}
	if (t && obs_source_get_type(t) != OBS_SOURCE_TYPE_TRANSITION) {
		obs_source_release(t);
		t = nullptr;
	}
	if (!t)
		blog(LOG_WARNING, "[time-manager] no transition available");
	return t;
}

void ChannelRenderer::unwatchOrigin()
{
	if (!origin_)
		return;
	if (obs_source_t *user = obs_weak_source_get_source(origin_)) {
		signal_handler_disconnect(obs_source_get_signal_handler(user), "update", originUpdated, this);
		obs_source_release(user);
	}
	obs_weak_source_release(origin_);
	origin_ = nullptr;
}

void ChannelRenderer::originUpdated(void *data, calldata_t *)
{
	// Any thread: the copy takes the settings on the UI thread.
	auto *self = static_cast<ChannelRenderer *>(data);
	QMetaObject::invokeMethod(self, [self] { self->mirrorOrigin(); }, Qt::QueuedConnection);
}

void ChannelRenderer::mirrorOrigin()
{
	if (!transition_ || !origin_)
		return;
	obs_source_t *user = obs_weak_source_get_source(origin_);
	if (!user)
		return;
	// Exactly the user's settings, keys reset to default included: an update would only merge.
	obs_data_t *settings = obs_source_get_settings(user);
	obs_source_reset_settings(transition_, settings);
	obs_data_release(settings);
	obs_source_release(user);
}

void ChannelRenderer::followTransition()
{
	// Only once the channel exists; and not during a transition: at its end (settle).
	if (!transition_)
		return;
	if (transitioning_) {
		swapPending_ = true;
		return;
	}
	swapPending_ = false;
	obs_source_t *t = makeTransition();
	if (!t)
		return; // The old one stays.
	obs_video_info video{};
	if (obs_get_video_info(&video))
		obs_transition_set_size(t, video.base_width, video.base_height);
	obs_transition_set(t, destination_);
	obs_source_t *old = transition_;
	transition_ = t;
	timersource::setTransition(transition_);
	obs_transition_clear(old);
	obs_source_release(old);
}

void ChannelRenderer::showOnAir(bool cut)
{
	if (!controller_ || !ensure())
		return;
	// A TAKE during a transition: the last one ends at once (libobs would do the same), so the
	// scene that was leaving can be built again without being seen.
	finishTransition();
	const Project &project = controller_->project();
	if (project.onAirId.isEmpty()) {
		transitionTo(obs_scene_get_source(empty_), cut);
		blog(LOG_INFO, "[time-manager] clear");
		return;
	}
	Slot &free = destination_ == obs_scene_get_source(a_.scene) ? b_ : a_;
	free.built = scenes::build(free.scene, cache_, project, project.onAirId, project.onAirStyleId, false);
	scenes::releaseUnused(cache_, a_.built.keys + b_.built.keys);
	transitionTo(obs_scene_get_source(free.scene), cut);
	if (const Timer *t = project.find(project.onAirId))
		blog(LOG_INFO, "[time-manager] TAKE: %s", t->name.toUtf8().constData());
}

void ChannelRenderer::refresh()
{
	if (!controller_ || !transition_)
		return;
	for (const Slot *slot : {&a_, &b_})
		if (!slot->built.styleId.isEmpty())
			scenes::place(slot->built, controller_->project(), false);
}

void ChannelRenderer::transitionTo(obs_source_t *destination, bool cut)
{
	// OBS's transition duration, read at every TAKE, as EasyMatrix's TAKE does.
	const uint32_t ms = cut ? 0 : uint32_t(qMax(0, obs_frontend_get_transition_duration()));
	destination_ = destination;
	if (ms == 0 || !obs_transition_start(transition_, OBS_TRANSITION_MODE_AUTO, ms, destination)) {
		obs_transition_set(transition_, destination);
		transitioning_ = false;
		return;
	}
	transitioning_ = true;
	settle_.start();
}

void ChannelRenderer::finishTransition()
{
	if (!transitioning_)
		return;
	settle_.stop();
	obs_transition_set(transition_, destination_);
	transitioning_ = false;
}

void ChannelRenderer::settle()
{
	if (!transition_ || obs_transition_get_time(transition_) < 1.0f)
		return;
	settle_.stop();
	// The destination alone: the scene that left is free again, and not shown any more.
	obs_transition_set(transition_, destination_);
	transitioning_ = false;
	if (swapPending_)
		followTransition(); // OBS's transition changed during this one.
}

void ChannelRenderer::clearSlot(Slot &slot)
{
	if (slot.scene)
		scenes::clear(slot.scene);
	slot.built = {};
}

void ChannelRenderer::reset()
{
	settle_.stop();
	transitioning_ = false;
	if (!transition_)
		return;
	destination_ = obs_scene_get_source(empty_);
	obs_transition_set(transition_, destination_);
	clearSlot(a_);
	clearSlot(b_);
	scenes::releaseAll(cache_);
}

void ChannelRenderer::shutdown()
{
	settle_.stop();
	timersource::setTransition(nullptr);
	unwatchOrigin();
	swapPending_ = false;
	if (transition_) {
		obs_transition_clear(transition_);
		obs_source_release(transition_);
		transition_ = nullptr;
	}
	for (auto *slot : {&a_, &b_})
		if (slot->scene) {
			clearSlot(*slot);
			obs_scene_release(slot->scene);
			slot->scene = nullptr;
		}
	if (empty_) {
		obs_scene_release(empty_);
		empty_ = nullptr;
	}
	scenes::releaseAll(cache_);
	destination_ = nullptr;
	transitioning_ = false;
}

} // namespace timemanager
