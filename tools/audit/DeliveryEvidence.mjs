import assert from 'node:assert/strict';
import fs from 'node:fs';
import { clearBuildOutput } from '../build/Clear-BuildOutput.mjs';

const [, , action, root, digest] = process.argv;
assert.match(root, /^build\/(?:current\/delivery-[0-9]+|delivery-[a-z0-9][a-z0-9_-]*)$/);
const target = [root];
const rows = clearBuildOutput({ target, inventory: true });
const summary = rows.pop();
if (action === 'inspect') {
    console.log(JSON.stringify({summary, review: rows}, null, 2));
} else {
    assert.equal(action, 'clean');
    assert.equal(summary.InventorySha256, digest, 'Review the current inventory first');
    if (fs.existsSync(root + '/failed.txt'))
        assert.match(fs.readFileSync(root + '/failed.txt', 'utf8'), /^Restored and verified/);
    if (fs.existsSync(root + '/backup') && !fs.existsSync(root + '/failed.txt'))
        assert(fs.existsSync(root + '/synchronized.txt'), 'Keep rollback copies until delivery completes');
    const reason = 'Operator reviewed this exact delivery inventory after evidence extraction and process exit';
    const ownershipManifest = {
        targets: [{path: root, owner: root, inventorySha256: digest, reason}],
        reviewedFiles: rows.map(row => ({path: row.Path, sha256: row.Sha256, reason}))
    };
    console.log(clearBuildOutput({target, ownershipManifest, tasksExited: true, apply: true}));
}
