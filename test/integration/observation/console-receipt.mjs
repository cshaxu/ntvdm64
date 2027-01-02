import assert from 'node:assert/strict';
import { runOwned } from '../../support/fixture-process.mjs';

// A private observer commits each snapshot before continuing the guest.
// A pipe read may contain a fragment, several complete records or both.
export async function runConsole(observer, args, options = {}) {
    if (args[2] !== '-') return runOwned(observer, args, options);
    // Legacy observer diagnostics use the report path to derive sidecar
    // filenames. Do not interpret '-' as a path in the guest directory.
    for (const key of Object.keys(options.env ?? process.env)) {
        if (/^MVDM_OBSERVER_/i.test(key))
            assert(/^MVDM_OBSERVER_(PRIVATE_DESKTOP|WAIT_FOR_EXIT|SHOW_SETUP|SERIAL_NTVDM|AFTER_FIRST_LINE_EVENT|SHORT_HISTORY|OWN_JOB|STARTUP_SHOW|CLOSE_CONSOLE|MILESTONE_INPUT|WINDOW_INPUT|PERFORMANCE)$/i.test(key),
                'Unsupported observer option for pipe receipts: ' + key);
    }
    const { capture = {}, onSnapshot, onOutput } = options;
    const snapshots = Object.create(null);
    let pending = '';
    function receive(chunk) {
        pending += chunk;
        let record;
        while ((record = /^\x1ebegin ([\w.-]+)\n([\s\S]*?)\n\x1eend (\d+)\n/.exec(pending))) {
            const [raw, name, text, ticks] = record;
            pending = pending.slice(raw.length);
            const snapshot = snapshots[name] = {text, at: Number(ticks) / 10000};
            if (name === 'report') onOutput?.(text);
            else onSnapshot?.(name, snapshot);
        }
    }
    const result = await runOwned(observer, args, { ...options, capture, onOutput: receive });
    assert(!pending.length, 'Incomplete observer response: ' + pending.slice(0, 140));
    // Closing the private Console terminates the observer before the
    // ordinary final report. Its committed pre-input witness still applies.
    if (result.exit === 0) assert(snapshots.report, 'Missing observer report');
    result.stdout = capture.stdout = snapshots.report?.text ?? '';
    result.snapshots = snapshots;
    return result;
}
