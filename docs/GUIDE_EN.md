# TimeManager · user guide

TimeManager brings an event's timers into OBS Studio: the speaker's time on the stage monitor, a countdown on the stream, the time of day, and messages to the speaker. You prepare the **timers**, choose the look with **styles**, and on air you use **TAKE** and **Clear**. Everything happens inside OBS: no browser source, no external app, no connection needed.

TimeManager is free and open source (GPL-2.0-or-later). Optional support at [yearnorth.com](https://yearnorth.com/en/time-manager#get-plugin) or [Buy Me a Coffee](https://buymeacoffee.com/yearnorth).

## 1. Requirements

- OBS Studio **33.0.1**.
- macOS 13 or later on **Apple Silicon**, with arm64 OBS.
- Windows 10/11 **x64**, or Windows on ARM with native ARM64 OBS (`Windows-arm64` package) or with x64 OBS under emulation (`Windows-x64` package).

## 2. Install and update

Close OBS before installing or updating.

**macOS**: unzip `TimeManager-<version>-macOS-arm64.zip` and copy `time-manager.plugin` into `~/Library/Application Support/obs-studio/plugins/` (in the Finder: Go → Go to Folder…). The package is not notarized by Apple: if macOS blocks it, choose **Open Anyway** in **System Settings → Privacy & Security**, or run `xattr -cr ~/Library/Application\ Support/obs-studio/plugins/time-manager.plugin` in the Terminal.

**Windows**: unzip and copy the `time-manager` folder into `C:\ProgramData\obs-studio\plugins\`. `C:\ProgramData\obs-studio\plugins\time-manager\bin\64bit\time-manager.dll` must exist. With portable OBS use the `plugins` folder in the OBS root.

To update, replace the plugin with the new version. Timers, styles and message are saved in the scene collection and stay.

Restart OBS: the panel is in **Docks → TimeManager**. The **i** button shows the version.

## 3. Your first timer in two minutes

1. In the scene of the speaker's monitor (or of the stream) add the **TimeManager** source (Sources → + → TimeManager). Put it above the other sources: it is as large as the canvas and transparent where it draws nothing.
2. The panel already has a five-minute timer, "Talk". Double click it to open it in the **Rundown** and change its name and duration.
3. The selected timer has an orange dot: it is **ready**.
4. Press **TAKE**: the timer comes in with OBS's transition, starts, and the dot turns red (**on air**).
5. Press **Clear** to take it off air.

## 4. The panel

The panel stays open for the whole show.

![The TimeManager panel: the timer on air (red), the next one ready (orange) and the TAKE row](images/timemanager-panel.png)

- **Top left**, on the selected timer: **reset** (back to the start), **−1** and **+1** (one minute less or more, before it starts too and while it runs); then the Push Message's **bubble** (section 8).
- **Top right**: About, **Rundown** (the timers as a table, section 5) and **Styles** (the editor, section 7).
- **The timer list**: red dot on the timer on air, orange on the one ready. A timer that has run has a green triangle while running and two orange bars when paused. On the right, its time in its colour. Drag to reorder; double click opens its row in the Rundown; right click to edit, duplicate or move it, add a new item, open it in the Rundown, delete it, or change its speed (section 5). The list can be empty: TAKE then has nothing to put on air. Beside the time, in orange, the speed when it is not the normal one (+10%).
- **The TAKE row**, the last one, is only for putting on air, and is the same in every YearNorth plugin:
  - the **TAKE transition** (section 9);
  - **TAKE** (also ⌘+Return on a Mac, Ctrl+Return on Windows) puts the selected timer on air and starts it; it is greyed when the selected timer is already on air as it is;
  - **Start / Pause** (a triangle or two bars), right of TAKE: starts or stops the time of the timer **on air**, as Continue in QuickOverlay acts on what is on air; with nothing on air, the selected timer;
  - **Clear** (the cross) takes it off air;
  - under it, a thin red bar follows the transition under way.

**Ready and on air.** Selecting another timer does not change the source: you prepare it while the one on air goes on, and put it on air with TAKE. The timer taken off air keeps counting until you pause it.

**TAKE on the timer on air.** If you change the style of the timer on air, TAKE puts it on air again in the new style, with a transition and without restarting it.

## 5. Timers and the Rundown

**The Rundown** (list icon in the panel) is the table of the event's timers, one row per talk, as QuickOverlay's Rundown. It stays above OBS and can stay open during the show.

![The Rundown of timers](images/timemanager-rundown.png)

- Drag the **number** to reorder the rows.
- The **box** selects the row; the one in the column's title selects every row, or none. A value given to a selected row (kind, style, duration, thresholds, boxes, format) goes to every selected row; the name stays each row's own.
- Cells are edited in place: double click and type. A duration is typed as 5 (minutes), 5:30 or 1:05:00; an end time as 14:30. A value that is not valid is refused and the cell goes back to what it was.
- Cells the timer's kind does not use are greyed.
- At the top: **new timer** after the chosen row, with its style, and **delete** the selected rows (with a confirmation; the last one too). Right click for new, duplicate, move and delete.

Changes apply at once, to the timer on air too.

The same settings are also in a window, with a right click on a timer in the panel → **Edit…**:

- **Name**: shown by the source if the style shows the name.
- **Kind**:
  - **Countdown**: from a duration down to zero;
  - **Stopwatch**: from zero up;
  - **Until a time of day**: a countdown to a time of day, for example the end of a session at 14:30. It always runs, it is neither started nor stopped;
  - **Clock**: the time of day, with or without seconds.
- **Style**: how the source shows this timer (section 7).
- **Duration** (countdown): up to 23:59:59.
- **End time** (until a time of day): the nearest occurrence, within twelve hours before or after.
- **Warning at** and **End at**: the time left from which the timer turns amber and red. With 00:00 there is no warning, and red comes only at zero.
- **Over time**: after zero, keep counting (-00:12) or stop at 00:00. At zero the timer is red either way.
- **On TAKE**: start the timer when it goes on air (countdown and stopwatch). It is on for new timers; turn it off to put a timer on air stopped and start it by hand.
- **Format**: automatic (05:00, and 1:05:00 from one hour), minutes and seconds (65:00), or always hours, minutes and seconds.

A countdown shows 05:00 until five minutes have fully gone and reaches 00:00 exactly at zero, as a stage timer does.

Changing the duration, the thresholds or the format of a running timer does not stop it: the new duration applies to the time already gone. Changing its kind resets it.

**Speed.** A talk running late can be brought back into its slot without the speaker seeing a jump: right click on a countdown or a stopwatch → **Speed**, from −20% to +25% in steps of 5%. At +10% a second shown lasts 0.91 real seconds: over ten minutes left it gives back about 55 seconds. What is shown never jumps when the speed changes, and the source never shows the speed: only the panel does, in orange beside the time.

- The speed goes back to normal with **Normal (100%)**, with the hotkey or with reset. A timer keeps its speed when it is edited, and after a restart of OBS.
- The clock and "until a time of day" always follow the real time: they have no speed.
- A sped-up stopwatch no longer measures the real length of the talk: the OBS log writes, at each change of speed and at Clear, the time shown and the real time run.

## 6. The TimeManager source

There is one kind of source, **TimeManager**: it shows the timer on air. Put it in every scene that needs it; they all show the same timer, and it enters and leaves with the same TAKE and the same Clear.

The source's properties (double click) have **Style**:

- **Follow Rundown** (default): each timer's own style, as in earlier versions.
- **One of the styles**: this source shows every timer in that style, whatever timer goes on air. So the same timer can be large on the speaker's monitor and small in the stream, with one TAKE.

If the chosen style is deleted, the source goes back to each timer's own style, and the properties show "Deleted style".

It is as large as the canvas. For a speaker's monitor, the scene with the TimeManager source goes to that monitor: with an OBS projector (right click on the scene → Fullscreen Projector) or with an EasyMatrix output.

## 7. Styles and their editor

![The style editor, with the preview](images/timemanager-styles.png)

A style says **where and how** the source shows four elements:

- **Time**: the time of the timer on air, in the colour of its phase;
- **Timer name**;
- **Message**: the message to the speaker, while it is shown;
- **Clock**: the time of day.

Each timer has its own style. The presets are **Speaker** (large time in the middle, name above, message below, clock in a corner: for the stage monitor) and **Corner** (small time and name at the bottom right, message at the bottom left: for the stream).

**The editor** (layers icon in the panel) is not modal: you can keep it open beside the panel during the show.

- At the top: the style to edit, **+** to create a new one (a copy of the chosen one), the bin to delete it (its timers move to the first style), and its name.
- **Elements**: the box shows or hides the element. For the chosen element: position, box, font, size, bold, alignment and colour; the time also has the colours of the warning, the end and over time; the clock can show seconds.
- **Preview**: drawn by OBS as on air, with the selected timer and a sample message. Click to choose an element, drag to move it, drag the bottom right corner to resize it, arrows for 1 pixel (Shift: 10).

Positions are in pixels of a 1920 × 1080 style and are scaled to the OBS canvas. The text stays in its box: centred in height, left, centre or right aligned, and shrunk if it is longer than the box, never enlarged.

Every change applies at once, on air too.

## 8. Push Message: the message to the speaker

The **bubble** at the top of the panel opens a small window with the message box and the **eye** (OBS's own, as for a source's visibility). Type and press **Return** or the eye: the message fades in where the style of the timer on air puts it. The window closes with Esc or a click elsewhere; the bubble stays red while the message is on air, and its tooltip shows the text. To take it away open the bubble again and press the eye, or use the hotkey. An empty message is not shown.

There is one message for all timers, and it stays when the timer on air changes.

## 9. Transitions, FlyingLayers and EasyMatrix

The transition of TAKE and Clear is chosen in the list left of TAKE, as in QuickOverlay and EasyMatrix:

- **Follow Program** (the default): the Program's, the one chosen in OBS's transitions; if you choose another one in OBS, TimeManager follows;
- or one of **OBS's transitions** (Fade, Cut, FlyingLayers…), for TimeManager only: the Program keeps its own. For example the scene with a cut and the timer with a fade.

Only the kind is chosen: the **duration** is always OBS's. TimeManager uses a private copy of the transition, with its settings, and follows them if you change them. If you rename it in OBS the choice stays; if you delete it, TimeManager goes back to the Program's until you create it again. The choice is saved with the scene collection. If a transition cannot be copied, it uses a Fade.

With **FlyingLayers**, between two timers with the **same style** the message and the clock stay still, while name and time leave and enter with FlyingLayers's effects. Between different styles every element leaves and enters.

With **EasyMatrix** the timer goes only to the outputs whose scene contains the TimeManager source: for example the speaker's monitor, but not the LED wall. TimeManager also offers EasyMatrix an interface to include a timer in its presets and put it on air with the outputs' TAKE ([INTEGRATION.md](INTEGRATION.md)): EasyMatrix 2.2.0 or later uses it. Without EasyMatrix, TimeManager works on its own.

## 10. Hotkeys

In **Settings → Hotkeys** you find "TimeManager: TAKE", "Clear", "start or pause", "back to the start", "+1 minute", "-1 minute", "next timer", "previous timer", "show or hide the message", "5% faster", "5% slower" and "normal speed". "Start or pause" and the three speed hotkeys act on the timer on air, as the button beside TAKE; the others, but TAKE and Clear, on the selected timer. They are saved with the scene collection; a Stream Deck uses them through OBS's hotkeys.

**Remote control (obs-websocket).** Bitfocus Companion, a script or a control panel can drive TimeManager through **obs-websocket**, which comes with OBS (Tools → WebSocket Server Settings): select a timer, TAKE, Clear, start, pause, back to the start, minutes, speed and the message, and read what is ready and on air. The requests and the event are in [INTEGRATION.md](INTEGRATION.md). **Whoever has the obs-websocket password can put timers on air and send messages to the speaker**: keep the password, and use obs-websocket on a trusted network only. With the WebSocket server off nothing reaches TimeManager from outside.

## 11. Where the data is

Timers, styles, message, the timer on air and hotkeys are saved **in the OBS scene collection**, right after every change. A running timer is saved with the time it shows, its speed and when: if OBS closes or crashes, when it opens again the timer is still running and shows the right time. To back up, export the collection (Scene Collection → Export).

Actions (TAKE, Clear, start, pause, ±1 minute, message) are written to the OBS log with the `[time-manager]` prefix.

## 12. Uninstall

Close OBS and delete `time-manager.plugin` (macOS) or the `time-manager` folder in `plugins` (Windows). The data stays in the scene collection and comes back if you install the plugin again.

## 13. Limits of version 1.2.0

- One timer on air at a time.
- Between two different styles the elements do not fly from one position to the other: they leave and enter.
- No phone control of its own: use the panel, the hotkeys or a remote control through obs-websocket (section 10).
- Timers in EasyMatrix's presets need EasyMatrix 2.2.0 or later (section 9). No link with MultiMonitor.
- Durations go up to 23:59:59; "Until a time of day" uses the time of day only, not the date.
- Texts are drawn by TimeManager with the fonts installed on the system: the same font may look slightly different on macOS and Windows.

## 14. Support

Write to info@yearnorth.com, attaching the OBS log (Help → Log Files → Upload Current Log File) and the TimeManager version.

YearNorth is not affiliated with OBS Studio. OBS and related marks belong to their respective owners.
