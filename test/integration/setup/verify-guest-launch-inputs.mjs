import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const drivers = ['w9xcore.386', 'w9xcore.sys', 'w9xtimer.386', 'W9XTIMER.DLL', 'w9xlfn.386', 'W9XLFN.DLL', 'W9XFAT.SYS', 'W9XFAT.DLL'];
const enhanced = ['INSIGNIA.386', 'MLTITASK.386'];
const helper = path.join(repo, 'build/.ninja/build-tools/prepare-test-inputs.cmd');
assert(fs.statSync(helper).isFile(), 'Existing prepare-test-inputs helper is required');
const evidence = fs.mkdtempSync(path.join(repo, 'build/select95-'));
const at = name => path.join(evidence, name);
const release = at('assets/release');
const selector = at('test/integration/setup/select-guest-launch.cmd');
const tmp = fs.realpathSync('O:/tmp');
for (const dir of ['tools/win95-setup', 'tools/common', 'test/integration/setup', 'assets/release'])
    fs.mkdirSync(at(dir), { recursive: true });
fs.copyFileSync(path.join(repo, 'test/integration/setup/select-guest-launch.cmd'), selector);
fs.copyFileSync(helper, at('test/integration/setup/prepare-test-inputs.cmd'));
fs.writeFileSync(at('tools/common/drvcfg.cmd'), 'fixture driver config\r\n');
// The copied launcher ends at the preparation boundary.
fs.writeFileSync(at('tools/win95-setup/WIN.CMD'), '@echo off\r\nexit /b 0\r\n');
const published = name => fs.writeFileSync(path.join(release, name), 'published:' + name);
for (const name of [...drivers, 'PIF.EXE', 'INI.EXE', 'KRNLEXEC.SYS', 'LOCALE.EXE', 'NLSSET.COM']) published(name);

const rows = [];
for (const name of ['success', ...drivers, 'wrong-owner']) {
    const task = at(name);
    fs.mkdirSync(task);
    const dest = fs.mkdtempSync(path.join(tmp, 'sel95-'));
    const patch = path.join(dest, 'PATCH');
    const missing = drivers.includes(name);
    function assertOwnedTemp() {
        assert.equal(fs.realpathSync(dest).toLowerCase(), dest.toLowerCase(), 'Test copy identity changed');
        assert.equal(path.dirname(dest), tmp, 'Test copy must be directly under the authorized scratch folder');
    }
    try {
        assertOwnedTemp();
        fs.mkdirSync(patch);
        fs.writeFileSync(path.join(dest, '.ntvdm64-guest-owner'), name === 'wrong-owner' ? evidence : task, 'ascii');
        for (const file of [...drivers, ...enhanced]) fs.writeFileSync(path.join(patch, file), 'existing:' + file, 'ascii');
        if (missing) fs.unlinkSync(path.join(release, name));
        const result = await runOwned(process.env.ComSpec || 'cmd.exe',
            ['/d', '/v:off', '/s', '/c', cmdLine(selector, [dest, task, '95', '0', '1', 'install'])],
            { stdout: path.join(task, 'output.txt'), stderr: path.join(task, 'error.txt'),
                windowsVerbatimArguments: true, timeout: 30000 });
        if (name === 'success') {
            assert.equal(result.exit, 0);
            for (const file of drivers) assert.equal(hashFile(path.join(patch, file)), hashFile(path.join(release, file)), file);
        } else {
            assert([1, 2].includes(result.exit), name + ': expected normal preparation refusal');
            assert(!fs.existsSync(path.join(task, 'selector')), 'Must fail before launcher selection');
        }
        for (const file of enhanced) assert.equal(fs.readFileSync(path.join(patch, file), 'ascii'), 'existing:' + file);
        if (name === 'wrong-owner') for (const file of drivers)
            assert.equal(fs.readFileSync(path.join(patch, file), 'ascii'), 'existing:' + file);
        rows.push({ case: name, exit: result.exit, pass: true });
    } finally {
        if (missing) published(name);
        assertOwnedTemp();
        fs.rmSync(dest, { recursive: true });
    }
}
writeJson(at('result.json'), { cases: rows, selector_sha256: hashFile(selector).toLowerCase(),
    helper_sha256: hashFile(helper).toLowerCase(), scope: 'owned-copy preparation with explicit launcher double, no guest launch' });
console.log('PASS ' + rows.length + ' cases: ' + evidence);
