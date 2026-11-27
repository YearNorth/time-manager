// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// A timer in a style as a private OBS scene of element sources, as QuickOverlay's layer scenes:
// used by the channel (scenes A and B) and by the style editor's preview, so the editor shows what
// TAKE puts on air.
//
// Element sources come from a cache keyed by what they show: the message and the clock are the same
// for every timer in a style, so between two timers they are the same source in A and B, and
// FlyingLayers keeps them still; time and name are the timer's own and change with it.
#pragma once

#include "model/timer.hpp"

#include <obs.h>

#include <QHash>
#include <QSet>
#include <QString>

namespace timemanager::scenes {

using SourceCache = QHash<QString, obs_source_t *>;

struct Built {
	obs_sceneitem_t *items[elementKinds] = {}; // By kind; the scene holds them.
	QSet<QString> keys;                         // The cached sources it uses.
	QString timerId;
	QString styleId;
};

// Empties `scene` and adds the elements of `styleId` for `timerId`, placed as in the style. The
// message fades in and out when it is shown or hidden (not in the preview, where it always shows).
Built build(obs_scene_t *scene, SourceCache &cache, const Project &project, const QString &timerId,
	    const QString &styleId, bool preview);
// Places the elements again from the style as it is now, and shows the ones it shows: the style
// editor's changes and the message's Show and Hide, live on air.
void place(const Built &built, const Project &project, bool preview);
void clear(obs_scene_t *scene);

// Lets go of the cached sources no scene uses any more (scenes keep their own references).
void releaseUnused(SourceCache &cache, const QSet<QString> &keep);
void releaseAll(SourceCache &cache);

} // namespace timemanager::scenes
