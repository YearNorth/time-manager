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

ChannelRenderer::ChannelRenderer(TimerController *controller, const QString &styleKey, QObject *parent)
	: QObject(parent),
	  controller_(controller),
	  styleKey_(styleKey)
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
	// Shown for as long as the channel has it, and with it the scene it shows: its elements draw
	// only while shown. The sources that draw the channel show it too, but OBS asks them for it
	// only when they are shown, and the channel may have been made after.
	obs_source_inc_showing(transition_);
	timersource::setTransition(styleKey_, transition_);
	return true;
}

obs_source_t *ChannelRenderer::wantedOrigin() const
{
	const QString own = controller_ ? controller_->transition() : QString();
	if (!own.isEmpty()) {
		obs_frontend_source_list list = {};
		obs_frontend_get_transitions(&list);
		obs_source_t *found = nullptr;
		for (size_t i = 0; i < list.sources.num; ++i)
			if (!found && QString::fromUtf8(obs_source_get_name(list.sources.array[i])) == own)
				found = obs_source_get_ref(list.sources.array[i]);
		obs_frontend_source_list_free(&list);
		if (found)
			return found;
		// Deleted in OBS: the Program's meanwhile, the choice kept for when it is back.
	}
	return obs_frontend_get_current_transition();
}

obs_source_t *ChannelRenderer::makeTransition()
{
	unwatchOrigin();
	obs_source_t *t = nullptr;
	if (obs_source_t *user = wantedOrigin()) {
		t = obs_source_duplicate(user, transitionName, true);
		if (t == user) { // Not duplicable: it comes back as itself, and is OBS's own.
			obs_source_release(t);
			t = nullptr;
		}
		if (t) {
			origin_ = obs_source_get_weak_source(user);
			auto *signals = obs_source_get_signal_handler(user);
			signal_handler_connect(signals, "update", originUpdated, this);
			signal_handler_connect(signals, "rename", originRenamed, this);
			blog(LOG_INFO, "[time-manager] channel transition: %s: %s (%s)",
			     controller_ && !controller_->transition().isEmpty() ? "own" : "Follow Program",
			     obs_source_get_name(user), obs_source_get_id(user));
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
		auto *signals = obs_source_get_signal_handler(user);
		signal_handler_disconnect(signals, "update", originUpdated, this);
		signal_handler_disconnect(signals, "rename", originRenamed, this);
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

void ChannelRenderer::originRenamed(void *data, calldata_t *call)
{
	auto *self = static_cast<ChannelRenderer *>(data);
	const QString from = QString::fromUtf8(calldata_string(call, "prev_name"));
	const QString to = QString::fromUtf8(calldata_string(call, "new_name"));
	QMetaObject::invokeMethod(
		self,
		[self, from, to] {
			if (self->controller_ && self->controller_->transition() == from)
				self->controller_->setTransition(to);
		},
		Qt::QueuedConnection);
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
	// Still the same transition: the copy already follows its settings.
	if (obs_source_t *wanted = wantedOrigin()) {
		obs_weak_source_t *weak = obs_source_get_weak_source(wanted);
		const bool same = origin_ && weak == origin_;
		obs_weak_source_release(weak);
		obs_source_release(wanted);
		if (same)
			return;
	}
	obs_source_t *t = makeTransition();
	if (!t)
		return; // The old one stays.
	obs_video_info video{};
	if (obs_get_video_info(&video))
		obs_transition_set_size(t, video.base_width, video.base_height);
	obs_transition_set(t, destination_);
	obs_source_inc_showing(t);
	obs_source_t *old = transition_;
	transition_ = t;
	timersource::setTransition(styleKey_, transition_);
	obs_source_dec_showing(old);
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
		if (styleKey_.isEmpty())
			blog(LOG_INFO, "[time-manager] clear");
		return;
	}
	// The channel's own style while it exists; the one the timer went on air with otherwise.
	const QString style = !styleKey_.isEmpty() && project.findStyle(styleKey_) ? styleKey_ : project.onAirStyleId;
	Slot &free = destination_ == obs_scene_get_source(a_.scene) ? b_ : a_;
	free.built = scenes::build(free.scene, cache_, project, project.onAirId, style, false);
	scenes::releaseUnused(cache_, a_.built.keys + b_.built.keys);
	transitionTo(obs_scene_get_source(free.scene), cut);
	if (const Timer *t = project.find(project.onAirId); t && styleKey_.isEmpty())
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
	Q_EMIT transitionStarted();
}

float ChannelRenderer::progress() const
{
	return transitioning_ && transition_ ? qBound(0.0f, obs_transition_get_time(transition_), 1.0f) : -1.0f;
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
	timersource::setTransition(styleKey_, nullptr);
	unwatchOrigin();
	swapPending_ = false;
	if (transition_) {
		obs_source_dec_showing(transition_);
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
