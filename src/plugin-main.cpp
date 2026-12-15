/*
TimeManager
Copyright (C) 2026 YearNorth

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QMetaObject>
#include <QPointer>
#include <QTimer>

#include "controller/timer-controller.hpp"
#include "obs/board.hpp"
#include "obs/channel-hub.hpp"
#include "obs/element-source.hpp"
#include "obs/integration.hpp"
#include "obs/remote.hpp"
#include "obs/timer-source.hpp"
#include "ui/timer-dock.hpp"

OBS_DECLARE_MODULE()
// The locale functions are in obs/locale.cpp: the words are built into the plugin.

MODULE_EXPORT const char *obs_module_name(void)
{
	return "TimeManager";
}

MODULE_EXPORT const char *obs_module_description(void)
{
	return obs_module_text("TimeManager.Description");
}

namespace {

using timemanager::TimerController;

constexpr const char *kDockId = "yearnorth-timemanager-dock";
QPointer<TimerController> controller;
QPointer<timemanager::ChannelHub> renderer;
QPointer<timemanager::TimerDock> dock;
QPointer<QTimer> saveSoon;
bool registered = false;
// Key of the timers in the scene collection: they belong to the show.
constexpr const char *kConfigKey = "time-manager";
// Key of the hotkey bindings, saved with the collection like OBS's own frontend hotkeys.
constexpr const char *kHotkeysKey = "time-manager-hotkeys";

// The commands as OBS hotkeys: TAKE, Clear, and start/pause and speed on the timer on air as the TAKE row's;
// the others on the selected timer. Settings → Hotkeys, and Stream Deck through OBS.
struct Command {
	const char *name; // Stable: the saved bindings refer to it.
	const char *textKey;
	void (TimerController::*run)();
	obs_hotkey_id id = OBS_INVALID_HOTKEY_ID;
};
Command commands[] = {
	{"time_manager.take", "Hotkey.Take", &TimerController::take},
	{"time_manager.clear", "Hotkey.Clear", &TimerController::clear},
	{"time_manager.toggle", "Hotkey.Toggle", &TimerController::toggleOnAir},
	{"time_manager.reset", "Hotkey.Reset", &TimerController::resetSelected},
	{"time_manager.plus_minute", "Hotkey.PlusMinute", &TimerController::addMinuteSelected},
	{"time_manager.minus_minute", "Hotkey.MinusMinute", &TimerController::removeMinuteSelected},
	{"time_manager.next", "Hotkey.Next", &TimerController::selectNext},
	{"time_manager.previous", "Hotkey.Previous", &TimerController::selectPrevious},
	{"time_manager.message", "Hotkey.Message", &TimerController::toggleMessage},
	{"time_manager.faster", "Hotkey.Faster", &TimerController::fasterOnAir},
	{"time_manager.slower", "Hotkey.Slower", &TimerController::slowerOnAir},
	{"time_manager.normal_speed", "Hotkey.NormalSpeed", &TimerController::normalRateOnAir},
};

void on_hotkey(void *data, obs_hotkey_id, obs_hotkey_t *, bool pressed)
{
	if (!pressed || !controller)
		return;
	auto *command = static_cast<Command *>(data);
	// OBS calls hotkeys on its own thread: the timers live on the Qt thread.
	QMetaObject::invokeMethod(controller, [command] {
		if (controller)
			(controller->*(command->run))();
	});
}

void on_save_load(obs_data_t *data, bool saving, void *)
{
	if (!controller)
		return;
	const auto now = timemanager::board::now();
	if (saving) {
		obs_data_set_string(data, kConfigKey, controller->project().toJson(now).constData());
		obs_data_t *hotkeys = obs_data_create();
		for (const auto &c : commands) {
			obs_data_array_t *keys = obs_hotkey_save(c.id);
			obs_data_set_array(hotkeys, c.name, keys);
			obs_data_array_release(keys);
		}
		obs_data_set_obj(data, kHotkeysKey, hotkeys);
		obs_data_release(hotkeys);
		return;
	}
	// A collection without TimeManager gets one five-minute countdown. A timer running when the
	// collection was saved (or OBS stopped) is still running, at the right time.
	controller->loadProject(
		timemanager::Project::fromJson(QByteArray(obs_data_get_string(data, kConfigKey)), now));
	obs_data_t *hotkeys = obs_data_get_obj(data, kHotkeysKey);
	for (const auto &c : commands) {
		obs_data_array_t *keys = hotkeys ? obs_data_get_array(hotkeys, c.name) : nullptr;
		obs_hotkey_load(c.id, keys); // No array: the command has no keys in this collection.
		obs_data_array_release(keys);
	}
	obs_data_release(hotkeys);
}

void on_frontend_event(enum obs_frontend_event event, void *)
{
	// Scenes and sources of the outgoing collection are let go at CLEANUP, as QuickOverlay does; at
	// EXIT everything of ours is released before libobs checks that nothing is held.
	if (event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP) {
		if (renderer)
			renderer->reset();
		// The outgoing collection is saved already. Forget its timers and hotkeys: OBS does not
		// call the load for a new collection, and it saved the outgoing timers into it.
		if (controller)
			controller->forgetProject();
		for (const auto &c : commands)
			obs_hotkey_load(c.id, nullptr);
	}
	// As EasyMatrix's TAKE: the transition chosen in OBS.
	// The panel's transition, or the Program's (chosen in OBS) with Follow Program.
	const bool transitions = event == OBS_FRONTEND_EVENT_TRANSITION_CHANGED ||
				 event == OBS_FRONTEND_EVENT_TRANSITION_LIST_CHANGED ||
				 event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED ||
				 event == OBS_FRONTEND_EVENT_FINISHED_LOADING;
	if (renderer && transitions)
		renderer->followTransition();
	if (dock && transitions)
		dock->refreshTransition();
	if (event == OBS_FRONTEND_EVENT_EXIT) {
		// First: no remote request may reach the panel from now on, while obs-websocket is
		// still loaded (it goes at module unload, maybe before this plugin).
		timemanager::remote::shutdown(true);
		if (dock)
			dock->shutdown();
		if (renderer)
			renderer->shutdown();
		if (saveSoon)
			saveSoon->stop();
		obs_frontend_remove_save_callback(on_save_load, nullptr);
		obs_frontend_remove_event_callback(on_frontend_event, nullptr);
		registered = false;
	}
}

} // namespace

bool obs_module_load(void)
{
	timemanager::setDefaultTimerName(QString::fromUtf8(obs_module_text("Timer.DefaultName")));
	QHash<QString, QString> styleNames;
	for (const auto &key : timemanager::presetStyleKeys())
		styleNames.insert(key, QString::fromUtf8(obs_module_text((QByteArray("Style.Preset.") + key.toLatin1()).constData())));
	timemanager::setPresetStyleNames(styleNames);
	timemanager::board::setMessagePlaceholder(QString::fromUtf8(obs_module_text("Editor.Message.Sample")));
	timemanager::elementsource::registerSource();
	timemanager::timersource::registerSource();
	controller = new TimerController;
	renderer = new timemanager::ChannelHub(controller, controller);
	QObject::connect(controller, &TimerController::onAirChanged, renderer, &timemanager::ChannelHub::showOnAir);
	QObject::connect(controller, &TimerController::stateChanged, renderer, &timemanager::ChannelHub::refresh);
	QObject::connect(controller, &TimerController::transitionChosen, renderer,
			 &timemanager::ChannelHub::followTransition);
	dock = new timemanager::TimerDock(controller);
	dock->setRenderer(renderer);
	if (!obs_frontend_add_dock_by_id(kDockId, obs_module_text("TimeManager.DockTitle"), dock)) {
		blog(LOG_ERROR, "[time-manager] failed to register dock '%s'", kDockId);
		delete dock;
		delete controller;
		return false;
	}
	for (auto &c : commands)
		c.id = obs_hotkey_register_frontend(c.name, obs_module_text(c.textKey), on_hotkey, &c);
	// Every change is saved with the collection, a moment later so several clicks make one save:
	// after a crash, a running timer is still running at the right time.
	saveSoon = new QTimer(controller);
	saveSoon->setSingleShot(true);
	saveSoon->setInterval(250);
	QObject::connect(saveSoon, &QTimer::timeout, [] { obs_frontend_save(); });
	QObject::connect(controller, &TimerController::configurationChanged, saveSoon, [] {
		if (saveSoon)
			saveSoon->start();
	});
	// For EasyMatrix's presets (docs/INTEGRATION.md); without EasyMatrix no one calls it.
	timemanager::integration::install(controller);
	// For remote controls on obs-websocket (docs/INTEGRATION.md); registered at post load.
	timemanager::remote::install(controller);
	obs_frontend_add_save_callback(on_save_load, nullptr);
	obs_frontend_add_event_callback(on_frontend_event, nullptr);
	registered = true;
	blog(LOG_INFO, "[time-manager] %s loaded (built for OBS %s)", TIMEMANAGER_VERSION, TIMEMANAGER_TESTED_OBS);
	return true;
}

// obs-websocket's vendors are registered only here, once every module is loaded (its header says so).
void obs_module_post_load(void)
{
	timemanager::remote::registerVendor();
}

void obs_module_unload(void)
{
	timemanager::remote::shutdown(false); // Normally done at EXIT, with obs-websocket still there.
	if (registered) {
		obs_frontend_remove_save_callback(on_save_load, nullptr);
		obs_frontend_remove_event_callback(on_frontend_event, nullptr);
		obs_frontend_remove_dock(kDockId);
		registered = false;
	}
	for (auto &c : commands)
		if (c.id != OBS_INVALID_HOTKEY_ID) {
			obs_hotkey_unregister(c.id);
			c.id = OBS_INVALID_HOTKEY_ID;
		}
	timemanager::integration::uninstall();
	if (renderer)
		renderer->shutdown();
	delete dock;
	delete controller;
}
