// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "ui/style-preview.hpp"

#include <obs-module.h>

#include <QKeyEvent>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>

namespace timemanager {

namespace {
constexpr uint32_t ground = 0xFF5A5A5A;    // Mid grey: dark and light texts both show.
constexpr uint32_t outside = 0xFF231F1C;   // The panel's background, #1c1f23 in ABGR.
constexpr uint32_t selection = 0xFFE07F4C; // #4c7fe0, the panel's accent.
constexpr float handlePoints = 10.0f;

QRectF fitAspect(double width, double height, double aspect)
{
	if (width <= 0 || height <= 0 || aspect <= 0)
		return {};
	double w = width;
	double h = width / aspect;
	if (h > height) {
		h = height;
		w = height * aspect;
	}
	return {(width - w) / 2.0, (height - h) / 2.0, w, h};
}

void fillRect(float x, float y, float width, float height, uint32_t abgr)
{
	if (width <= 0 || height <= 0)
		return;
	gs_effect_t *solid = obs_get_base_effect(OBS_EFFECT_SOLID);
	gs_eparam_t *color = gs_effect_get_param_by_name(solid, "color");
	vec4 value;
	vec4_from_rgba(&value, abgr);
	gs_effect_set_vec4(color, &value);
	gs_matrix_push();
	gs_matrix_translate3f(x, y, 0.0f);
	while (gs_effect_loop(solid, "Solid"))
		gs_draw_sprite(nullptr, 0, uint32_t(width), uint32_t(height));
	gs_matrix_pop();
}

void frameRect(float x, float y, float w, float h, float line, uint32_t abgr)
{
	fillRect(x, y, w, line, abgr);
	fillRect(x, y + h - line, w, line, abgr);
	fillRect(x, y, line, h, abgr);
	fillRect(x + w - line, y, line, h, abgr);
}
} // namespace

StylePreview::StylePreview(QWidget *parent) : RenderSurface(parent)
{
	setFocusPolicy(Qt::ClickFocus);
	setMouseTracking(false);
	setMinimumSize(320, 180);
}

StylePreview::~StylePreview()
{
	shutdownDisplay(); // Before the members render() reads.
	std::lock_guard<std::mutex> lock(mutex_);
	obs_weak_source_release(source_);
	source_ = nullptr;
}

void StylePreview::setContent(obs_source_t *source, const Style &style)
{
	style_ = style;
	std::lock_guard<std::mutex> lock(mutex_);
	obs_weak_source_release(source_);
	source_ = source ? obs_source_get_weak_source(source) : nullptr;
	styleSize_ = QSizeF(std::max(1, style.width), std::max(1, style.height));
	selectedRect_ = rectOf(selected_);
}

void StylePreview::setSelected(int kind)
{
	selected_ = kind;
	std::lock_guard<std::mutex> lock(mutex_);
	selectedRect_ = rectOf(kind);
}

QRectF StylePreview::rectOf(int kind) const
{
	return kind >= 0 && kind < style_.elements.size() ? style_.elements[kind].rect : QRectF();
}

QRectF StylePreview::area() const
{
	return fitAspect(width(), height(), double(std::max(1, style_.width)) / std::max(1, style_.height));
}

QPointF StylePreview::toStyle(const QPointF &p) const
{
	const QRectF a = area();
	if (a.isEmpty())
		return {};
	return {(p.x() - a.x()) / a.width() * style_.width, (p.y() - a.y()) / a.height() * style_.height};
}

void StylePreview::render(uint32_t width, uint32_t height)
{
	obs_source_t *source = nullptr;
	QRectF selected;
	QSizeF size;
	{
		std::lock_guard<std::mutex> lock(mutex_);
		source = source_ ? obs_weak_source_get_source(source_) : nullptr;
		selected = selectedRect_;
		size = styleSize_;
	}
	fillRect(0, 0, float(width), float(height), outside);
	const QRectF a = fitAspect(width, height, size.width() / size.height());
	fillRect(float(a.x()), float(a.y()), float(a.width()), float(a.height()), ground);
	obs_video_info video{};
	if (source && obs_get_video_info(&video) && video.base_width && video.base_height) {
		// The source is canvas-sized; the style's pixels are scaled to it by the same factor.
		gs_viewport_push();
		gs_projection_push();
		gs_matrix_push();
		gs_matrix_identity();
		gs_set_viewport(int(a.x()), int(a.y()), std::max(1, int(a.width())), std::max(1, int(a.height())));
		gs_ortho(0.0f, float(video.base_width), 0.0f, float(video.base_height), -100.0f, 100.0f);
		obs_source_video_render(source);
		gs_matrix_pop();
		gs_projection_pop();
		gs_viewport_pop();
	}
	if (source)
		obs_source_release(source);
	if (!selected.isEmpty()) {
		const double k = a.width() / size.width();
		const float x = float(a.x() + selected.x() * k);
		const float y = float(a.y() + selected.y() * k);
		const float w = float(selected.width() * k);
		const float h = float(selected.height() * k);
		const float line = std::max(1.0f, float(devicePixelRatioF()));
		frameRect(x, y, w, h, line, selection);
		const float handle = handlePoints * float(devicePixelRatioF());
		fillRect(x + w - handle / 2, y + h - handle / 2, handle, handle, selection);
	}
}

void StylePreview::mousePressEvent(QMouseEvent *event)
{
	setFocus();
	const QPointF t = toStyle(event->position());
	const double k = area().width() / std::max(1, style_.width); // Points per style pixel.
	const double grab = (handlePoints / 2 + 4) / std::max(k, 0.0001);
	// The selected element's corner first, even where another element covers it.
	int hit = -1;
	const QRectF current = rectOf(selected_);
	if (!current.isEmpty() && std::abs(t.x() - current.right()) <= grab && std::abs(t.y() - current.bottom()) <= grab) {
		hit = selected_;
		drag_ = Drag::Resize;
	}
	if (hit < 0) {
		// The topmost shown element: the last drawn.
		for (int i = int(style_.elements.size()) - 1; i >= 0; --i)
			if (style_.elements[i].visible && style_.elements[i].rect.contains(t)) {
				hit = i;
				break;
			}
		drag_ = hit < 0 ? Drag::None : Drag::Move;
	}
	if (event->button() != Qt::LeftButton)
		drag_ = Drag::None;
	if (hit != selected_) {
		setSelected(hit);
		Q_EMIT elementSelected(hit);
	}
	dragStart_ = t;
	dragRect_ = rectOf(hit);
}

void StylePreview::mouseMoveEvent(QMouseEvent *event)
{
	if (drag_ == Drag::None || selected_ < 0)
		return;
	const QPointF d = toStyle(event->position()) - dragStart_;
	QRectF r = dragRect_;
	if (drag_ == Drag::Move)
		r.translate(std::round(d.x()), std::round(d.y()));
	else
		r.setSize(QSizeF(std::max(4.0, std::round(dragRect_.width() + d.x())),
				 std::max(4.0, std::round(dragRect_.height() + d.y()))));
	Q_EMIT elementMoved(selected_, r);
}

void StylePreview::mouseReleaseEvent(QMouseEvent *)
{
	drag_ = Drag::None;
}

void StylePreview::keyPressEvent(QKeyEvent *event)
{
	const int stepSize = event->modifiers() & Qt::ShiftModifier ? 10 : 1;
	QPointF d;
	switch (event->key()) {
	case Qt::Key_Left:
		d = {-double(stepSize), 0};
		break;
	case Qt::Key_Right:
		d = {double(stepSize), 0};
		break;
	case Qt::Key_Up:
		d = {0, -double(stepSize)};
		break;
	case Qt::Key_Down:
		d = {0, double(stepSize)};
		break;
	default:
		RenderSurface::keyPressEvent(event);
		return;
	}
	if (selected_ >= 0)
		Q_EMIT elementMoved(selected_, rectOf(selected_).translated(d));
}

} // namespace timemanager
