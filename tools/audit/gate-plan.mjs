import assert from 'node:assert/strict';
import { rpcFixtureCases } from '../../test/integration/ntsrv/service-fixture-cases.mjs';

export function testTiers({ gates, suites, tiers }) {
    assert.deepEqual(Object.keys(tiers).sort(), ['L0','L1','L2','L3','L4']);
    assert.deepEqual(tiers.L0, ['unit-tests']);
    const groups = { ...tiers, L5: suites.win9x };
    assert.deepEqual(Object.values(groups).flat().sort(), Object.keys(gates).sort(), 'Each gate needs exactly one tier');
    return groups;
}

export function tierTimes(manifest, rows, leases) {
    const result = {};
    for (const [tier, names] of Object.entries(testTiers(manifest))) {
        const groups = rows.filter(r => names.includes(r.Gate) && !r.PassedIn);
        if (!groups.length) continue;
        const jobs = leases ? leases.filter(job => job.Tier === tier) : groups.map(row => ({
            StartMs: row.StartMs, ReleasedMs: row.StartMs + row.ElapsedMs + row.CleanupMs
        }));
        jobs.sort((a, b) => a.StartMs - b.StartMs);
        let end = 0, active = 0, slots = 0, queued = 0;
        for (const job of jobs) {
            active += Math.max(0, job.ReleasedMs - Math.max(end, job.StartMs));
            end = Math.max(end, job.ReleasedMs);
            if (leases) {
                slots += job.Slots * (job.ReleasedMs - job.StartMs);
                queued += job.StartMs - job.ReadyMs;
            }
        }
        result[tier] = { Groups: groups.length, ActiveMs: active, SpanMs: end - (jobs[0]?.StartMs ?? 0),
            ...(leases && { SlotMs: slots, QueueMs: queued }) };
    }
    return result;
}

export function gatePlan(manifest, suite, only, skipUnits, level = 'large') {
    assert(['small', 'medium', 'large'].includes(level), 'Unknown test level');
    assert(level !== 'small' || (!skipUnits && only === undefined), 'Small requires the unit checkpoint alone');
    const { gates, suites } = manifest;
    const tiers = testTiers(manifest);
    const names = Object.keys(gates);
    const canonical = new Map(names.map(name => [name.toLowerCase(), name]));
    assert.equal(canonical.size, names.length, 'Duplicate gate registration');
    const available = new Set(level === 'small' ? ['unit-tests'] :
        suite === 'Full' ? names : suites.shared.concat(suites[suite]));
    if (level === 'medium') for (const name of suites.win9x) available.delete(name);
    if (skipUnits) available.delete('unit-tests');
    if (/^L[0-5](,L[0-5])*$/.test(only)) {
        const selected = only.split(',').sort();
        assert(skipUnits === !selected.includes('L0') && suite === 'Full' && level === 'large');
        only = selected.flatMap(tier => tiers[tier]).join(',');
    }
    const requested = only?.split(',').map(name => canonical.get(name.toLowerCase())) ?? [];
    assert(new Set(requested).size === requested.length && requested.every(name => available.has(name)),
        'Unknown or repeated test gate or outside the selected suite');
    const planned = requested.length ? new Set(requested) : available;
    if (!skipUnits) planned.add('unit-tests');
    return { requested, planned };
}

export function dispatch(planned, retained) {
    const pending = new Set(planned);
    for (const name of retained.keys()) assert(pending.delete(name), 'Unplanned retained gate: ' + name);
    return {
        wants: (...names) => names.some(name => pending.has(name)),
        only: (...names) => pending.size > 0 && [...pending].every(name => names.includes(name)),
        start(name) {
            if (!planned.has(name) || retained.has(name)) return false;
            assert(pending.delete(name), 'Repeated gate: ' + name);
            return true;
        },
        verify(rows) {
            assert(!pending.size, 'Missing gates: ' + [...pending]);
            const missing = new Set(planned);
            for (const row of rows)
                assert(row.Passed === true && row.Status === 'passed' && missing.delete(row.Gate),
                    'Invalid gate receipt: ' + row.Gate);
            assert(!missing.size, 'Missing gate receipts: ' + [...missing]);
        }
    };
}

// Only fixed delivery inputs. Parameterized graphs retain their own builds.
export function controlPlan(wants) {
    const images = new Set(wants('dos-instances') ? Object.values(rpcFixtureCases) : []);
    if (wants('native-worker')) images.add('native-gui-startup-probe.exe');
    const monitor = images.delete('monitor-rpc-test.exe') || wants('native-worker', 'native-monitor', 'dos-trace');
    return { controls: [...images], needMonitor: monitor };
}

