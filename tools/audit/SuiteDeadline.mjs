import fs from 'node:fs';
import { Worker, parentPort, workerData } from 'node:worker_threads';
import { budgets } from '../build/TempPolicy.mjs';
import { entryTime, largeLimit } from './DeliveryTiming.mjs';

// Keep the clock independent of synchronous probes in the queue owner.
// Only the isolated leader is signalled. Its supervisor owns the kill-on-close Job.
export function deadlines(start, profile, schedule, cancel, expire, policy = budgets) {
    const active = new Map();
    const limits = {...policy[profile], L4:policy.hot.L4};
    const base = schedule('base', start + limits.base);
    return ([phase, at, tier, task]) => {
        if (phase === 'queue') {
            cancel(base);
            if (at > start + limits.base) expire('base');
            if (tier === 6) schedule('Large', start + largeLimit);
            return;
        }
        let state = active.get(tier);
        if (!state) {
            state = {tasks:new Set(), left:limits[tier]};
            active.set(tier, state);
        }
        if (phase === 'cold') {
            state.left += policy.cold[tier] - limits[tier];
            if (state.tasks.size) {
                cancel(state.timer);
                state.timer = schedule(tier, state.start + state.left, state.tasks);
            }
        } else if (phase === 'start') {
            if (!state.tasks.size) {
                state.start = at;
                state.timer = schedule(tier, at + state.left, state.tasks);
            }
            state.tasks.add(task);
        } else if (phase === 'finish') {
            state.tasks.delete(task);
            if (!state.tasks.size) {
                cancel(state.timer);
                state.left -= at - state.start;
                if (state.left < 0) expire(tier, [task]);
            }
        }
    };
}

if (workerData?.suiteWatch) {
    const pending = new Map();
    function expire(name, tasks = []) {
        const live = [...pending].map(([id, at]) => id + ' (' + (Date.now()-at) + ' ms)');
        try { fs.writeSync(2, 'Hard timeout: ' + name + ' ' + [...tasks, ...live].join(', ') + '\n'); }
        finally { process.kill(process.pid, 'SIGKILL'); }
    }
    const arm = (name, end, tasks) => setTimeout(expire, Math.max(1, end - Date.now() + 1), name, tasks);
    const receive = deadlines(workerData.start, workerData.profile, arm, clearTimeout, expire);
    parentPort.on('message', event => {
        const [phase, at, tier, task] = event;
        if (phase === 'spawn') pending.set(task, at);
        else if (phase === 'exit') pending.delete(task);
        else receive(event);
    });
}

let watch;
export function startWatch() {
    const clock = process.env.NTVDM_TEST_CLOCK;
    if (!clock || !process.env.NTVDM_SUITE_DESKTOP) return;
    delete process.env.NTVDM_TEST_CLOCK;
    const start = entryTime(clock, Date.now());
    const profile = process.env.NTVDM_TEST_PROFILE;
    watch = new Worker(new URL(import.meta.url), {execArgv:[], workerData:{suiteWatch:true, start, profile}});
    watch.unref();
}

export function signal(phase, tier, task) {
    watch?.postMessage([phase, Date.now(), tier, task]);
}
