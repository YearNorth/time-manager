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

TimerView timer(const QString &id, const Now &now)
{
	std::lock_guard<std::mutex> lock(mutex);
	TimerView view;
	const Timer *t = shown.find(id.isEmpty() ? shown.selectedId : id);
	if (!t)
		return view;
	view.found = true;
	view.text = t->display(now);
	view.phase = t->phase(now);
	return view;
}

Message message()
{
	std::lock_guard<std::mutex> lock(mutex);
	return shown.message;
}

QVector<QPair<QString, QString>> timers()
{
	std::lock_guard<std::mutex> lock(mutex);
	QVector<QPair<QString, QString>> list;
	for (const auto &t : shown.timers)
		list.append({t.id, t.name});
	return list;
}

} // namespace timemanager::board
