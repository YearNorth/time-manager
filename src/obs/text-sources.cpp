// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/text-sources.hpp"
#include "obs/board.hpp"

#include <obs-module.h>

#include <QByteArray>
#include <QString>

#include <algorithm>
#include <iterator>
#include <mutex>

namespace timemanager::textsources {

namespace {

// OBS colours are 0xAABBGGRR.
constexpr uint32_t white = 0xFFFFFFFF;
constexpr uint32_t amber = 0xFF20B0FF; // #ffb020, the YearNorth palette's amber.
constexpr uint32_t red = 0xFF3A39E0;   // #e0393a, the suite's on-air red.

const char *textSourceId()
{
#ifdef _WIN32
	static const char *ids[] = {"text_gdiplus_v3", "text_gdiplus_v2", "text_gdiplus"};
#else
	static const char *ids[] = {"text_ft2_source_v2", "text_ft2_source"};
#endif
	for (const auto *id : ids)
		if (obs_source_get_display_name(id))
			return id;
	return nullptr;
}

void setTextColor(obs_data_t *settings, uint32_t color)
{
#ifdef _WIN32
	// GDI+ takes the colour without alpha and the opacity apart, in percent.
	obs_data_set_int(settings, "color", color & 0xFFFFFF);
	obs_data_set_int(settings, "opacity", (long long)((color >> 24) * 100 / 255));
#else
	obs_data_set_int(settings, "color1", color);
	obs_data_set_int(settings, "color2", color);
#endif
}

void setDefaultFont(obs_data_t *settings, int size)
{
	obs_data_t *font = obs_data_create();
	obs_data_set_default_string(font, "face", "Arial");
	obs_data_set_default_string(font, "style", "Bold");
	obs_data_set_default_int(font, "size", size);
	obs_data_set_default_int(font, "flags", OBS_FONT_BOLD);
	obs_data_set_default_obj(settings, "font", font);
	obs_data_release(font);
}

// What both sources have: the private text source they draw, and what it was last given, so it is
// only updated when the text, the colour or the font change (a timer: once a second).
struct TextOutput {
	obs_source_t *self = nullptr;
	obs_source_t *text = nullptr;
	std::mutex mutex; // update() runs on the UI thread, tick on the graphics thread.
	obs_data_t *font = nullptr;
	bool fontChanged = true;
	QString shownText;
	uint32_t shownColor = 0;
	bool shownOnce = false;

	TextOutput(obs_source_t *source, const char *name) : self(source)
	{
		if (const char *id = textSourceId()) {
			obs_data_t *settings = obs_data_create();
			text = obs_source_create_private(id, name, settings);
			obs_data_release(settings);
		}
		if (!text)
			blog(LOG_ERROR, "[time-manager] no OBS text source available");
	}

	virtual ~TextOutput()
	{
		obs_data_release(font);
		obs_source_release(text);
	}

	void setFont(obs_data_t *settings)
	{
		std::lock_guard<std::mutex> lock(mutex);
		obs_data_release(font);
		font = obs_data_get_obj(settings, "font");
		fontChanged = true;
	}

	// On the graphics thread.
	void show(const QString &value, uint32_t color)
	{
		if (!text)
			return;
		obs_data_t *settings = nullptr;
		{
			std::lock_guard<std::mutex> lock(mutex);
			if (shownOnce && !fontChanged && value == shownText && color == shownColor)
				return;
			settings = obs_data_create();
			if (font)
				obs_data_set_obj(settings, "font", font);
			fontChanged = false;
		}
		shownOnce = true;
		shownText = value;
		shownColor = color;
		obs_data_set_string(settings, "text", value.toUtf8().constData());
		setTextColor(settings, color);
		obs_source_update(text, settings);
		obs_data_release(settings);
	}

