// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/timer-source.hpp"
#include "obs/board.hpp"

#include <obs-module.h>

#include <QByteArray>
#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QImage>
#include <QPainter>
#include <QString>

#include <algorithm>
#include <cmath>
#include <memory>
#include <mutex>

namespace timemanager::timersource {

namespace {

QColor colorOf(const QString &text)
{
	const QColor c(text);
	return c.isValid() ? c : QColor(Qt::white); // A typo never hides the time.
}

uint32_t canvasWidth()
{
	obs_video_info video{};
	return obs_get_video_info(&video) ? video.base_width : 0;
}

uint32_t canvasHeight()
{
	obs_video_info video{};
	return obs_get_video_info(&video) ? video.base_height : 0;
}

// One element's text, drawn by Qt into an image and uploaded as a texture when the text, the
// colour or the font change (the time: once a second). OBS's text sources are not used: on macOS
// the FreeType one loses glyphs at the sizes a stage timer needs (several hundred pixels), and
// with Qt the text looks the same on macOS and Windows. Used on the graphics thread only.
struct Text {
	gs_texture_t *texture = nullptr;
	uint32_t width = 0;
	uint32_t height = 0;
	QByteArray drawn; // Text, colour and font of the texture, to tell when it must be redrawn.
	bool empty = true;
	// Where it goes, in canvas pixels, and how it is aligned there.
	QRectF box;
	Align align = Align::Center;

	Text() = default;
	Text(const Text &) = delete;
	Text &operator=(const Text &) = delete;
	~Text()
	{
		if (!texture)
			return;
		obs_enter_graphics();
		gs_texture_destroy(texture);
		obs_leave_graphics();
	}

