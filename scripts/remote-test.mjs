#!/usr/bin/env node
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 YearNorth
//
// Release check of TimeManager's remote commands: every request of the vendor "TimeManager" and
// the StateChanged event, against a real OBS through obs-websocket (docs/INTEGRATION.md).
// Node 22 or later (its built-in WebSocket), no packages.
//
//   node scripts/remote-test.mjs [--host 127.0.0.1] [--port 4455] [--timer <id>]
//
// The obs-websocket password is asked for (hidden), or read from OBS_WS_PASSWORD; nothing is
// stored. The test works on a countdown named "Remote test" (create it in the panel first), or on
// the timer given with --timer: it puts it on air, changes and resets it. Message, ready timer and
// timer on air are put back as they were at the end. Exit code 0 when every check passes.

import { createHash } from 'node:crypto';
import { stdin, stdout, env, argv, exit } from 'node:process';

const args = Object.fromEntries(argv.slice(2).reduce((pairs, a, i, all) => (a.startsWith('--') ? [...pairs, [a.slice(2), all[i + 1]]] : pairs), []));
const host = args.host || '127.0.0.1';
const port = args.port || '4455';

let failures = 0;
const check = (ok, what) => {
	console.log(`${ok ? 'PASS' : 'FAIL'} ${what}`);
	if (!ok) failures++;
};
const sleep = ms => new Promise(r => setTimeout(r, ms));
const sha256 = text => createHash('sha256').update(text).digest('base64');

function askPassword() {
	if (env.OBS_WS_PASSWORD !== undefined) return Promise.resolve(env.OBS_WS_PASSWORD);
	return new Promise(resolve => {
		stdout.write('obs-websocket password (empty if none): ');
		let typed = '';
		stdin.setRawMode?.(true);
		stdin.resume();
		stdin.setEncoding('utf8');
		const onData = chunk => {
			for (const ch of chunk) {
				if (ch === '\r' || ch === '\n') {
					stdin.setRawMode?.(false);
					stdin.pause();
					stdin.off('data', onData);
					stdout.write('\n');
					return resolve(typed);
				}
				if (ch === '\u0003') exit(130);
				if (ch === '\u007f') typed = typed.slice(0, -1);
				else typed += ch;
			}
		};
		stdin.on('data', onData);
	});
}

// ---- obs-websocket 5 protocol: Hello 0, Identify 1, Identified 2, Event 5, Request 6, RequestResponse 7.
const socket = new WebSocket(`ws://${host}:${port}`);
const pending = new Map();
const events = []; // {at, data} of TimeManager's StateChanged
let nextId = 1;
let identified;
const ready = new Promise(r => (identified = r));

socket.addEventListener('message', async message => {
	const { op, d } = JSON.parse(message.data);
	if (op === 0) {
		const identify = { rpcVersion: 1, eventSubscriptions: 1 << 9 }; // Vendors only
		if (d.authentication) {
			const password = await askPassword();
			identify.authentication = sha256(sha256(password + d.authentication.salt) + d.authentication.challenge);
		}
		socket.send(JSON.stringify({ op: 1, d: identify }));
	} else if (op === 2) {
		identified();
	} else if (op === 5 && d.eventType === 'VendorEvent' && d.eventData.vendorName === 'TimeManager') {
		events.push({ at: Date.now(), type: d.eventData.eventType, data: d.eventData.eventData });
	} else if (op === 7 && pending.has(d.requestId)) {
		pending.get(d.requestId)(d);
		pending.delete(d.requestId);
	}
});
socket.addEventListener('close', e => {
	if (!done) {
		console.log(`Connection closed (${e.code} ${e.reason || ''}): wrong password, or obs-websocket off?`);
		exit(2);
	}
});
socket.addEventListener('error', () => {
	console.log(`Cannot connect to ws://${host}:${port}: is OBS open with obs-websocket on?`);
	exit(2);
});

// A vendor request; resolves to TimeManager's answer ({ok, error?, ...}), or to obs-websocket's
// own status when the request did not reach TimeManager.
function call(requestType, requestData) {
	const requestId = String(nextId++);
	socket.send(JSON.stringify({ op: 6, d: { requestType: 'CallVendorRequest', requestId, requestData: { vendorName: 'TimeManager', requestType, ...(requestData ? { requestData } : {}) } } }));
	return new Promise(resolve =>
		pending.set(requestId, d => resolve(d.requestStatus.result ? d.responseData.responseData : { status: d.requestStatus })));
}

