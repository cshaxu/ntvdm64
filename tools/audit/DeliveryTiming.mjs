// Timing qualification is separate from functional test outcomes.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { budgets } from '../build/TempPolicy.mjs';

// Standalone qualification uses CMD's local clock (hundredths) and the
// queue-ready timestamp. A run may cross midnight.

function activeUnion(leases, selected) {
    assert(leases?.length, 'Missing joint leases');
    let end = 0, elapsed = 0;
    const seen = new Set();
    for (const {Tier, StartMs, ReleasedMs} of [...leases].sort((a,b) => a.StartMs - b.StartMs)) {
        assert(duration(ReleasedMs) >= duration(StartMs), 'Reversed lease');
        elapsed += Math.max(0, ReleasedMs - Math.max(end, StartMs));
        end = Math.max(end, ReleasedMs);
        seen.add(Tier);
    }
    assert.deepEqual(seen, new Set(selected), 'Incomplete tier leases');
    return elapsed;
}

export function tierBudgets(clock, ready, checkpoint, tiers = {}, finished, leases, entry = 'hot', policy = budgets) {
    const match = /^\s*(\d{1,2}):(\d\d):(\d\d)[.,](\d\d)$/.exec(clock);
    assert(match && Number.isSafeInteger(ready), 'Missing test entry or queue timestamp');
    const [, h, m, s, cs] = match.map(Number);
    const start = new Date(ready);
    start.setHours(h, m, s, cs * 10);
    if (start.getTime() > ready) start.setDate(start.getDate() - 1);
    const measured = { base: ready - start.getTime() };
    const selected = Object.keys(tiers);
    if (checkpoint && !selected.includes('L0')) selected.unshift('L0');
    assert(selected.length && Number.isSafeInteger(finished) && finished >= ready, 'Missing timing data');
    assert(entry === 'cold' || entry === 'hot', 'Unknown timing profile');
    const profiles = { base: entry };
    const limits = { base: policy[entry].base, overhead: 5000 };
    for (const tier of selected) {
        assert(/^L[0-5]$/.test(tier), 'Unknown tier ' + tier);
        const cold = tier === 'L0' ? checkpoint?.reused === 0 :
            tier === 'L4' ? tiers[tier].Cold === true : entry === 'cold';
        profiles[tier] = cold ? 'cold' : 'hot';
        limits[tier] = policy[profiles[tier]][tier];
        measured[tier] = duration(tier === 'L0' ? checkpoint?.elapsedMs : tiers[tier].ActiveMs);
    }
    const complete = finished - start.getTime();
    const solo = selected.length === 1;
    const active = solo ? measured[selected[0]] : activeUnion(leases, selected);
    measured.overhead = complete - active;
    assert(measured.overhead >= measured.base, 'Inconsistent execution intervals');
    if (solo || selected.length === 6) {
        measured.complete = complete;
        limits.complete = solo ? limits[selected[0]] + limits.overhead : 480000;
    }
    const failed = Object.keys(measured).filter(key =>
        !Number.isSafeInteger(measured[key]) || measured[key] < 0 || measured[key] > limits[key]);
    return { measured, limits, profiles, failed };
}

function duration(value) {
    assert(Number.isSafeInteger(value) && value >= 0, 'Invalid timing value ' + value);
    return value;
}

const sum = (rows, key) => rows.reduce((total, row) => total + duration(row[key]), 0);

export function gateTiming(report) {
    const gates = Array.isArray(report) ? report : report.Gates;
    const wallMs = Array.isArray(report) ? null : duration(report.ElapsedMs);
    const events = [], seen = new Set(), retained = [], failed = [], solo = new Map();
    const intervals = [];
    let cleanupMs = 0, workMs = 0;
    for (const row of gates) {
        const name = row.Gate;
        assert(typeof name === 'string' && name && !seen.has(name), 'Invalid or repeated gate ' + name);
        seen.add(name);
        if (row.PassedIn != null) {
            retained.push(name);
            continue;
        }
        if (!row.Passed) failed.push(name);
        const start = duration(row.StartMs);
        const length = duration(row.ElapsedMs) + duration(row.CleanupMs);
        cleanupMs += row.CleanupMs;
        workMs += length;
        intervals.push({ name, startMs: start, elapsedMs: row.ElapsedMs, cleanupMs: row.CleanupMs, status: row.Status });
        if (length) events.push([start, 1, name], [duration(start + length), -1, name]);
    }
    // Half-open intervals. End events precede starts at the same instant.
    events.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
    const active = new Set(), byConcurrencyMs = {};
    let cursor = 0, lastOverlapMs = 0;
    function advance(time) {
        const dt = time - cursor;
        cursor = time;
        if (!dt) return;
        const count = active.size;
        byConcurrencyMs[count] = (byConcurrencyMs[count] ?? 0) + dt;
        if (count > 1) lastOverlapMs = time;
        if (count === 1) {
            const [name] = active;
            solo.set(name, (solo.get(name) ?? 0) + dt);
        }
    }
    for (const [time, action, name] of events) {
        advance(time);
        if (action === 1) active.add(name);
        else active.delete(name);
    }
    const lastEndMs = cursor;
    if (wallMs !== null) {
        // Start, elapsed and cleanup are rounded independently.
        assert(lastEndMs <= wallMs + 2, 'Gate outside report');
        advance(Math.max(wallMs, lastEndMs));
    }
    const coveredMs = cursor - (byConcurrencyMs[0] ?? 0);
    return { requested: report.RequestedGates ?? null, fromLayer: report.FromLayer ?? null,
        wallMs, lastEndMs, executed: seen.size - retained.length, retained, failed,
        preparationMs: report.PreparationMs ?? null, workMs, cleanupMs, coveredMs,
        overlapMs: workMs - coveredMs, byConcurrencyMs, lastOverlapMs,
        intervals, soloMs: Object.fromEntries([...solo].sort((a, b) => b[1] - a[1])) };
}

