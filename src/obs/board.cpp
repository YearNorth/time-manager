// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/board.hpp"

#include <QDateTime>

#include <chrono>
#include <mutex>

namespace timemanager::board {

namespace {
std::mutex mutex;
Project shown;
QString placeholder;

// The local offset changes twice a year: read once a minute, not at every frame of every source.
int utcOffsetS(qint64 wallMs)
{
	static std::mutex offsetMutex;
	static qint64 readAt = -1;
	static int offset = 0;
	std::lock_guard<std::mutex> lock(offsetMutex);
	if (readAt < 0 || wallMs - readAt > 60000 || wallMs < readAt) {
		offset = QDateTime::fromMSecsSinceEpoch(wallMs).offsetFromUtc();
		readAt = wallMs;
	}
	return offset;
}
} // namespace

Now now()
{
	Now n;
	n.steadyMs = std::chrono::duration_cast<std::chrono::milliseconds>(
			     std::chrono::steady_clock::now().time_since_epoch())
			     .count();
	n.wallMs = QDateTime::currentMSecsSinceEpoch();
	n.utcOffsetS = utcOffsetS(n.wallMs);
	return n;
}

void publish(const Project &project)
{
	std::lock_guard<std::mutex> lock(mutex);
	shown = project;
}

Frame frame(const Now &now, const QString &styleId, bool placeholders)
{
	std::lock_guard<std::mutex> lock(mutex);
	Frame f;
	const Timer *t = shown.find(shown.selectedId);
	const Style *style = !styleId.isEmpty() ? shown.findStyle(styleId) : t ? shown.styleOf(*t) : nullptr;
	if (!style)
		return f;
	f.hasStyle = true;
	f.style = *style;
	if (t) {
		f.texts[int(ElementKind::Time)] = t->display(now);
		f.texts[int(ElementKind::Name)] = t->name;
		f.phase = t->phase(now);
	}
	if (shown.message.visible)
		f.texts[int(ElementKind::Message)] = shown.message.text;
	else if (placeholders)
		f.texts[int(ElementKind::Message)] = placeholder;
	f.texts[int(ElementKind::Clock)] = clockText(now, style->element(ElementKind::Clock).seconds);
	return f;
}

void setMessagePlaceholder(const QString &text)
{
	std::lock_guard<std::mutex> lock(mutex);
	placeholder = text;
}

} // namespace timemanager::board
