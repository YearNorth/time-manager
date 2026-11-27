// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// The style editor's preview, from QuickOverlay's template preview: the TimeManager source in the
// style being edited, drawn by OBS at the canvas's aspect on a grey ground so that transparency
// shows. Elements are selected with a click, moved by dragging, resized from the bottom right
// corner, and nudged with the arrows (Shift: 10 pixels).
#pragma once

#include "model/timer.hpp"
#include "surface/render-surface.hpp"

#include <obs.h>

#include <mutex>

namespace timemanager {

class StylePreview final : public RenderSurface {
	Q_OBJECT

public:
	explicit StylePreview(QWidget *parent = nullptr);
	~StylePreview() override;
	QSize sizeHint() const override { return {640, 360}; }

	// What to draw (held weakly: the editor owns the source) and the elements the mouse can reach.
	void setContent(obs_source_t *source, const Style &style);
	void setSelected(int kind); // -1: none.

Q_SIGNALS:
	void elementSelected(int kind); // -1: none.
	void elementMoved(int kind, const QRectF &rect);

protected:
	void render(uint32_t width, uint32_t height) override;
	void mousePressEvent(QMouseEvent *) override;
	void mouseMoveEvent(QMouseEvent *) override;
	void mouseReleaseEvent(QMouseEvent *) override;
	void keyPressEvent(QKeyEvent *) override;

private:
	QRectF area() const; // Where the canvas is, in widget points.
	QPointF toStyle(const QPointF &widgetPoint) const;
	QRectF rectOf(int kind) const;

	// Read by the render thread.
	std::mutex mutex_;
	obs_weak_source_t *source_ = nullptr;
	QRectF selectedRect_; // Style pixels.
	QSizeF styleSize_{1920, 1080};

	// UI thread only.
	Style style_;
	int selected_ = -1;
	enum class Drag { None, Move, Resize } drag_ = Drag::None;
	QPointF dragStart_;
	QRectF dragRect_;
};

} // namespace timemanager