	uint32_t width() const { return text ? obs_source_get_width(text) : 0; }
	uint32_t height() const { return text ? obs_source_get_height(text) : 0; }
	void render() const
	{
		if (text)
			obs_source_video_render(text);
	}
	void enumActive(obs_source_enum_proc_t callback, void *param) const
	{
		if (text)
			callback(self, text, param);
	}
};

const char *t(const char *key)
{
	return obs_module_text(key);
}

// --- Timer source -----------------------------------------------------------------------------

struct TimerSource : TextOutput {
	QString timerId; // Empty: the timer selected in the panel.
	uint32_t colors[4] = {white, amber, red, red};
	using TextOutput::TextOutput;
};

void timerUpdate(void *data, obs_data_t *settings)
{
	auto *s = static_cast<TimerSource *>(data);
	s->setFont(settings);
	std::lock_guard<std::mutex> lock(s->mutex);
	s->timerId = QString::fromUtf8(obs_data_get_string(settings, "timer_id"));
	s->colors[int(Phase::Normal)] = uint32_t(obs_data_get_int(settings, "color_normal"));
	s->colors[int(Phase::Warning)] = uint32_t(obs_data_get_int(settings, "color_warning"));
	s->colors[int(Phase::Danger)] = uint32_t(obs_data_get_int(settings, "color_danger"));
	s->colors[int(Phase::Overtime)] = uint32_t(obs_data_get_int(settings, "color_overtime"));
	s->fontChanged = true;
}

void *timerCreate(obs_data_t *settings, obs_source_t *source)
{
	auto *s = new TimerSource(source, "TimeManager timer text");
	timerUpdate(s, settings);
	return s;
}

void timerTick(void *data, float)
{
	auto *s = static_cast<TimerSource *>(data);
	QString id;
	uint32_t colors[4];
	{
		std::lock_guard<std::mutex> lock(s->mutex);
		id = s->timerId;
		std::copy(std::begin(s->colors), std::end(s->colors), colors);
	}
	// A timer that no longer exists shows nothing, so a removed timer never leaves a frozen time.
	const auto view = board::timer(id, board::now());
	s->show(view.found ? view.text : QString(), colors[int(view.phase)]);
}

void timerDefaults(obs_data_t *settings)
{
	setDefaultFont(settings, 144);
	obs_data_set_default_string(settings, "timer_id", "");
	obs_data_set_default_int(settings, "color_normal", white);
	obs_data_set_default_int(settings, "color_warning", amber);
	obs_data_set_default_int(settings, "color_danger", red);
	obs_data_set_default_int(settings, "color_overtime", red);
}

obs_properties_t *timerProperties(void *)
{
	obs_properties_t *props = obs_properties_create();
	obs_property_t *list = obs_properties_add_list(props, "timer_id", t("Source.Timer.Which"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(list, t("Source.Timer.Selected"), "");
	for (const auto &timer : board::timers())
		obs_property_list_add_string(list, timer.second.toUtf8().constData(), timer.first.toUtf8().constData());
	obs_properties_add_font(props, "font", t("Source.Font"));
	obs_properties_add_color_alpha(props, "color_normal", t("Source.Color.Normal"));
	obs_properties_add_color_alpha(props, "color_warning", t("Source.Color.Warning"));
	obs_properties_add_color_alpha(props, "color_danger", t("Source.Color.Danger"));
	obs_properties_add_color_alpha(props, "color_overtime", t("Source.Color.Overtime"));
	return props;
}

// --- Message source ---------------------------------------------------------------------------

struct MessageSource : TextOutput {
	uint32_t color = white;
	using TextOutput::TextOutput;
};

void messageUpdate(void *data, obs_data_t *settings)
{
	auto *s = static_cast<MessageSource *>(data);
	s->setFont(settings);
	std::lock_guard<std::mutex> lock(s->mutex);
	s->color = uint32_t(obs_data_get_int(settings, "color"));
}

void *messageCreate(obs_data_t *settings, obs_source_t *source)
{
	auto *s = new MessageSource(source, "TimeManager message text");
	messageUpdate(s, settings);
	return s;
}

void messageTick(void *data, float)
{
	auto *s = static_cast<MessageSource *>(data);
	uint32_t color;
	{
		std::lock_guard<std::mutex> lock(s->mutex);
		color = s->color;
	}
	const Message m = board::message();
	s->show(m.visible ? m.text : QString(), color);
}

void messageDefaults(obs_data_t *settings)
{
	setDefaultFont(settings, 72);
	obs_data_set_default_int(settings, "color", white);
}

obs_properties_t *messageProperties(void *)
{
	obs_properties_t *props = obs_properties_create();
	obs_properties_add_font(props, "font", t("Source.Font"));
	obs_properties_add_color_alpha(props, "color", t("Source.Color.Message"));
	return props;
}

// --- Shared callbacks -------------------------------------------------------------------------

void destroy(void *data)
{
	delete static_cast<TextOutput *>(data);
}
uint32_t width(void *data)
{
	return static_cast<TextOutput *>(data)->width();
}
uint32_t height(void *data)
{
	return static_cast<TextOutput *>(data)->height();
}
void render(void *data, gs_effect_t *)
{
	static_cast<TextOutput *>(data)->render();
}
// The text source is shown and active when ours is, as a source inside a nested scene.
void enumActive(void *data, obs_source_enum_proc_t callback, void *param)
{
	static_cast<TextOutput *>(data)->enumActive(callback, param);
}

obs_source_info baseInfo()
{
	obs_source_info info{};
	info.type = OBS_SOURCE_TYPE_INPUT;
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW;
	info.destroy = destroy;
	info.get_width = width;
	info.get_height = height;
	info.video_render = render;
	info.enum_active_sources = enumActive;
	info.icon_type = OBS_ICON_TYPE_TEXT;
	return info;
}

} // namespace

void registerSources()
{
	obs_source_info timer = baseInfo();
	timer.id = timerId;
	timer.get_name = [](void *) { return t("Source.Timer"); };
	timer.create = timerCreate;
	timer.update = timerUpdate;
	timer.video_tick = timerTick;
	timer.get_defaults = timerDefaults;
	timer.get_properties = timerProperties;
	obs_register_source(&timer);

	obs_source_info message = baseInfo();
	message.id = messageId;
	message.get_name = [](void *) { return t("Source.Message"); };
	message.create = messageCreate;
	message.update = messageUpdate;
	message.video_tick = messageTick;
	message.get_defaults = messageDefaults;
	message.get_properties = messageProperties;
	obs_register_source(&message);
}

} // namespace timemanager::textsources
