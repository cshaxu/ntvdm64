import { deadlines } from '../../tools/audit/SuiteDeadline.mjs';
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { deliveryTiming, gateTiming, summarize, tierBudgets as qualify, unitTiming } from '../../tools/audit/DeliveryTiming.mjs';

test('cold and hot budgets include cleanup once across midnight', () => {
    const ready = new Date(2026, 0, 2, 0, 0, 3).getTime();
    const clock = '23:59:59.00';
    const policy = { cold: {base:4000}, hot: {} };
    const tierBudgets = (clock, ready, units, tiers, finished, leases) =>
        qualify(clock, ready, units, tiers, finished, leases, policy);
    for (let i=0; i<6; i++) for (const mode of i===5 ? ['hot'] : i===4 ? ['cold','hot'] : ['cold']) {
        const tier = 'L' + i;
        const cold = mode === 'cold';
        const ms = (cold ? 30000 : 10000) + i * 1000;
        policy[mode][tier] = ms;
        const measure = (active, tail = 1000) => tierBudgets(clock, ready,
            i ? null : { elapsedMs: active },
            i ? { [tier]: { ActiveMs: active, Cold: cold } } : {}, ready + active + tail);
        assert.deepEqual(measure(ms).failed, []);
        assert.deepEqual(measure(ms+1).failed, [tier, 'complete']);
        assert.deepEqual(measure(ms-1, 1001).failed, ['overhead']);
    }
    const mixed = tierBudgets(clock, ready, {elapsedMs:9000},
        {L0:{ActiveMs:9000}, L4:{ActiveMs:20000, Cold:true}}, ready+21000, [
            {Tier:'L0',StartMs:0,ReleasedMs:9000}, {Tier:'L4',StartMs:0,ReleasedMs:20000}]);
    assert.deepEqual(mixed.profiles,{base:'cold', L0:'cold', L4:'cold'});
    assert.deepEqual(mixed.failed, []);
    const tiers = { L0: {ActiveMs: 9000}, L1: {ActiveMs: 10000} };
    const jobs = [{Tier:'L1',StartMs:5000,ReleasedMs:15000},{Tier:'L0',StartMs:0,ReleasedMs:9000}];
    const joint = tierBudgets(clock, ready, {elapsedMs:9000}, tiers, ready+16000, jobs);
    assert.deepEqual(joint.measured, {base:4000,L0:9000,L1:10000,overhead:5000});
    assert.deepEqual(tierBudgets('23:59:58,99', ready, {elapsedMs:9000}, tiers, ready+15000, jobs).failed,['base']);
    assert.throws(() => tierBudgets(clock,ready,null,tiers,ready+16000,jobs));
    assert.throws(() => tierBudgets(clock,ready,{elapsedMs:9000},tiers,ready+16000));
    assert.throws(() => tierBudgets(clock,ready,{elapsedMs:9000},tiers));
});

test('cold Windows 9x installation is measured without a tier or suite deadline', () => {
    const ready = new Date(2026, 0, 2, 0, 0, 4).getTime();
    const policy = {cold:{base:4000,L0:100,L1:100,L2:100,L3:100,L4:100},hot:{L5:180000}};
    const timers = new Map();
    const send = deadlines(0, (name,end)=>{timers.set(name,end);return name;},
        name=>timers.delete(name), assert.fail, policy);
    send(['cold',1,'L5']);
    send(['queue',4000,6]);
    send(['start',4000,'L5','setup']);
    send(['start',4000,'L2','wow']);
    assert.deepEqual([...timers],[['L2',4100]]);
    const tiers = {L5:{Cold:true,ActiveMs:1500000}};
    const measure = (units,leases,tail=1000) =>
        qualify('00:00:00.00',ready,units,tiers,ready+1500000+tail,leases,policy);
    const solo = measure(null);
    assert.deepEqual(solo.measured,{base:4000,L5:1500000,overhead:5000,complete:1505000});
    assert.deepEqual(solo.limits,{base:4000,overhead:5000});
    assert.deepEqual(solo.failed,[]);
    for (let i=0; i<5; i++) tiers['L'+i]={ActiveMs:100};
    const jobs = Object.entries(tiers).map(([Tier,row])=>({Tier,StartMs:0,ReleasedMs:row.ActiveMs}));
    assert.deepEqual(measure({elapsedMs:100},jobs).failed,[]);
    assert.deepEqual(measure({elapsedMs:101},jobs,1001).failed.sort(),['L0','overhead']);
    tiers.L5.Cold=false;
    assert.deepEqual(measure({elapsedMs:100},jobs).failed,['L5','complete']);
});

const gate = (Gate, StartMs, ElapsedMs, CleanupMs = 0) =>
    ({ Gate, StartMs, ElapsedMs, CleanupMs, Passed: true });

