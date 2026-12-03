# TimeManager · interface for the other plugins

TimeManager offers a few calls to the other plugins of the YearNorth suite, EasyMatrix first: an EasyMatrix preset can select a timer when it is recalled and put it on air, started, with its TAKE, together with the outputs (plan, section 5.6). Without EasyMatrix nothing calls them and TimeManager works on its own.

The calls go through OBS's own global proc handler and signal handler, as QuickOverlay's: no shared library and nothing to link. Any plugin, script or obs-websocket client running inside OBS can use them.

## Version

`time_manager_api` returns the interface version, now **1**. It is raised only when a call or a field changes meaning; new fields and calls keep it. A caller checks it first: 0 or a missing call means TimeManager is not loaded.

## Calls

All of them run on OBS's UI thread. A caller on another thread waits for the answer; do not call them from the render or audio thread.

| Call | Does |
| --- | --- |
| `void time_manager_api(out int version)` | The interface version. |
| `void time_manager_state(out string json)` | The timers, the one ready and the one on air (below). |
| `void time_manager_prepare(in string id, out bool ok)` | Selects the timer, as a click in the panel: it is ready for TAKE, with an orange dot. What is on air does not change. `ok` is false when the id is not a timer. |
| `void time_manager_take(in string id, out bool ok)` | Selects the timer and puts it on air with TimeManager's TAKE transition and OBS's duration, as the panel's TAKE: it starts unless its *On TAKE* box is off, and a timer already running is not restarted. On air already in its style: nothing happens, `ok` true. Empty `id`: the panel's TAKE, the selected timer. |
| `void time_manager_clear()` | Takes the timer on air off air, as Clear. The timer keeps counting. |

Timers are named by their **stable id**: it stays the same when the operator renames, edits or reorders the timer. A preset keeps the id, not a copy of the timer.

## State

```json
{"api":1,"ready":"<id>","onAir":"<id>","nowMs":1796302800000,
 "message":{"text":"Last question","visible":true},
 "timers":[{"id":"<id>","name":"Talk","kind":"countdown","style":"Speaker","running":true,
            "durationMs":600000,"overtime":true,"rate":110,"elapsedMs":60000,"runningSinceMs":1796302795000,
            "warningMs":120000,"dangerMs":30000}]}
```

