import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo, runOwned } from '../../support/fixture-process.mjs';
import { assertWowReplyPayload } from '../../support/wow-reply-payload.mjs';

// Independent Windows reference results require no guest or staged product.
export async function nativeMessages(root) {
    fs.mkdirSync(root);
    const cache = path.join(repo, 'build/.ninja');
    for (const arch of ['x86', 'x64']) {
        const capture = {};
        const result = await runOwned(path.join(cache, 'fixtures-' + arch, 'message-probes/MSGDEATH.exe'), [], { cwd: root, capture, timeout: 30000 });
        assert.equal(result.exit, 0);
        for (const locality of ['same', 'cross']) {
            assert.match(capture.stdout, new RegExp('^case=' + locality + ' bits=' + (arch === 'x86' ? 32 : 64) +
                ' status=1 error=0 result=447A007C destroyed=1\\r?$', 'm'));
        }
    }
    for (const flag of ['', '--timeout', '--bad-reply']) {
        const report = path.join(root, 'payload' + flag + '.bin');
        const native = path.join(cache, 'fixtures-x86/wow-reply-payload.exe');
        const result = await runOwned(native, flag ? [report, flag] : [report],
            { cwd: root, timeout: 30000, stdout: report + '.log' });
        if (flag === '--bad-reply') {
            assert.equal(result.exit, 1);
            const bytes = fs.readFileSync(report);
            assert.equal(bytes.length, 84);
            assert.equal(bytes.toString('ascii', 0, 4), 'RPLY');
            assert(bytes.readUInt32LE(4));
            assert.deepEqual([28, 32, 40].map(o => bytes.readUInt32LE(o)), [0x447a0052, 0, 1]);
            assert.throws(() => assertWowReplyPayload(bytes, { native: true }));
        } else {
            assert.equal(result.exit, 0);
            assertWowReplyPayload(fs.readFileSync(report), { native: true, timeout: flag === '--timeout' });
        }
    }
}