	void show(const QString &value, const QColor &color, const Element &e, int pixels)
	{
		const QByteArray key = value.toUtf8() + '\x1f' + color.name(QColor::HexArgb).toLatin1() + '\x1f' +
				       e.font.toUtf8() + '\x1f' + QByteArray::number(pixels) + (e.bold ? "b" : "r");
		if (key == drawn)
			return;
		drawn = key;
		empty = value.isEmpty();
		if (empty)
			return;
		QFont font(e.font);
		font.setPixelSize(std::max(1, pixels));
		font.setBold(e.bold);
		const QFontMetricsF metrics(font);
		// The advance of the whole string, plus a little room for glyphs that overhang it.
		const double pad = std::ceil(pixels * 0.06);
		const int w = std::max(1, int(std::ceil(metrics.horizontalAdvance(value) + 2 * pad)));
		const int h = std::max(1, int(std::ceil(metrics.height())));
		if (w > 16384 || h > 16384) {
			empty = true;
			return;
		}
		// Straight alpha in BGRA byte order (ARGB32 on a little-endian machine), as image sources.
		QImage image(w, h, QImage::Format_ARGB32);
		image.fill(Qt::transparent);
		QPainter painter(&image);
		painter.setRenderHint(QPainter::TextAntialiasing);
		painter.setRenderHint(QPainter::Antialiasing);
		painter.setFont(font);
		painter.setPen(color);
		painter.drawText(QPointF(pad, metrics.ascent()), value);
		painter.end();
		const uint8_t *bits = image.constBits();
		obs_enter_graphics();
		if (texture && (width != uint32_t(w) || height != uint32_t(h))) {
			gs_texture_destroy(texture);
			texture = nullptr;
		}
		if (texture)
			gs_texture_set_image(texture, bits, uint32_t(image.bytesPerLine()), false);
		else
			texture = gs_texture_create(uint32_t(w), uint32_t(h), GS_BGRA, 1, &bits, GS_DYNAMIC);
		obs_leave_graphics();
		width = uint32_t(w);
		height = uint32_t(h);
	}
};

struct TimerSource {
	Text texts[elementKinds];
	std::mutex mutex; // The preview's style id: set by update(), read at each tick.
	QString styleId;
	bool preview = false;
};

// Only the preview has settings: the style it shows.
void update(void *data, obs_data_t *settings)
{
	auto *s = static_cast<TimerSource *>(data);
	std::lock_guard<std::mutex> lock(s->mutex);
	s->styleId = QString::fromUtf8(obs_data_get_string(settings, "preview_style"));
	s->preview = !s->styleId.isEmpty();
}

void *create(obs_data_t *settings, obs_source_t *)
{
	auto *s = new TimerSource;
	update(s, settings);
	return s;
}

void destroy(void *data)
{
	delete static_cast<TimerSource *>(data);
}

QColor phaseColor(const Element &e, Phase phase)
{
	switch (phase) {
	case Phase::Warning:
		return colorOf(e.warningColor);
	case Phase::Danger:
		return colorOf(e.dangerColor);
	case Phase::Overtime:
		return colorOf(e.overtimeColor);
	case Phase::Normal:
		break;
	}
	return colorOf(e.color);
}

// On the graphics thread, as render(): the texts and their boxes need no lock between the two.
void tick(void *data, float)
{
	auto *s = static_cast<TimerSource *>(data);
	QString styleId;
	bool preview;
	{
		std::lock_guard<std::mutex> lock(s->mutex);
		styleId = s->styleId;
		preview = s->preview;
	}
	const auto f = board::frame(board::now(), styleId, preview);
	const double cw = canvasWidth(), ch = canvasHeight();
	for (int k = 0; k < elementKinds; ++k) {
		Text &t = s->texts[k];
		if (!f.hasStyle || k >= f.style.elements.size() || !f.style.elements[k].visible || cw <= 0 || ch <= 0) {
			t.box = QRectF();
			continue;
		}
		const Element &e = f.style.elements[k];
		// The style's pixels scaled to the canvas, the font with the height.
		const double sx = cw / f.style.width, sy = ch / f.style.height;
		t.box = QRectF(e.rect.x() * sx, e.rect.y() * sy, e.rect.width() * sx, e.rect.height() * sy);
		t.align = e.align;
		const QColor color = ElementKind(k) == ElementKind::Time ? phaseColor(e, f.phase) : colorOf(e.color);
		t.show(f.texts[k], color, e, std::max(1, int(e.size * sy + 0.5)));
	}
}

uint32_t width(void *)
{
	return canvasWidth();
}

uint32_t height(void *)
{
	return canvasHeight();
}

void render(void *data, gs_effect_t *)
{
	auto *s = static_cast<TimerSource *>(data);
	for (const auto &t : s->texts) {
		if (!t.texture || t.empty || t.box.isEmpty())
			continue;
		const double w = t.width, h = t.height;
		// Shrunk to fit its box, never enlarged; centred vertically, aligned horizontally.
		const double fit = std::min({1.0, t.box.width() / w, t.box.height() / h});
		const double dw = w * fit, dh = h * fit;
		const double x = t.align == Align::Left    ? t.box.x()
				 : t.align == Align::Right ? t.box.right() - dw
							   : t.box.x() + (t.box.width() - dw) / 2.0;
		const double y = t.box.y() + (t.box.height() - dh) / 2.0;
		gs_matrix_push();
		gs_matrix_translate3f(float(x), float(y), 0.0f);
		// The default effect, as image sources: obs_source_draw() needs an active one.
		gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
		while (gs_effect_loop(effect, "Draw"))
			obs_source_draw(t.texture, 0, 0, uint32_t(std::lround(dw)), uint32_t(std::lround(dh)), false);
		gs_matrix_pop();
	}
}

} // namespace

void registerSource()
{
	obs_source_info info{};
	info.id = id;
	info.type = OBS_SOURCE_TYPE_INPUT;
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW;
	info.get_name = [](void *) { return obs_module_text("Source.Timer"); };
	info.create = create;
	info.destroy = destroy;
	info.update = update;
	info.video_tick = tick;
	info.get_width = width;
	info.get_height = height;
	info.video_render = render;
	info.icon_type = OBS_ICON_TYPE_TEXT;
	obs_register_source(&info);
}

obs_source_t *createPreview(const QString &styleId)
{
	obs_data_t *settings = obs_data_create();
	obs_data_set_string(settings, "preview_style", styleId.toUtf8().constData());
	obs_source_t *source = obs_source_create_private(id, "TimeManager preview", settings);
	obs_data_release(settings);
	return source;
}

} // namespace timemanager::timersource