const editors = versions => versions.map(v => 'win' + v + '-vdmboot-windowed-editors');
const editors3x = editors(['30', '31', '32']);
const editors9x = editors(['95', '98', 'me']);
export function fixturePlan({wants, only}, guestCommand) {
    const desktops = ['win101-ntdos', 'win203-ntdos'];
    const bootOnly = only(...desktops, 'dos-vdmboot', 'win3-vdmboot-modes', ...editors3x, 'patch-relocation');
    const x86 = [], x64 = [bootOnly ? 'console-startup-observer' : 'observation-tools'];
    if (bootOnly && wants('dos-vdmboot')) x64.push('worker-window-snapshot');
    if (wants('dos-redirector-netapi')) x86.push('guest-redir');
    if (wants('retirement-wiring')) x64.push('frontend-lifetime');
    if (wants('keyb-tsr-exit')) x86.push('guest-video-int10');
    if (wants('keyb-tsr-exit','wow-forcedos')) x86.push('guest-forcedos');
    if (wants('dos-vdmboot')) x86.push('guest-vdmboot');
    if (wants(...editors3x)) x86.push('guest-win3-box');
    if (wants('win3-vdmboot-modes')) x86.push('win3-modes');
    else if (wants('win31-vdmboot-windowed-editors')) x86.push('win3-pixel');
    if (wants('win31-vdmboot-windowed-editors')) x86.push('drive-ordered-command');
    if (wants('win95-vdmboot-windowed-editors')) x86.push('win95-lfncmp95');
    if (wants('dos-guest-state')) {
        x86.push('guest-dos-api', 'guest-profiles', 'guest-memory-transition', 'cpu-guest-probes', 'ccpu-alu-oracle', 'drive-native-launch');
        x64.push('drive-guest', 'serial-port-mask');
    }
    const early = wants(...desktops);
    if (early) {
        x86.push('guest-early', 'drive-pe-return');
        x64.push('drive-pe-return');
    }
    if (guestCommand || wants('dos-recovery', 'keyb-tsr-exit')) x86.push('guest-command');
    if (wants('nested-recovery') && !wants('wow-guest-controls')) x86.push('wow-mine-host');
    if (wants('native-worker')) {
        x86.push('native-vt-producer');
        x64.push('native-vt-producer');
    }
    if (wants('guest-lfn')) x86.push('guest-lfn');
    if (wants('dos-audio')) x86.push('guest-dos-audio');
    if (wants('guest-audio', 'wow-window-lifetime', 'wow-ole-descriptors', 'wow-guest-controls')) x86.push('win16-shell-probes');
    if (wants('wow-messages')) x86.push('win16-message-guest-6', 'win16-message-guest-70', 'win16-message-guest-134',
        'win16-message-31', 'win16-message-38', 'win16-message-262', 'wow-reply-payload');
    if (wants('wow-dde')) x86.push('win16-message-518', 'win16-message-1542');
    if (wants('wow-dde', 'wow-guest-controls', 'guest-audio')) x86.push('win16-probes');
    if (wants('wow-guest-controls')) {
        x86.push('guest-api', 'win16-controls', 'win16-discovery', 'wow-generic-normal', 'wow-generic-mismatch',
            'wow-idle-probes', 'wow-mine-probes', 'wow-multi-dialog', 'wow-sol-gameplay', 'wow-write-lifecycle');
        x64.push('tabstop-reader');
    }
    if (wants('wow-sol-options')) x86.push('wow-sol-options');
    if (wants('wow-messages', 'wow-dde', 'guest-audio', 'guest-lfn', 'dos-guest-state', 'modern-edit-return', 'ntvdmd-live', 'dos-audio',
        'wow-ole-descriptors', 'wow-window-lifetime', 'wow-native-launch', 'wow-guest-controls', 'keyb-tsr-exit')) x64.push('logon-environment');
    if (wants(...editors3x, ...editors9x)) x64.push('win31-probe-paths');
    if (wants('guest-audio', 'dos-audio', 'win31-vdmboot-windowed-editors', ...editors9x)) x64.push('audio-output-observer');
    if (wants('nested-window-handoff', 'dos-batch')) {
        for (const targets of [x86, x64]) targets.push('native-payload-probes');
        if (wants('nested-window-handoff')) x64.push('window-contracts');
    } else {
        if (wants('dos-routing', 'native-worker')) x86.push('native-host-root-probe');
        if (wants('dos-routing')) x86.push('native-guest-output');
        if (wants('dos-vdmboot')) x86.push('mixed-batch-cui');
        if (wants('mixed-batch-hooks', 'dos-vdmboot')) x64.push('mixed-batch-cui');
        if (early || wants('patch-relocation', 'win3-vdmboot-modes', ...editors3x, ...editors9x))
            x64.push('private-mouse-tools');
        else if (wants('dos-vdmboot')) x64.push('console-live-snapshot');
    }
    return {x86, x64};
}
