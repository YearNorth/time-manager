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
{"api":1,"ready":"<id>","onAir":"<id>","timers":[{"id":"<id>","name":"Talk","kind":"countdown","style":"Speaker","running":true}]}
```

- `timers`: in the panel's order; `name` is the timer's name, `kind` one of `countdown`, `countup`, `target`, `clock`, `style` the name of its style, `running` whether its time runs.
- `ready` (the selected timer), `onAir`: timer ids, empty when nothing is ready or on air.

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
