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

qint64 steadyToWallMs()
{
	static const qint64 offset = [] {
		const Now n = now();
		return n.wallMs - n.steadyMs;
	}();
	return offset;
}

void publish(const Project &project)
{
	std::lock_guard<std::mutex> lock(mutex);
	shown = project;
}

ElementView element(const QString &styleId, ElementKind kind, const QString &timerId, bool preview, const Now &now)
{
	std::lock_guard<std::mutex> lock(mutex);
	ElementView v;
	const Style *style = shown.findStyle(styleId);
	if (!style || int(kind) >= style->elements.size())
		return v;
	v.found = true;
	v.element = style->element(kind);
	v.styleWidth = style->width;
	v.styleHeight = style->height;
	const Timer *t = shown.find(timerId);
	switch (kind) {
	case ElementKind::Time:
		if (t) {
			v.text = t->display(now);
			v.phase = t->phase(now);
		}
		break;
	case ElementKind::Name:
		v.text = t ? t->name : QString();
		break;
	case ElementKind::Message:
		// Its scene item shows and hides it: the text stays while it fades out.
		v.text = shown.message.text;
		if (v.text.isEmpty() && preview)
			v.text = placeholder;
		break;
	case ElementKind::Clock:
		v.text = clockText(now, v.element.seconds);
		break;
	}
	return v;
}

QVector<StyleName> styles()
{
	std::lock_guard<std::mutex> lock(mutex);
	QVector<StyleName> out;
	out.reserve(shown.styles.size());
	for (const Style &style : shown.styles)
		out.push_back({style.id, style.name});
	return out;
}

void setMessagePlaceholder(const QString &text)
{
	std::lock_guard<std::mutex> lock(mutex);
	placeholder = text;
}

} // namespace timemanager::board
