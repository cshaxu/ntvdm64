import assert from 'node:assert/strict';
import { spawnSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { inspectMouseDriver } from './audit-mouse-driver.mjs';

const { BuildRoot, Family } = fixtureOptions(['BuildRoot', 'Family']);
const families = {
    win101: ['M101TEST.COM', 'M101REAL.COM'],
    win31: ['M31TEST.COM', 'M31REENT.COM', 'M31PM.COM', 'M31REAL.COM', 'M31CTX.COM',
        'M31WIN.EXE', 'M31SWAP.EXE', 'M31ALOC.EXE', 'M31VM.EXE', 'M31VMCTL.EXE',
        'M31CHLD.COM', 'M31VXD.COM', 'M31OWNR.EXE', 'M31CTRL.EXE']
};
assert(Family === 'all' || Object.hasOwn(families, Family), 'Use win101, win31 or all');
const build = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const addonCommand = path.join(repo, 'tools/build-addon.cmd');
const cache = path.join(repo, 'build/.ninja/addon');
const inputs = [];
for (const family of Family === 'all' ? Object.keys(families) : [Family]) {
    const target = family === 'win101' ? 'mouse101' : 'mouse30';
    const command = cmdLine(addonCommand, [target + '-tests']);
    const log = path.join(build, family + '-build');
    const result = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command], {
        timeout: 120000, windowsVerbatimArguments: true, stdout: log + '.stdout', stderr: log + '.stderr'
    });
    writeJson(log + '.json', { ...result, command });
    assert.equal(result.exit, 0, target + ' fixture build failed');
    for (const name of families[family]) {
        const image = name.endsWith('.COM') ? path.join(repo, 'assets/test/dos', name)
            : path.join(cache, target + '-' + name, name);
        fs.copyFileSync(image, path.join(build, name), fs.constants.COPYFILE_EXCL);
        inputs.push({ name, sha256: hashFile(image) });
    }
}
const driver = path.join(build, 'MOUSE.DRV');
fs.copyFileSync(path.join(cache, 'mouse/MOUSE.DRV'), driver, fs.constants.COPYFILE_EXCL);
const audit = inspectMouseDriver(driver);
assert.equal(audit.neOffset, 0x400);
assert.equal(audit.neVersion, 0);
assert.equal(audit.neFlags, 0x8001);
assert.equal(audit.automaticDataSegment, 2);
assert.deepEqual(audit.segments.map(segment => segment.flags), [0x0140, 0x0041]);
assert.deepEqual(audit.imports, []);
assert.deepEqual(audit.entries.map(entry => [entry.ordinal, entry.segment]), [[1, 1], [2, 1], [3, 1], [4, 1], [8, 1]]);
assert(audit.residentNames.some(row => row.name === 'WEP' && row.ordinal === 8), 'Missing cleanup export');
const assembler = spawnSync('nasm.exe', ['-v'], { encoding: 'utf8', timeout: 10000 });
if (assembler.error) throw assembler.error;
assert.equal(assembler.status, 0, 'NASM version query failed');
const source = path.join(repo, 'src/addon/mouse-drv/mouse.asm');
writeJson(path.join(build, 'contract.json'), audit);
writeJson(path.join(build, 'build.json'), {
    kind: 'guest mouse build and NE structure',
    families: Family, source, sourceSha256: hashFile(source), assemblerVersion: assembler.stdout.trim(),
    driver, driverSha256: audit.sha256, inputs, contract: audit
});
console.log('PASS unified mouse driver NE contract and ' + inputs.length + ' guest fixtures');
