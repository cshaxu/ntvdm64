import assert from 'node:assert/strict';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { clearBuildOutput } from '../build/Clear-BuildOutput.mjs';

const [, , action, root, digest, level, status] = process.argv;
assert.match(root, /^build\/(?:current\/delivery-[0-9]+|delivery-[a-z0-9][a-z0-9_-]*)$/);
const standalone = action === 'standalone';
const automatic = standalone || action === 'finish';
const target = [standalone && level !== 'small' ? root + '/Full' : root];
const read = name => fs.readFileSync(root + '/' + name, 'utf8').trim();
if (automatic) {
    if (standalone) assert(['small','medium','large'].includes(level) && status, 'Missing test outcome');
    if (root.startsWith('build/current/')) assert.equal(read('run.txt'), digest);
    else assert.equal(root, 'build/delivery-' + digest);
    if (standalone && level !== 'small') {
        assert(fs.existsSync(root + '/published.txt'));
        for (const marker of ['passed', 'failed', 'synchronized'])
            assert(!fs.existsSync(root + '/' + marker + '.txt'), 'Protected delivery: ' + root);
        if (status !== '0' && !fs.existsSync(target[0])) process.exit(0);
    }
    if (target[0] === root) {
        const allowed = new Set(['run.txt', 'Full']);
        if (!standalone) for (const name of [
            'addons','backup','cache','package','addons.txt','built.txt','inputs.txt','level.txt',
            'passed.txt','paths.txt','published.txt','subject.txt','synchronized.txt','times.txt','retry-source.txt'
        ]) allowed.add(name);
        for (const name of fs.readdirSync(root))
            assert(allowed.has(name) || (!standalone && /^attempt-[1-9]\d*$/.test(name)), 'Unexpected delivery input: ' + name);
    }
}
const rows = clearBuildOutput({ target, inventory: true });
const summary = rows.pop();
if (action === 'inspect') {
    console.log(JSON.stringify({summary, review: rows}, null, 2));
} else {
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
            assert.match(read('synchronized.txt'), /^[0-9a-f]{40}$/);
            console.log(read('synchronized.txt'), read('built.txt'), read('addons.txt'), read('times.txt'));
        }
        console.log(JSON.stringify({run: digest, selection, receipt, elapsed: result.ElapsedMs ?? result.elapsedMs,
            gates: result.Gates?.map(g => [g.Gate, g.Passed, g.ElapsedMs]), cases: result.cases?.length}));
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
    console.log(clearBuildOutput({target, ownershipManifest, tasksExited: true, apply: true}));
    assert(!fs.existsSync(target[0]), 'Residual output: ' + target[0]);
}