export function unitTiming(checkpoint) {
    const { suites, cases, passed, fromLayer, elapsedMs } = checkpoint;
    const result = { fromLayer, passed, wallMs: duration(elapsedMs), cases: cases?.length ?? null, suites };
    if (!passed) return result;
    assert.equal(sum(suites, 'runs'), cases.length, 'Unit case count mismatch');
    result.caseWorkMs = sum(cases, 'elapsedMs');
    result.laneWorkMs = sum(suites, 'elapsedMs');
    result.buildMs = sum(suites, 'buildMs');
    result.preparationMs = sum(suites, 'preparationMs');
    result.executionMs = sum(suites, 'executionMs');
    result.laneResidualMs = result.laneWorkMs - result.buildMs - result.preparationMs - result.executionMs;
    // P5/P6 checkpoint dependency model. Do not extrapolate to other runners.
    const names = suites.map(row => row.name);
    if (new Set(names).size === names.length &&
        names.every(name => /^(test-support|addon|ctest|native-host|cpu-worker-spc(386|486))$/.test(name))) {
        const lane = name => suites.find(row => row.name === name)?.elapsedMs ?? 0;
        const support = lane('test-support'), addon = lane('addon');
        const host = result.laneWorkMs - support - addon;
        const chainMs = support + Math.max(addon, host);
        result.model = { support, addon, host, chainMs, residualMs: elapsedMs - chainMs };
    }
    return result;
}

export function deliveryTiming(text) {
    const steps = text.trim().split(/\r?\n/).map(line => {
        const match = /^(\S+) (\d+) (\d+)s exit=(.+)$/.exec(line);
        assert(match, 'Malformed delivery step');
        return { name: match[1], start: Number(match[2]), seconds: Number(match[3]), exit: match[4] };
    });
    let end = steps[0].start;
    for (const step of steps) {
        assert(step.start >= end, 'Overlapping delivery steps or clock change');
        step.gapSeconds = step.start - end;
        end = step.start + step.seconds;
    }
    return { steps, spanSeconds: end - steps[0].start, stepSeconds: sum(steps, 'seconds'),
        gapSeconds: sum(steps, 'gapSeconds') };
}

export function summarize(steps, report, checkpoint) {
    const gates = report == null ? null : gateTiming(report);
    const units = checkpoint == null || gates?.retained.includes('unit-tests') ? null : unitTiming(checkpoint);
    if (gates?.fromLayer && units) assert.equal(gates.fromLayer, units.fromLayer, 'Checkpoint layer mismatch');
    return { delivery: steps == null ? null : deliveryTiming(steps), gates, units };
}

export function readTiming(root) {
    const read = name => fs.existsSync(name) ? fs.readFileSync(name, 'utf8') : null;
    const full = fs.existsSync(path.join(root, 'Full')) ? path.join(root, 'Full') : root;
    const steps = read(path.join(root, 'times.txt'));
    const report = read(path.join(full, 'timings.json')) ?? read(path.join(full, 'completed-gates.json'));
    const checkpoint = read(path.join(full, 'unit-tests/checkpoint.json')) ?? read(path.join(full, 'checkpoint.json'));
    assert(steps || report || checkpoint, 'No timing receipts under ' + root);
    return summarize(steps, JSON.parse(report), JSON.parse(checkpoint));
}

if (import.meta.main) {
    assert.equal(process.argv.length, 3, 'Usage: node tools/audit/DeliveryTiming.mjs <receipt-directory>');
    console.log(JSON.stringify(readTiming(process.argv[2]), null, 2));
}
