import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import path from 'node:path';
import { clearBuildOutput, prepareBuildCleanup, workspace } from '../build/Clear-BuildOutput.mjs';
import { tierBudgets } from './DeliveryTiming.mjs';

const [, , action, root, digest, level, status, cmake, clock, unitSummary, profile] = process.argv;
let timing;
const key = path.relative(workspace, root).replaceAll(path.sep, '/');
assert.equal(path.resolve(root).toLowerCase(), path.resolve(workspace, key).toLowerCase());
const standalone = action === 'standalone';
const releaseTest = key === 'current/standalone-tests';
if (releaseTest) assert(standalone && level !== 'small' && digest === 'standalone');
else if (key === 'current/standalone-units') assert(standalone && level === 'small');
else assert.match(key, /^current\/delivery-[0-9]+$/);
const automatic = standalone || action === 'finish';
const memory = standalone && key === 'current/standalone-units' && !fs.existsSync(root);
const target = [standalone && !releaseTest && level !== 'small' ? key + '/Full' : key];
const directory = path.join(workspace, target[0]);
const read = name => fs.readFileSync(root + '/' + name, 'utf8').trim();
if (standalone && status !== '0' && process.env.NTVDM_TEST_BATCH) {
    const { retireInterruptedSlots } = await import('../../test/support/output-path.mjs');
    retireInterruptedSlots(process.env.NTVDM_TEST_BATCH);
}
if (automatic) {
    if (standalone) assert(['small','medium','large','targeted'].includes(level) && status, 'Missing test outcome');
    if (key !== 'current/standalone-units') assert.equal(read('run.txt'), digest);
    if (standalone && !releaseTest && level !== 'small') {
        assert(fs.existsSync(root + '/published.txt'));
        for (const marker of ['passed', 'failed', 'synchronized'])
            assert(!fs.existsSync(root + '/' + marker + '.txt'), 'Protected delivery: ' + root);
        if (status !== '0' && !fs.existsSync(directory)) process.exit(0);
    }
    if (!memory && target[0] === key) {
        const allowed = new Set(['run.txt', 'Full']);
        if (releaseTest) for (const name of ['cache','package']) allowed.add(name);
        if (!standalone) for (const name of [
            'addons','backup','cache','package','addons.txt','built.txt','inputs.txt','level.txt',
            'passed.txt','paths.txt','published.txt','subject.txt','synchronized.txt','times.txt','retry-source.txt'
        ]) allowed.add(name);
        for (const name of fs.readdirSync(root))
            assert(allowed.has(name) || (!standalone && /^attempt-[1-9]\d*$/.test(name)), 'Unexpected delivery input: ' + name);
    }
}
const started = performance.now();
const quota = standalone && cmake && once(spawn(cmake,
    ['-DFINAL_CHECK=ON', '-DCONCURRENT_INVENTORY=ON', '-P', 'tools/build/TempPolicy.cmake'],
    { windowsHide: true, stdio: 'inherit' }), 'close');
let inventoryMs;
function review(rows) {
    inventoryMs = Math.round(performance.now() - started);
    const summary = rows.pop();
    if (!automatic) {
        assert.equal(action, 'clean');
        assert.equal(summary.InventorySha256, digest, 'Review the current inventory first');
    }
    if (automatic && (!standalone || status === '0')) {
        const selection = standalone ? level : read('level.txt');
        const report = (standalone && unitSummary) || fs.readFileSync(root + (selection === 'small' ? '/Full/unit-tests/checkpoint.json' : '/Full/timings.json'));
        const result = JSON.parse(report);
        if (standalone && clock) {
            const units = selection === 'small' ? result : result.Tiers?.L0
                ? result.Units ?? JSON.parse(fs.readFileSync(root + '/Full/unit-tests/checkpoint.json', 'utf8')) : null;
            timing = () => tierBudgets(clock, result.QueueReadyMs ?? result.queueReadyMs, units, result.Tiers,
                Date.now(), result.Leases, profile);
        }
        const receipt = createHash('sha256').update(report).digest('hex');
        if (!standalone) {
            assert.equal(read('passed.txt'), selection + ' ' + receipt);
            const synchronized = read('synchronized.txt');
            assert.match(synchronized, /^[0-9a-f]{40}$/);
            console.log(synchronized, read('built.txt'), read('addons.txt'), read('times.txt'));
        }
        console.log(JSON.stringify({run: digest, selection, receipt, elapsed: result.ElapsedMs ?? result.elapsedMs,
            tiers: result.Tiers, gates: result.Gates?.map(g => [g.Gate, g.Passed, g.ElapsedMs]), cases: result.selected ?? result.cases?.length}));
    }
    if (!standalone && fs.existsSync(root + '/failed.txt'))
        assert.match(fs.readFileSync(root + '/failed.txt', 'utf8'), /^Restored and verified/);
    else if (!standalone && fs.existsSync(root + '/backup'))
        assert(fs.existsSync(root + '/synchronized.txt'), 'Keep rollback copies until delivery completes');
    if (standalone && status !== '0') {
        const full = path.join(root, 'Full');
        const files = (fs.existsSync(full) ? fs.readdirSync(full, {recursive:true, withFileTypes:true}) : [])
            .filter(entry => entry.isFile() && /^(?:failure-.*\.txt|.*\.failure\.json|timings\.json|checkpoint\.json)$/.test(entry.name));
        if (files.length) {
            const dir = fs.mkdtempSync(path.join(workspace, 'current', 'failed-test-'));
            for (const file of files) {
                const source = path.join(file.parentPath,file.name);
                const dest = path.join(dir,path.relative(full,source));
                fs.mkdirSync(path.dirname(dest),{recursive:true});
                fs.copyFileSync(source,dest,fs.constants.COPYFILE_EXCL);
            }
            console.error('Failure evidence',dir);
        }
    }
    if (memory) return;
    const reason = automatic ? 'Completed locked run ' + digest : 'Operator reviewed exact delivery inventory';
    return {
        targets: [{path: target[0], owner: root, inventorySha256: summary.InventorySha256, reason}],
        reviewedFiles: rows.map(row => ({path: row.Path, sha256: row.Sha256, reason}))
    };
}

// Review a single inventory while the quota scan runs. Deletion still
// requires a successful scan and a final recheck of every member.
let result, cleanup;
async function permit() {
    const [exit] = await quota;
    assert.equal(exit, 0, 'Final storage check failed');
    console.log(JSON.stringify({quotaAndReviewMs: Math.round(performance.now() - started)}));
    cleanup = performance.now();
}
try {
    if (memory) {
        if (quota) await permit();
        if (status === '0') {
            assert(unitSummary, 'Missing unit result');
            review([]);
            checkBudget();
        }
    } else if (action === 'inspect') {
        const rows = clearBuildOutput({ target, inventory: true });
        console.log(JSON.stringify({summary: rows.pop(), review: rows}, null, 2));
    } else {
        const plan = prepareBuildCleanup({target, standalone, ownershipManifest: review, tasksExited: true, apply: true});
        cleanup = performance.now();
        result = await plan(standalone, quota ? permit : undefined);
    }
} finally {
    if (quota) await quota;
}
if (result) {
    console.log(result);
    if (standalone) console.log(JSON.stringify({inventoryMs, cleanupMs: Math.round(performance.now() - cleanup)}));
    assert(!fs.existsSync(directory), 'Residual output: ' + directory);
    checkBudget();
}
function checkBudget() {
    if (!timing) return;
    const budget = timing();
    console.log(JSON.stringify({tierBudgetMs: budget}));
    if (budget.failed.length) assert.fail('Test budget exceeded: ' + budget.failed.join(', '));
}