test('gate work includes cleanup and counts each wall interval once', () => {
    const result = gateTiming({ ElapsedMs: 18, Gates: [
        gate('c', 9, 3), gate('a', 2, 6, 1), gate('b', 5, 4, 2), gate('d', 6, 1), gate('e', 14, 0)
    ] });
    assert.deepEqual(result.byConcurrencyMs, { 0: 8, 1: 4, 2: 5, 3: 1 });
    assert.deepEqual(result.soloMs, { a: 3, c: 1 });
    assert.equal(result.workMs, 17);
    assert.equal(result.cleanupMs, 3);
    assert.equal(result.coveredMs, 10);
    assert.equal(result.overlapMs, 7);
    assert.equal(result.lastOverlapMs, 11);
});

test('incomplete retries keep failures and exclude earlier attempts', () => {
    const result = gateTiming([{ ...gate('old', 100, 50), PassedIn: 'prior' },
        { ...gate('current', 3, 4, 1), Passed: false }]);
    assert.equal(result.wallMs, null);
    assert.equal(result.lastEndMs, 8);
    assert.deepEqual(result.retained, ['old']);
    assert.deepEqual(result.failed, ['current']);
    assert.equal(result.executed, 1);
    assert.equal(result.workMs, 5);
});

test('invalid intervals and duplicate identities cannot inflate a report', () => {
    assert.throws(() => gateTiming([gate('a', 0, -1)]), /Invalid timing/);
    assert.throws(() => gateTiming([gate('a', 0, 1), gate('a', 3, 1)]), /repeated/);
    assert.throws(() => gateTiming({ ElapsedMs: 1, Gates: [gate('a', 0, 4)] }), /outside/);
});

test('delivery gaps and failed steps remain distinct from repeated work', () => {
    const result = deliveryTiming('test 10 3s exit=1\r\ntest 20 4s exit=0\n');
    assert.equal(result.spanSeconds, 14);
    assert.equal(result.gapSeconds, 7);
    assert.equal(result.stepSeconds, 7);
    assert.equal(result.steps[0].exit, '1');
    assert.throws(() => deliveryTiming('test 10 3s exit=1\ntest 12 1s exit=0'), /Overlapping/);
});

test('unit totals count executed cases and reject missing cases', () => {
    const suites = ['cpu-worker-spc386', 'addon', 'ctest', 'native-host'].map((name, i) =>
        ({ name, runs: 1, elapsedMs: i + 4, buildMs: 1, preparationMs: 1, executionMs: i + 1 }));
    const checkpoint = { passed: true, elapsedMs: 18, suites, cases: suites.map(() => ({ elapsedMs: 2 })) };
    const result = unitTiming(checkpoint);
    assert.equal(result.wallMs, 18);
    assert.equal(result.laneResidualMs, 4);
    assert.equal(result.caseWorkMs, 8);
    checkpoint.cases.pop();
    assert.throws(() => unitTiming(checkpoint), /count mismatch/);
    assert.equal(unitTiming({ ...checkpoint, passed: false }).passed, false);
});

test('a previous checkpoint cannot add work to a retry or a different layer', () => {
    const checkpoint = { fromLayer: 'all', suites: [], cases: [], elapsedMs: 123, passed: false };
    assert.equal(summarize(null, null, checkpoint).units.wallMs, 123);
    const retry = { FromLayer: 'C2', ElapsedMs: 1, Gates: [] };
    assert.throws(() => summarize(null, retry, checkpoint), /layer mismatch/);
    retry.Gates.push({ Gate: 'unit-tests', PassedIn: 'prior' });
    assert.equal(summarize(null, retry, checkpoint).units, null);
});

test('live deadlines exclude queue gaps and count concurrent leases only once', () => {
    const timers = new Map(), expired = [];
    const send = deadlines(0, (name, end) => { timers.set(name,end); return name; },
        name => timers.delete(name), name => expired.push(name),
        {hot:{L4:10}, cold:{base:4,L4:30}});
    assert.equal(timers.get('base'),4);
    send(['queue',4,6]);
    assert.deepEqual([...timers], [['Large',480000]]);
    send(['start',5,'L4','a']);
    send(['start',7,'L4','b']);
    send(['finish',9,'L4','a']);
    assert.equal(timers.get('L4'),15);
    send(['cold',10,'L4']);
    assert.equal(timers.get('L4'),35);
    send(['finish',11,'L4','b']);
    assert(!timers.has('L4'));
    send(['start',40,'L4','c']);
    assert.equal(timers.get('L4'),64);
    send(['finish',65,'L4','c']);
    assert.deepEqual(expired,['L4']);
});