async function eventAfter(since, test, timeoutMs = 1500) {
	const end = Date.now() + timeoutMs;
	while (Date.now() < end) {
		const e = events.find(e => e.at >= since && test(e.data));
		if (e) return e;
		await sleep(20);
	}
	return null;
}

// Shown elapsed of a timer from the state, as docs/INTEGRATION.md says a client works it out.
const shownElapsed = (state, t) => t.elapsedMs + (t.runningSinceMs ? ((state.nowMs - t.runningSinceMs) * t.rate) / 100 : 0);
const timerIn = (state, id) => state.timers.find(t => t.id === id);

let done = false;
await ready;
console.log(`Connected to obs-websocket at ${host}:${port}`);

// ---- Version and state
const version = await call('GetVersion');
if (version.status) {
	console.log(`TimeManager does not answer (${version.status.code} ${version.status.comment}): is the plugin loaded?`);
	exit(2);
}
check(version.ok === true && version.api === 1 && typeof version.version === 'string', `GetVersion: api ${version.api}, version ${version.version}`);
const before = await call('GetState');
check(before.ok === true && Array.isArray(before.timers) && 'ready' in before && 'onAir' in before && before.message && before.nowMs > 0,
	'GetState: ok, timers, ready, onAir, message, nowMs');
const test = args.timer ? timerIn(before, args.timer) : before.timers.find(t => t.name === 'Remote test');
if (!test || test.kind !== 'countdown') {
	console.log('No test timer: create a countdown named "Remote test" in the panel, or pass --timer <id> of a countdown.');
	socket.close();
	exit(2);
}
const id = test.id;
console.log(`Test timer: "${test.name}" (${id})`);

// ---- Selection, TAKE, events
// An event comes only for a change: when the test timer is the ready one already (a new timer is
// selected), another one is made ready first.
const other = before.timers.find(t => t.id !== id);
if (before.ready === id && other) {
	await call('Prepare', { id: other.id });
	await sleep(150);
}
let since = Date.now();
check((await call('Prepare', { id })).ok === true, 'Prepare: ok');
if (before.ready === id && !other)
	check((await call('GetState')).ready === id, 'Prepare: the test timer is ready (already was: no event, nothing changed)');
else check(!!(await eventAfter(since, s => s.ready === id)), 'StateChanged: the test timer is ready');
since = Date.now();
check((await call('Take', { id })).ok === true, 'Take with id: ok');
check(!!(await eventAfter(since, s => s.onAir === id && timerIn(s, id).running)), 'StateChanged: on air and running');
check((await call('Take', { id })).ok === true, 'Take again on the timer on air: ok, nothing to do');

// ---- Start and pause
check((await call('Pause', { id })).ok === true, 'Pause: ok');
check(timerIn(await call('GetState'), id).running === false, 'Pause: no longer running');
check((await call('Pause', { id })).ok === true, 'Pause again: ok, nothing to do');
check((await call('Start', { id })).ok === true, 'Start: ok');
check(timerIn(await call('GetState'), id).running === true, 'Start: running');

// ---- Minutes and speed: the time a client works out follows
let s1 = await call('GetState');
const e1 = shownElapsed(s1, timerIn(s1, id));
check((await call('Adjust', { id, ms: 60000 })).ok === true, 'Adjust +60000: ok');
let s2 = await call('GetState');
const e2 = shownElapsed(s2, timerIn(s2, id));
check(Math.abs(e1 - e2 - 60000) < 1000, `Adjust +60000: a minute more left (${Math.round(e1 - e2)} ms)`);
check((await call('Adjust', { id, ms: -60000 })).ok === true, 'Adjust -60000: ok');
check((await call('SetRate', { id, rate: 110 })).ok === true, 'SetRate 110: ok');
s1 = await call('GetState');
check(timerIn(s1, id).rate === 110, 'SetRate: the state carries 110');
await sleep(1000);
s2 = await call('GetState');
const ran = shownElapsed(s2, timerIn(s2, id)) - shownElapsed(s1, timerIn(s1, id));
const real = s2.nowMs - s1.nowMs;
check(Math.abs(ran - real * 1.1) < 60, `SetRate 110: ${Math.round(ran)} ms shown in ${real} ms real`);
check((await call('SetRate', { id, rate: 100 })).ok === true, 'SetRate 100: ok');

