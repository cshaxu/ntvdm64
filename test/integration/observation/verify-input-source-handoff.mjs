import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildUnitGroups } from '../../support/unit/unit-targets.mjs';
import { freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const root = freshEvidence('LogRoot');
const exe = path.join(repo, 'build/.ninja/msvc-x64-release/frontend/console-channel-lifetime-test.exe');
await buildUnitGroups([{ architecture: 'x64', graph: 'frontend', target: path.basename(exe) }], root, []);
const image = hashFile(exe);
const owner = ['SOURCE_OWNER'];
const cases = {
    consumed: ['SOURCE_HANDOFF'], unread: ['SOURCE_HANDOFF', 'SOURCE_UNREAD'],
    owner, returned: [...owner, 'SOURCE_RETURNED'], repeat: [...owner, 'SOURCE_REPEAT_RETURN'],
    late: [...owner, 'SOURCE_LATE_RETURN'], late_unread: [...owner, 'SOURCE_LATE_UNREAD'],
    late_neutral: [...owner, 'SOURCE_LATE_NEUTRAL'], window_owner: ['SOURCE_WINDOW_OWNER'],
    no_return: [...owner, 'SOURCE_NO_RETURN'], live_repeat: [...owner, 'SOURCE_LIVE_HISTORY'],
    receipt: ['INPUT_RECEIPT'], compact: ['INPUT_COMPACTION'], mixed: ['INPUT_MIXED_SOURCES']
};
const key = flag => 'MVDM_TEST_' + flag;
const keys = new Set(Object.values(cases).flat().map(key));
const baseEnv = Object.fromEntries(Object.entries(process.env).filter(([name]) => !keys.has(name.toUpperCase())));
const rows = [];
try {
    for (const [name, flags] of Object.entries(cases)) {
        const env = { ...baseEnv, ...Object.fromEntries(flags.map(flag => [key(flag), '1'])) };
        const report = path.join(root, name + '.txt');
        const result = await runOwned(exe, ['--private-desktop-full', report], { cwd: root, env, timeout: 60000,
            stdout: path.join(root, name + '.stdout.txt'), stderr: path.join(root, name + '.stderr.txt') });
        rows.push({ name, report, ...result });
        assert.equal(result.exit, 0, 'Input-source handoff failed: ' + report);
        assert(fs.existsSync(report), 'Input-source handoff report missing: ' + report);
    }
    assert.equal(hashFile(exe), image, 'Input fixture changed while cases ran');
} finally {
    writeJson(path.join(root, 'result.json'), { runner: process.pid, image, cases: rows });
}
console.log('PASS input-source handoff, returns and retirement controls');
