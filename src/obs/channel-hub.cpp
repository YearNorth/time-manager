// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/channel-hub.hpp"
#include "controller/timer-controller.hpp"
#include "obs/timer-source.hpp"

#include <obs-module.h>

namespace timemanager {

ChannelHub::ChannelHub(TimerController *controller, QObject *parent)
	: QObject(parent),
	  controller_(controller),
	  main_(new ChannelRenderer(controller, QString(), this))
{
	connect(main_, &ChannelRenderer::transitionStarted, this, &ChannelHub::transitionStarted);
	poll_.setInterval(500);
	connect(&poll_, &QTimer::timeout, this, &ChannelHub::sync);
	poll_.start();
}

ChannelHub::~ChannelHub()
{
	shutdown();
}

void ChannelHub::sync()
{
	if (down_ || !controller_)
		return;
	const Project &project = controller_->project();
	QSet<QString> wanted;
	for (const QString &style : timersource::wantedStyles())
		if (project.findStyle(style))
			wanted.insert(style);
	for (auto it = styled_.begin(); it != styled_.end();) {
		if (wanted.contains(it.key())) {
			++it;
			continue;
		}
		blog(LOG_INFO, "[time-manager] channel for style %s let go", it.key().toUtf8().constData());
		ChannelRenderer *channel = it.value();
		it = styled_.erase(it);
		channel->shutdown();
		delete channel;
	}
	for (const QString &style : wanted) {
		if (styled_.contains(style))
			continue;
		auto *channel = new ChannelRenderer(controller_, style, this);
		styled_.insert(style, channel);
		const Style *s = project.findStyle(style);
		blog(LOG_INFO, "[time-manager] channel for style %s", s ? s->name.toUtf8().constData() : "");
		if (!project.onAirId.isEmpty())
			channel->showOnAir(true); // Already on air: shown at once in this style.
	}
}

void ChannelHub::showOnAir(bool cut)
{
	sync();
	main_->showOnAir(cut);
	for (ChannelRenderer *channel : std::as_const(styled_))
		channel->showOnAir(cut);
}

void ChannelHub::refresh()
{
	sync();
	main_->refresh();
	for (ChannelRenderer *channel : std::as_const(styled_))
		channel->refresh();
}

void ChannelHub::reset()
{
	main_->reset();
	for (ChannelRenderer *channel : std::as_const(styled_))
		channel->reset();
}

void ChannelHub::shutdown()
{
	down_ = true;
	poll_.stop();
	for (ChannelRenderer *channel : std::as_const(styled_)) {
		channel->shutdown();
		delete channel;
	}
	styled_.clear();
	if (main_)
		main_->shutdown();
}

void ChannelHub::followTransition()
{
	main_->followTransition();
	for (ChannelRenderer *channel : std::as_const(styled_))
		channel->followTransition();
}

float ChannelHub::progress() const
{
	return main_->progress();
}

} // namespace timemanager
