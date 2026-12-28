import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import path from 'node:path';
import { clearBuildOutput, prepareBuildCleanup, workspace } from '../build/Clear-BuildOutput.mjs';

const [, , action, root, digest, level, status, cmake] = process.argv;
const key = path.relative(workspace, root).replaceAll(path.sep, '/');
assert.equal(path.resolve(root).toLowerCase(), path.resolve(workspace, key).toLowerCase());
const standalone = action === 'standalone';
if (key === 'current/standalone-units') assert(standalone && level === 'small');
else assert.match(key, /^current\/delivery-[0-9]+$/);
const automatic = standalone || action === 'finish';
const target = [standalone && level !== 'small' ? key + '/Full' : key];
const directory = path.join(workspace, target[0]);
const read = name => fs.readFileSync(root + '/' + name, 'utf8').trim();
if (automatic) {
    if (standalone) assert(['small','medium','large','targeted'].includes(level) && status, 'Missing test outcome');
    assert.equal(read('run.txt'), digest);
    if (standalone && level !== 'small') {
        assert(fs.existsSync(root + '/published.txt'));
        for (const marker of ['passed', 'failed', 'synchronized'])
            assert(!fs.existsSync(root + '/' + marker + '.txt'), 'Protected delivery: ' + root);
        if (status !== '0' && !fs.existsSync(directory)) process.exit(0);
    }
    if (target[0] === key) {
        const allowed = new Set(['run.txt', 'Full']);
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
function review() {
    const rows = clearBuildOutput({ target, inventory: true });
    const inventoryMs = Math.round(performance.now() - started);
    const summary = rows.pop();
    if (action === 'inspect') {
        console.log(JSON.stringify({summary, review: rows}, null, 2));
        return;
    }
    if (!automatic) {
        assert.equal(action, 'clean');
        assert.equal(summary.InventorySha256, digest, 'Review the current inventory first');
    }
    if (automatic && (!standalone || status === '0')) {
        const selection = standalone ? level : read('level.txt');
        const report = fs.readFileSync(root + (selection === 'small' ? '/Full/unit-tests/checkpoint.json' : '/Full/timings.json'));
        const result = JSON.parse(report);
        const receipt = createHash('sha256').update(report).digest('hex');
        if (!standalone) {
            assert.equal(read('passed.txt'), selection + ' ' + receipt);
            const synchronized = read('synchronized.txt');
            assert.match(synchronized, /^[0-9a-f]{40}$/);
            console.log(synchronized, read('built.txt'), read('addons.txt'), read('times.txt'));
        }
        console.log(JSON.stringify({run: digest, selection, receipt, elapsed: result.ElapsedMs ?? result.elapsedMs,
            tiers: result.Tiers, gates: result.Gates?.map(g => [g.Gate, g.Passed, g.ElapsedMs]), cases: result.cases?.length}));
    }
    if (!standalone && fs.existsSync(root + '/failed.txt'))
        assert.match(fs.readFileSync(root + '/failed.txt', 'utf8'), /^Restored and verified/);
    else if (!standalone && fs.existsSync(root + '/backup'))
        assert(fs.existsSync(root + '/synchronized.txt'), 'Keep rollback copies until delivery completes');
    const reason = automatic ? 'Completed locked run ' + digest : 'Operator reviewed exact delivery inventory';
    const ownershipManifest = {
        targets: [{path: target[0], owner: root, inventorySha256: summary.InventorySha256, reason}],
        reviewedFiles: rows.map(row => ({path: row.Path, sha256: row.Sha256, reason}))
    };
    return {inventoryMs, apply: prepareBuildCleanup({target, ownershipManifest, tasksExited: true, apply: true})};
}

// Finish both read-only walks while the quota scan runs. Deletion still
// requires a successful scan and a final recheck of every member.
let plan;
try {
    plan = review();
} finally {
    if (quota) {
        const [exit] = await quota;
        assert.equal(exit, 0, 'Final storage check failed');
        console.log(JSON.stringify({quotaAndInventoryMs: Math.round(performance.now() - started)}));
    }
}
if (plan) {
    const {inventoryMs, apply} = plan;
    const cleanup = performance.now();
    const result = apply();
    console.log(result);
    if (standalone) console.log(JSON.stringify({inventoryMs, cleanupMs: Math.round(performance.now() - cleanup)}));
    assert(!fs.existsSync(directory), 'Residual output: ' + directory);
}
