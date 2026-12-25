import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';

const source = fs.readFileSync(path.join(repo, 'src/ntvwm-exe/main.c'), 'utf8');
const start = source.indexOf('static DWORD ntvwm_exe_presentation_loop');
const end = source.indexOf('static DWORD WINAPI ntvwm_exe_presentation_pump', start);
assert(start >= 0 && end > start, 'Missing presentation loop');
const loop = source.slice(start, end);
assert.match(loop,
    /HANDLE waits\[6\]\s*=\s*\{state->console_close,state->shutdown,state->stop_requested,state->quit,state->io_release,state->route_changed\};/);
assert.match(loop, /if\(wait==WAIT_OBJECT_0 \|\| wait==WAIT_OBJECT_0\+1 \|\| wait==WAIT_OBJECT_0\+2\)[^]*?else ntvwm_exe_close_if_requested\(state\);/);
assert.match(loop, /timeout=state->presenting && state->users \? 20 : INFINITE;/);
assert.match(loop, /wait=WaitForMultipleObjects\(6,waits,FALSE,timeout\);/);
assert.match(loop, /if\(wait==WAIT_TIMEOUT && state->presenting && state->users\)\s*error=ntvwm_exe_presentation_capture\(/);
assert.doesNotMatch(loop, /ntvwm_presentation_input/);
assert.match(source, /ntvwm_presentation_input\(/);
assert.match(source, /worker_base_input_watch_create\(state->console_close,state->shutdown,/);
console.log('PASS source contract: cancellable presentation wait, event-driven input and prioritized console close');
