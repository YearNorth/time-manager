// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/element-scene.hpp"
#include "obs/element-source.hpp"

#include <QVector>

namespace timemanager::scenes {

namespace {
constexpr uint32_t messageFadeMs = 300; // As QuickOverlay's Continue.

// The style's pixels to the canvas's.
QPointF scaleOf(const Style &style)
{
	obs_video_info video{};
	if (!obs_get_video_info(&video) || style.width <= 0 || style.height <= 0)
		return {1.0, 1.0};
	return {double(video.base_width) / style.width, double(video.base_height) / style.height};
}

bool shared(ElementKind kind)
{
	return kind == ElementKind::Message || kind == ElementKind::Clock;
}
} // namespace

void clear(obs_scene_t *scene)
{
	QVector<obs_sceneitem_t *> items;
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			static_cast<QVector<obs_sceneitem_t *> *>(param)->append(item);
			return true;
		},
		&items);
	for (auto *item : items)
		obs_sceneitem_remove(item);
}

Built build(obs_scene_t *scene, SourceCache &cache, const Project &project, const QString &timerId,
	    const QString &styleId, bool preview)
{
	Built built;
	clear(scene);
	const Style *style = project.findStyle(styleId);
	if (!style)
		return built;
	built.timerId = timerId;
	built.styleId = styleId;
	for (int k = 0; k < elementKinds && k < style->elements.size(); ++k) {
		const auto kind = ElementKind(k);
		const QString owner = shared(kind) ? QString() : timerId;
		const QString key = styleId + '|' + QString::number(k) + '|' + owner + (preview ? "|p" : "");
		obs_source_t *source = cache.value(key);
		if (!source) {
			source = elementsource::create(styleId, kind, owner, preview);
			if (!source)
				continue;
			cache.insert(key, source);
		}
		built.keys.insert(key);
		obs_sceneitem_t *item = obs_scene_add(scene, source);
		if (!item)
			continue;
		obs_sceneitem_set_alignment(item, OBS_ALIGN_LEFT | OBS_ALIGN_TOP);
		if (kind == ElementKind::Message && !preview) {
			obs_source_t *fade = obs_source_create_private("fade_transition", nullptr, nullptr);
			for (bool show : {true, false}) {
				obs_sceneitem_set_transition(item, show, fade);
				obs_sceneitem_set_transition_duration(item, show, messageFadeMs);
			}
			obs_source_release(fade);
		}
		built.items[k] = item;
	}
	place(built, project, preview);
	return built;
}

void place(const Built &built, const Project &project, bool preview)
{
	const Style *style = project.findStyle(built.styleId);
	if (!style)
		return;
	const QPointF scale = scaleOf(*style);
	for (int k = 0; k < elementKinds && k < style->elements.size(); ++k) {
		obs_sceneitem_t *item = built.items[k];
		if (!item)
			continue;
		const Element &e = style->elements[k];
		vec2 pos;
		vec2_set(&pos, float(e.rect.x() * scale.x()), float(e.rect.y() * scale.y()));
		obs_sceneitem_set_pos(item, &pos);
		const bool message = ElementKind(k) == ElementKind::Message;
		const bool visible = e.visible && (!message || preview || project.message.visible);
		if (obs_sceneitem_visible(item) != visible)
			obs_sceneitem_set_visible(item, visible);
	}
}

void releaseUnused(SourceCache &cache, const QSet<QString> &keep)
{
	for (auto i = cache.begin(); i != cache.end();) {
		if (keep.contains(i.key())) {
			++i;
			continue;
		}
		obs_source_release(i.value());
		i = cache.erase(i);
	}
}

void releaseAll(SourceCache &cache)
{
	for (auto *source : cache)
		obs_source_release(source);
	cache.clear();
}

} // namespace timemanager::scenes
