// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/element-source.hpp"
#include "obs/board.hpp"

#include <obs-module.h>

#include <QByteArray>
#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QImage>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <mutex>

namespace timemanager::elementsource {

namespace {

QColor colorOf(const QString &text)
{
	const QColor c(text);
	return c.isValid() ? c : QColor(Qt::white); // A typo never hides the time.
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

// The text, drawn by Qt into an image and uploaded as a texture when the text, the colour or the
// font change (the time: once a second). On the graphics thread only.
struct Text {
	gs_texture_t *texture = nullptr;
	uint32_t width = 0;
	uint32_t height = 0;
	QByteArray drawn; // Text, colour and font of the texture, to tell when it must be redrawn.
	bool empty = true;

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


struct ElementSource {
	obs_source_t *source = nullptr;
	// What it shows: set at creation, never changed (another element is another source).
	QString styleId;
	ElementKind kind = ElementKind::Time;
	QString timerId;
	bool preview = false;
	// The box on the canvas and the text's alignment, from the last tick: read by get_width and
	// get_height on other threads.
	std::mutex mutex;
	uint32_t width = 0;
	uint32_t height = 0;
	Align align = Align::Center;
	Text text;
};

void *create(obs_data_t *settings, obs_source_t *source)
{
	auto *s = new ElementSource;
	s->source = source;
	s->styleId = QString::fromUtf8(obs_data_get_string(settings, "style"));
	s->kind = ElementKind(std::clamp(int(obs_data_get_int(settings, "kind")), 0, elementKinds - 1));
	s->timerId = QString::fromUtf8(obs_data_get_string(settings, "timer"));
	s->preview = obs_data_get_bool(settings, "preview");
	return s;
}

void destroy(void *data)
{
	delete static_cast<ElementSource *>(data);
}

void tick(void *data, float)
{
	auto *s = static_cast<ElementSource *>(data);
	// Only while it is shown: the scene that left, the other styles' scenes not on air, a timer
	// prepared but not shown do no work. Measured: a 300 px time costs ~0.6 ms to draw (1.5 ms at
	// 600 px, a 4K canvas), and every element changed in the same frame at each new second. Shown
	// again, it is brought up to date here, in the tick before the frame is drawn.
	if (!obs_source_showing(s->source))
		return;
	const auto v = board::element(s->styleId, s->kind, s->timerId, s->preview, board::now());
	obs_video_info video{};
	if (!v.found || !obs_get_video_info(&video) || v.styleWidth <= 0 || v.styleHeight <= 0) {
		std::lock_guard<std::mutex> lock(s->mutex);
		s->width = s->height = 0;
		return;
	}
	// The style's pixels scaled to the canvas, the font with the height.
	const double sx = double(video.base_width) / v.styleWidth, sy = double(video.base_height) / v.styleHeight;
	const Element &e = v.element;
	{
		std::lock_guard<std::mutex> lock(s->mutex);
		s->width = uint32_t(std::max(1L, std::lround(e.rect.width() * sx)));
		s->height = uint32_t(std::max(1L, std::lround(e.rect.height() * sy)));
		s->align = e.align;
	}
	const QColor color = s->kind == ElementKind::Time ? phaseColor(e, v.phase) : colorOf(e.color);
	s->text.show(v.text, color, e, std::max(1, int(e.size * sy + 0.5)));
}

uint32_t width(void *data)
{
	auto *s = static_cast<ElementSource *>(data);
	std::lock_guard<std::mutex> lock(s->mutex);
	return s->width;
}

uint32_t height(void *data)
{
	auto *s = static_cast<ElementSource *>(data);
	std::lock_guard<std::mutex> lock(s->mutex);
	return s->height;
}

void render(void *data, gs_effect_t *)
{
	auto *s = static_cast<ElementSource *>(data);
	const Text &t = s->text;
	double bw, bh;
	Align align;
	{
		std::lock_guard<std::mutex> lock(s->mutex);
		bw = s->width;
		bh = s->height;
		align = s->align;
	}
	if (!t.texture || t.empty || bw <= 0 || bh <= 0)
		return;
	const double w = t.width, h = t.height;
	// Shrunk to fit the box, never enlarged; centred vertically, aligned horizontally.
	const double fit = std::min({1.0, bw / w, bh / h});
	const double dw = w * fit, dh = h * fit;
	const double x = align == Align::Left ? 0.0 : align == Align::Right ? bw - dw : (bw - dw) / 2.0;
	const double y = (bh - dh) / 2.0;
	gs_matrix_push();
	gs_matrix_translate3f(float(x), float(y), 0.0f);
	// The default effect, as image sources: obs_source_draw() needs an active one.
	gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	while (gs_effect_loop(effect, "Draw"))
		obs_source_draw(t.texture, 0, 0, uint32_t(std::lround(dw)), uint32_t(std::lround(dh)), false);
	gs_matrix_pop();
}

} // namespace

void registerSource()
{
	obs_source_info info{};
	info.id = id;
	info.type = OBS_SOURCE_TYPE_INPUT;
	// Made by TimeManager only, never from OBS's list.
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_CAP_DISABLED;
	info.get_name = [](void *) { return obs_module_text("Source.Element"); };
	info.create = create;
	info.destroy = destroy;
	info.video_tick = tick;
	info.get_width = width;
	info.get_height = height;
	info.video_render = render;
	obs_register_source(&info);
}

obs_source_t *create(const QString &styleId, ElementKind kind, const QString &timerId, bool preview)
{
	static const char *names[elementKinds] = {"time", "name", "message", "clock"};
	obs_data_t *settings = obs_data_create();
	obs_data_set_string(settings, "style", styleId.toUtf8().constData());
	obs_data_set_int(settings, "kind", int(kind));
	obs_data_set_string(settings, "timer", timerId.toUtf8().constData());
	obs_data_set_bool(settings, "preview", preview);
	// The name tells FlyingLayers which layers are the same, and the log which one is which.
	const QString name = QStringLiteral("TimeManager %1 · %2 · %3")
				     .arg(QString::fromLatin1(names[int(kind)]), styleId.left(8),
					  timerId.isEmpty() ? QStringLiteral("all") : timerId.left(8));
	obs_source_t *source = obs_source_create_private(id, name.toUtf8().constData(), settings);
	obs_data_release(settings);
	return source;
}

} // namespace timemanager::elementsource