- `timers`: in the panel's order; `name` is the timer's name, `kind` one of `countdown`, `countup`, `target`, `clock`, `style` the name of its style, `running` whether its time runs.
- `ready` (the selected timer), `onAir`: timer ids, empty when nothing is ready or on air.
- `message`: the Push Message's text, and whether it shows.
- **The time**, for a client that shows it without asking again (fields added in 1.1.0, `api` still 1):
  - countdown and stopwatch: `rate` (speed, percent of real time), `elapsedMs` (time shown as gone before the current run) and, while it runs, `runningSinceMs` (OBS's wall clock, milliseconds since 1970, when the current run started). Time shown as gone now = `elapsedMs` + (now − `runningSinceMs`) × `rate` / 100.
  - countdown: `durationMs`; time left = `durationMs` − time gone (negative over time); `overtime` false means it stops at 00:00.
  - countdown and "until a time of day": `warningMs` and `dangerMs`, the time left at which it turns amber and red (0: none).
  - "until a time of day": `target`, `"HH:mm:ss"` in OBS's local time; clock: the time of day.
- `nowMs`: OBS's wall clock when the state was read, in `time_manager_state`, `GetState` and `StateChanged`. A client on another computer works out the difference with its own clock from it, so the time is right even when the two clocks differ.

## Signal

`void time_manager_changed(int api)` on OBS's global signal handler, once per change of the state: selection, TAKE, Clear, start or pause, an edited timer. It carries no state: read it with `time_manager_state`.

## Example (C, from another plugin)

```c
proc_handler_t *ph = obs_get_proc_handler();
calldata_t cd = {0};
if (proc_handler_call(ph, "time_manager_api", &cd) && calldata_int(&cd, "version") >= 1) {
	calldata_set_string(&cd, "id", timerId);
	proc_handler_call(ph, "time_manager_prepare", &cd); /* at the preset's recall */
	/* … at the TAKE: */
	proc_handler_call(ph, "time_manager_take", &cd);
}
calldata_free(&cd);
```

## Remote control: obs-websocket

From version 1.1.0 TimeManager answers remote controls (Bitfocus Companion, a script, a control panel) through **obs-websocket**, the one that comes with OBS (5.7.6 in OBS 33.0.1): requests of the vendor **`TimeManager`** and the event **`StateChanged`**. No new port and no other connection: obs-websocket's own, with its password. Without obs-websocket, or with its server off, TimeManager works as before.

Every request does what the matching click in the panel does, through the same code. What asks for a confirmation in the panel (deleting a timer) is not offered.

> **Security.** Whoever has the obs-websocket password can put timers on air, change them and show a message to the speaker. Keep the password, and use obs-websocket's on a trusted network only.

### Calling a request

A client connected and identified to obs-websocket sends `CallVendorRequest` (request opcode 6):

```json
{"op":6,"d":{"requestType":"CallVendorRequest","requestId":"1",
 "requestData":{"vendorName":"TimeManager","requestType":"Take","requestData":{"id":"<timer id>"}}}}
```

and gets back (opcode 7) TimeManager's answer in `responseData.responseData`:

```json
{"op":7,"d":{"requestType":"CallVendorRequest","requestId":"1","requestStatus":{"result":true,"code":100},
 "responseData":{"vendorName":"TimeManager","requestType":"Take","responseData":{"ok":true}}}}
```

A request TimeManager does not have, or TimeManager not loaded, is answered by obs-websocket itself with `requestStatus.result` false (code 600, resource not found).

### Requests

| Request | Data | Answer, besides `ok` |
| --- | --- | --- |
| `GetVersion` | — | `api` (1), `version` (TimeManager's, e.g. `1.1.0`) |
| `GetState` | — | the state, the same as `time_manager_state` (above) |
| `Prepare` | `id` | — The timer becomes the ready one, as a click on it in the panel. |
| `Take` | `id`, optional | — With `id`: that timer goes on air, as `time_manager_take`. Without: the panel's TAKE, the ready timer. Already on air as it is: nothing to do, `ok` true. |
| `Clear` | — | — The timer on air goes off air. Nothing on air: nothing to do, `ok` true. |
| `Start`, `Pause` | `id` | — Starts or pauses that timer, as the start/pause button. Already so: `ok` true. |
| `Reset` | `id` | — Back to the start, stopped, normal speed. |
| `Adjust` | `id`, `ms` | — Adds `ms` milliseconds to what the timer shows: a countdown more time left, a stopwatch more time gone. ±60000 are the panel's +1 and −1. Not 0, within a day either way. |
| `SetRate` | `id`, `rate` | — The speed, a whole percent from 80 to 125 (the panel's steps are 5). What is shown does not jump. |
| `SetMessage` | `text` and/or `visible` | — The Push Message: its text, and whether it shows. An empty text does not show. |

`id` is the timer's stable id, from the state: it stays the same when the timer is renamed or moved. `Start`, `Pause`, `Reset`, `Adjust` and `SetRate` are for countdowns and stopwatches; a clock or "until a time of day" answers `not-available`.

### Answers and errors

Every answer has `ok`. When it is false it also has `error`, one of these fixed codes:

| `error` | When |
| --- | --- |
| `unknown-id` | No timer has that id. |
| `invalid-data` | Data missing or wrong: no `id`, `ms` missing or 0, `rate` outside 80–125, `SetMessage` with neither `text` nor `visible`. |
| `not-available` | The timer cannot do it (a clock asked to start, an empty message asked to show, `Take` with nothing ready), or OBS is closing. |
| `busy` | OBS's interface did not answer within 2 seconds (for example while it loads a scene collection). Nothing was done; the request can be sent again. |

### Event

`StateChanged`, with the whole state (as `GetState`, without `ok`), arrives as obs-websocket's `VendorEvent` with `vendorName` `TimeManager`. The client must subscribe to the **Vendors** events (`eventSubscriptions` includes `1 << 9`):

```json
{"op":5,"d":{"eventType":"VendorEvent","eventIntent":512,
 "eventData":{"vendorName":"TimeManager","eventType":"StateChanged","eventData":{"api":1,"ready":"…","onAir":"…","timers":[…]}}}}
```

It is sent at every change (selection, TAKE, Clear, start, pause, minutes, speed, message, edited timers), at most once every 100 ms: the changes of a burst arrive as one event with the last state. There is no event for the time running: a client works it out from `elapsedMs`, `runningSinceMs` and `rate`.

### Threads

obs-websocket runs each request on a thread of its own pool. TimeManager carries it to OBS's interface thread, where the panel lives, and waits for it, for 2 seconds at most (`busy` after that). At OBS's exit the requests are removed before the panel goes, and a request already on its way answers `not-available`: obs-websocket waits for its requests while OBS closes, so none may wait for the interface then.

### Release check

`node scripts/remote-test.mjs` (Node 22 or later) calls every request and checks the answers, the errors and the event against a real OBS. It asks for the obs-websocket password and works on a countdown named "Remote test", put back as the other timers were at the end.

