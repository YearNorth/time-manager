// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
#include "obs/remote.hpp"
#include "controller/timer-controller.hpp"
#include "model/integration.hpp"
#include "obs/board.hpp"

#include <obs-module.h>

#include <cassert>
#include <algorithm>
#include <cstring>
// The only file that includes it: it defines a static proc handler of its own.
#include <obs-websocket-api.h>

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QPointer>
#include <QThread>
#include <QTimer>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>

namespace timemanager::remote {

namespace {

constexpr const char *kVendor = "TimeManager";
// Longest wait for OBS's UI thread; then the answer is busy. Short enough for obs-websocket's
// pool to finish at OBS's exit, long enough for a TAKE while OBS loads a scene.
constexpr int kWaitMs = 2000;
// Events: at most one every so often, the last state of a burst of changes.
constexpr int kEventGapMs = 100;

QPointer<TimerController> target;
obs_websocket_vendor vendor = nullptr;
std::atomic<bool> closing{false};
QPointer<QTimer> eventTimer;
QElapsedTimer lastEvent;
QByteArray lastEventState; // Without OBS's clock: the same state is not sent twice.

// What a request answers: ok, the error code when not, and its own fields.
struct Reply {
	bool ok = true;
	const char *error = nullptr;
	QJsonObject data;
};

Reply fail(const char *error)
{
	Reply r;
	r.ok = false;
	r.error = error;
	return r;
}

// A request on its way to the UI thread. Shared, so a reply that comes after the wait has ended
// writes into memory still alive and nobody reads it.
struct Pending {
	std::mutex mutex;
	std::condition_variable done;
	bool finished = false;
	bool abandoned = false; // The wait ended first: the work must not run any more.
	Reply reply;
};

using Work = std::function<Reply(TimerController *)>;

// Runs work on the controller's thread and waits for it: never longer than kWaitMs, and not at
// all once OBS is closing.
Reply onTimersThread(Work work)
{
	if (closing)
		return fail("not-available");
	TimerController *controller = target;
	if (!controller)
		return fail("not-available");
	if (QThread::currentThread() == controller->thread())
		return work(controller);
	auto pending = std::make_shared<Pending>();
	QPointer<TimerController> guard = controller;
	const bool posted = QMetaObject::invokeMethod(
		controller,
		[pending, guard, work] {
			// The work runs holding the lock: the wait cannot end halfway through it.
			std::lock_guard<std::mutex> lock(pending->mutex);
			if (pending->abandoned)
				return; // Already answered busy or not-available: nothing may be done now.
			pending->reply = guard && !closing ? work(guard) : fail("not-available");
			pending->finished = true;
			pending->done.notify_all();
		},
		Qt::QueuedConnection);
	if (!posted)
		return fail("busy");
	std::unique_lock<std::mutex> lock(pending->mutex);
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(kWaitMs);
	// In short steps, so OBS closing ends the wait at once.
	while (!pending->finished && !closing && std::chrono::steady_clock::now() < deadline)
		pending->done.wait_for(lock, std::chrono::milliseconds(50));
	if (pending->finished)
		return pending->reply;
	// Under the lock, so the work has not started: it never will, as the answer says.
	pending->abandoned = true;
	return fail(closing ? "not-available" : "busy");
}

// ---- Reading a request's data (obs-websocket turns its JSON into obs_data) ----

bool has(obs_data_t *data, const char *name, obs_data_type type)
{
	obs_data_item_t *item = obs_data_item_byname(data, name);
	const bool found = item && obs_data_item_gettype(item) == type;
	obs_data_item_release(&item);
	return found;
}

QString idOf(obs_data_t *data)
{
	return has(data, "id", OBS_DATA_STRING) ? QString::fromUtf8(obs_data_get_string(data, "id")) : QString();
}

// ---- Answering ----

void answer(obs_data_t *response, const Reply &reply)
{
	if (!reply.data.isEmpty()) {
		const QByteArray json = QJsonDocument(reply.data).toJson(QJsonDocument::Compact);
		obs_data_t *fields = obs_data_create_from_json(json.constData());
		if (fields) {
			obs_data_apply(response, fields);
			obs_data_release(fields);
		}
	}
	obs_data_set_bool(response, "ok", reply.ok);
	if (!reply.ok)
		obs_data_set_string(response, "error", reply.error);
}

QJsonObject stateObject(const TimerController *c)
{
	const QByteArray json = integration::stateJson(c->project(), board::steadyToWallMs(), board::now().wallMs);
	return QJsonDocument::fromJson(json).object();
}

// A timer by id, for the requests on one timer: unknown-id, or not-available when it is a clock
// or "until a time of day" (no start, pause, reset, minutes or speed, as in the panel).
const Timer *controllable(TimerController *c, const QString &id, Reply &error)
{
	const Timer *t = c->project().find(id);
	if (!t) {
		error = fail("unknown-id");
		return nullptr;
	}
	if (!t->controllable()) {
		error = fail("not-available");
		return nullptr;
	}
	return t;
}

// ---- The requests ----

void getVersion(obs_data_t *, obs_data_t *response, void *)
{
	Reply r;
	r.data = QJsonObject{{"api", integration::apiVersion}, {"version", QStringLiteral(TIMEMANAGER_VERSION)}};
	answer(response, r);
}

void getState(obs_data_t *, obs_data_t *response, void *)
{
	answer(response, onTimersThread([](TimerController *c) {
		       Reply r;
		       r.data = stateObject(c);
		       return r;
	       }));
}

void prepare(obs_data_t *request, obs_data_t *response, void *)
{
	const QString id = idOf(request);
	if (id.isEmpty())
		return answer(response, fail("invalid-data"));
	answer(response, onTimersThread([id](TimerController *c) {
		       return c->prepareTimer(id) ? Reply() : fail("unknown-id");
	       }));
}

void take(obs_data_t *request, obs_data_t *response, void *)
{
	// With an id: that timer, as EasyMatrix's TAKE. Without: the panel's TAKE, the timer ready.
	const QString id = idOf(request);
	if (has(request, "id", OBS_DATA_STRING) && id.isEmpty())
		return answer(response, fail("invalid-data"));
	answer(response, onTimersThread([id](TimerController *c) {
		       if (!id.isEmpty())
			       return c->takeTimer(id) ? Reply() : fail("unknown-id");
		       const Project &p = c->project();
		       if (!p.find(p.selectedId))
			       return fail("not-available"); // Nothing ready.
		       c->take(); // On air already as it is: nothing to do, as the panel's TAKE.
		       return Reply();
	       }));
}

void clear(obs_data_t *, obs_data_t *response, void *)
{
	answer(response, onTimersThread([](TimerController *c) {
		       c->clear(); // Nothing on air: nothing to do.
		       return Reply();
	       }));
}

// Start and Pause are the panel's start/pause button on one timer; asking for what it already
// does is nothing to do.
void run(obs_data_t *request, obs_data_t *response, bool start)
{
	const QString id = idOf(request);
	if (id.isEmpty())
		return answer(response, fail("invalid-data"));
	answer(response, onTimersThread([id, start](TimerController *c) {
		       Reply error;
		       const Timer *t = controllable(c, id, error);
		       if (!t)
			       return error;
		       if (t->running != start)
			       c->toggle(id);
		       return Reply();
	       }));
}

void startRequest(obs_data_t *request, obs_data_t *response, void *)
{
	run(request, response, true);
}

void pauseRequest(obs_data_t *request, obs_data_t *response, void *)
{
	run(request, response, false);
}

void reset(obs_data_t *request, obs_data_t *response, void *)
{
	const QString id = idOf(request);
	if (id.isEmpty())
		return answer(response, fail("invalid-data"));
	answer(response, onTimersThread([id](TimerController *c) {
		       Reply error;
		       if (!controllable(c, id, error))
			       return error;
		       c->reset(id);
		       return Reply();
	       }));
}

void adjust(obs_data_t *request, obs_data_t *response, void *)
{
	// Milliseconds added to what the timer shows, as the panel's +1 and -1 (60000, -60000): a
	// countdown gets more time left, a stopwatch more time gone. Within a day either way.
	const QString id = idOf(request);
	const qint64 ms = obs_data_get_int(request, "ms");
	if (id.isEmpty() || !has(request, "ms", OBS_DATA_NUMBER) || ms == 0 || ms > 86400000LL || ms < -86400000LL)
		return answer(response, fail("invalid-data"));
	answer(response, onTimersThread([id, ms](TimerController *c) {
		       Reply error;
		       if (!controllable(c, id, error))
			       return error;
		       c->adjust(id, ms);
		       return Reply();
	       }));
}

void setRate(obs_data_t *request, obs_data_t *response, void *)
{
	// Percent of real time, within the panel's limits; any whole percent, not only its steps.
	const QString id = idOf(request);
	const long long rate = obs_data_get_int(request, "rate");
	if (id.isEmpty() || !has(request, "rate", OBS_DATA_NUMBER) || rate < Timer::minRatePercent ||
	    rate > Timer::maxRatePercent)
		return answer(response, fail("invalid-data"));
	answer(response, onTimersThread([id, rate](TimerController *c) {
		       Reply error;
		       if (!controllable(c, id, error))
			       return error;
		       c->setRate(id, int(rate));
		       return Reply();
	       }));
}

void setMessage(obs_data_t *request, obs_data_t *response, void *)
{
	// The panel's Push Message: the text, and whether it shows. Either or both; an empty text
	// does not show, as in the panel.
	const bool hasText = has(request, "text", OBS_DATA_STRING);
	const bool hasVisible = has(request, "visible", OBS_DATA_BOOLEAN);
	if (!hasText && !hasVisible)
		return answer(response, fail("invalid-data"));
	const QString text = QString::fromUtf8(obs_data_get_string(request, "text"));
	const bool visible = obs_data_get_bool(request, "visible");
	answer(response, onTimersThread([=](TimerController *c) {
		       const QString shown = hasText ? text : c->project().message.text;
		       if (hasVisible && visible && shown.trimmed().isEmpty())
			       return fail("not-available");
		       if (hasText)
			       c->setMessageText(text);
		       if (hasVisible)
			       c->setMessageVisible(visible);
		       return Reply();
	       }));
}

struct Request {
	const char *name;
	obs_websocket_request_callback_function callback;
};

const Request requests[] = {
	{"GetVersion", getVersion}, {"GetState", getState}, {"Prepare", prepare}, {"Take", take},
	{"Clear", clear},           {"Start", startRequest}, {"Pause", pauseRequest}, {"Reset", reset},
	{"Adjust", adjust},         {"SetRate", setRate},   {"SetMessage", setMessage},
};

// ---- The event ----

void sendEvent()
{
	if (closing || !vendor || !target)
		return;
	const QByteArray state = integration::stateJson(target->project(), board::steadyToWallMs());
	if (state == lastEventState)
		return;
	lastEventState = state;
	lastEvent.restart();
	const QByteArray json =
		integration::stateJson(target->project(), board::steadyToWallMs(), board::now().wallMs);
	obs_data_t *data = obs_data_create_from_json(json.constData());
	if (!data)
		return;
	obs_websocket_vendor_emit_event(vendor, "StateChanged", data);
	obs_data_release(data);
}

// A change: the event goes at once, or, after one sent less than kEventGapMs ago, with the
// state as it is at the end of the gap.
void scheduleEvent()
{
	if (closing || !vendor || !eventTimer || eventTimer->isActive())
		return;
	const qint64 since = lastEvent.isValid() ? lastEvent.elapsed() : kEventGapMs;
	eventTimer->start(int(std::max<qint64>(0, kEventGapMs - since)));
}

} // namespace

void install(TimerController *controller)
{
	target = controller;
	closing = false;
	eventTimer = new QTimer(controller);
	eventTimer->setSingleShot(true);
	QObject::connect(eventTimer, &QTimer::timeout, controller, &sendEvent);
	QObject::connect(controller, &TimerController::stateChanged, controller, &scheduleEvent);
}

void registerVendor()
{
	if (vendor || !target)
		return;
	const unsigned int api = obs_websocket_get_api_version();
	if (api == 0) {
		blog(LOG_INFO, "[time-manager] obs-websocket not available: no remote commands");
		return;
	}
	vendor = obs_websocket_register_vendor(kVendor);
	if (!vendor) {
		blog(LOG_WARNING, "[time-manager] obs-websocket did not register the vendor '%s'", kVendor);
		return;
	}
	int count = 0;
	for (const auto &r : requests)
		if (obs_websocket_vendor_register_request(vendor, r.name, r.callback, nullptr))
			++count;
		else
			blog(LOG_WARNING, "[time-manager] obs-websocket did not register the request '%s'", r.name);
	blog(LOG_INFO, "[time-manager] remote commands on obs-websocket (API %u): vendor '%s', %d requests", api,
	     kVendor, count);
}

void shutdown(bool unregister)
{
	closing = true;
	if (eventTimer)
		eventTimer->stop();
	if (vendor && unregister)
		for (const auto &r : requests)
			obs_websocket_vendor_unregister_request(vendor, r.name);
	// obs-websocket keeps the vendor itself (it has no call to remove it); nothing reaches it any more.
	if (unregister)
		vendor = nullptr;
	target = nullptr;
}

} // namespace timemanager::remote