// ---- Events: a burst of changes gives at most one event every ~100 ms, the last one exact
since = Date.now();
for (const rate of [105, 100, 105, 100, 105, 100, 105]) await call('SetRate', { id, rate });
await sleep(400);
const burst = events.filter(e => e.at >= since && e.type === 'StateChanged');
const gaps = burst.slice(1).map((e, i) => e.at - burst[i].at);
check(burst.length >= 1 && burst.length <= 7, `StateChanged: ${burst.length} event(s) for 7 changes`);
check(gaps.every(g => g >= 80), `StateChanged: at least ~100 ms apart (${gaps.join(', ') || 'one event'})`);
check(timerIn(burst[burst.length - 1].data, id).rate === 105, 'StateChanged: the last one carries the last state');
check((await call('SetRate', { id, rate: 100 })).ok === true, 'SetRate 100 again: ok');

// ---- Reset and message
check((await call('Reset', { id })).ok === true, 'Reset: ok');
const afterReset = timerIn(await call('GetState'), id);
check(afterReset.elapsedMs === 0 && afterReset.running === false && afterReset.rate === 100, 'Reset: from the start, stopped, normal speed');
since = Date.now();
check((await call('SetMessage', { text: 'Remote test', visible: true })).ok === true, 'SetMessage text and visible: ok');
check(!!(await eventAfter(since, s => s.message.visible && s.message.text === 'Remote test')), 'StateChanged: the message shows');
check((await call('SetMessage', { visible: false })).ok === true, 'SetMessage visible false: ok');

// ---- Errors
const error = async (type, data, code, what) => {
	const r = await call(type, data);
	check(r.ok === false && r.error === code, `${what}: ${r.error}`);
};
await error('Prepare', { id: 'no-such-timer' }, 'unknown-id', 'Prepare of an unknown id');
await error('Take', { id: 'no-such-timer' }, 'unknown-id', 'Take of an unknown id');
await error('Start', { id: 'no-such-timer' }, 'unknown-id', 'Start of an unknown id');
await error('Prepare', {}, 'invalid-data', 'Prepare without id');
await error('Adjust', { id }, 'invalid-data', 'Adjust without ms');
await error('SetRate', { id, rate: 300 }, 'invalid-data', 'SetRate beyond the limits');
await error('SetMessage', {}, 'invalid-data', 'SetMessage without text or visible');
await error('SetMessage', { text: '', visible: true }, 'not-available', 'SetMessage showing an empty text');
const clock = before.timers.find(t => t.kind === 'clock' || t.kind === 'target');
if (clock) await error('Start', { id: clock.id }, 'not-available', `Start of "${clock.name}" (${clock.kind})`);
else console.log('SKIP Start of a clock: no clock or "until a time of day" timer in this collection');
const unknown = await call('NoSuchRequest');
check(!!unknown.status && unknown.status.result === false, `An unknown request: obs-websocket answers ${unknown.status?.code}`);

// ---- Clear, and back to how it was
check((await call('Clear')).ok === true, 'Clear: ok');
check((await call('GetState')).onAir === '', 'Clear: nothing on air');
check((await call('Clear')).ok === true, 'Clear with nothing on air: ok, nothing to do');
await call('SetMessage', { text: before.message.text });
if (before.message.visible && before.message.text.trim()) await call('SetMessage', { visible: true });
if (before.onAir) await call('Take', { id: before.onAir });
if (before.ready) await call('Prepare', { id: before.ready });
const after = await call('GetState');
check(after.onAir === before.onAir && after.ready === before.ready && after.message.text === before.message.text &&
	after.message.visible === before.message.visible, 'Put back: timer on air, ready timer and message as they were');

done = true;
socket.close();
console.log(`${failures ? 'FAILED' : 'OK'}: ${failures} failure(s)`);
exit(failures ? 1 : 0);
