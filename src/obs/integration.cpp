// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
// From QuickOverlay's obs/integration.cpp: the same calls, for timers.
#include "obs/integration.hpp"
#include "controller/timer-controller.hpp"
#include "model/integration.hpp"
#include "obs/board.hpp"

#include <obs.h>

#include <QMetaObject>
#include <QPointer>
#include <QThread>

namespace timemanager::integration {

namespace {

QPointer<TimerController> target;
QByteArray lastState; // The last state announced, so the signal goes only when it changed.
bool registered = false;

// The timers live on the Qt thread; a call may come from any thread, and waits for its answer.
template<class F> void onTimersThread(F &&f)
{
	TimerController *controller = target;
	if (!controller)
		return;
	if (QThread::currentThread() == controller->thread())
		f(controller);
	else
		QMetaObject::invokeMethod(
			controller, [controller, &f] { f(controller); }, Qt::BlockingQueuedConnection);
}

void apiCall(void *, calldata_t *call)
{
	calldata_set_int(call, "version", target ? apiVersion : 0);
}

void stateCall(void *, calldata_t *call)
{
	QByteArray json;
	onTimersThread([&json](TimerController *c) {
		json = stateJson(c->project(), board::steadyToWallMs(), board::now().wallMs);
	});
	calldata_set_string(call, "json", json.constData());
}

void prepareCall(void *, calldata_t *call)
{
	const QString id = QString::fromUtf8(calldata_string(call, "id"));
	bool ok = false;
	onTimersThread([&](TimerController *c) { ok = c->prepareTimer(id); });
	calldata_set_bool(call, "ok", ok);
}

void takeCall(void *, calldata_t *call)
{
	const QString id = QString::fromUtf8(calldata_string(call, "id"));
	bool ok = false;
	onTimersThread([&](TimerController *c) {
		if (!id.isEmpty()) {
			ok = c->takeTimer(id);
			return;
		}
		ok = c->canTake();
		c->take(); // As the panel's TAKE: the selected timer.
	});
	calldata_set_bool(call, "ok", ok);
}

void clearCall(void *, calldata_t *)
{
	onTimersThread([](TimerController *c) { c->clear(); });
}

void announce()
{
	if (!target)
		return;
	// Without OBS's clock: only a real change is announced.
	const QByteArray state = stateJson(target->project(), board::steadyToWallMs());
	if (state == lastState)
		return;
	lastState = state;
	calldata_t call = {};
	calldata_set_int(&call, "api", apiVersion);
	signal_handler_signal(obs_get_signal_handler(), "time_manager_changed", &call);
	calldata_free(&call);
}

} // namespace

void install(TimerController *controller)
{
	target = controller;
	lastState.clear();
	if (!registered) {
		proc_handler_t *procs = obs_get_proc_handler();
		proc_handler_add(procs, "void time_manager_api(out int version)", apiCall, nullptr);
		proc_handler_add(procs, "void time_manager_state(out string json)", stateCall, nullptr);
		proc_handler_add(procs, "void time_manager_prepare(in string id, out bool ok)", prepareCall, nullptr);
		proc_handler_add(procs, "void time_manager_take(in string id, out bool ok)", takeCall, nullptr);
		proc_handler_add(procs, "void time_manager_clear()", clearCall, nullptr);
		signal_handler_add(obs_get_signal_handler(), "void time_manager_changed(int api)");
		registered = true;
	}
	// Selection, TAKE, Clear, start and pause, edited timers: the others hear of it, once per change.
	QObject::connect(controller, &TimerController::stateChanged, controller, &announce);
}

void uninstall()
{
	target = nullptr;
	lastState.clear();
}

} // namespace timemanager::integration
