import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { observeDos, observer, stageDos } from './observe-private-dos.mjs';
import { requirePrivateDesktop, saveRuntimeManifest } from '../observation/runtime-package.mjs';

const started = performance.now();
const { PackageRoot, Driver, OutputRoot } = fixtureOptions(['PackageRoot', 'Driver', 'OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const probe = path.join(repo, 'build/.ninja/addon/compat95-tests/DOSVER.COM');
const exec = path.join(repo, 'build/.ninja/addon/compat95-exec-test/DOSEXEC.COM');
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const rows = [];
const baseline = new Map();
const names = ['CONTROL.COM', 'WIN.COM', 'VMM32.VXD', 'WININIT.EXE', 'CONAGENT.EXE'];
for (const mode of ['native', 'compat', 'duplicate']) {
    const log = path.join(out, mode);
    fs.mkdirSync(log);
    await stageDos(PackageRoot, [probe, exec], async (stage, binary) => {
        const drive = path.join(stage, 'drivec');
        const config = path.join(binary, 'CONFIG.NT');
        fs.mkdirSync(drive);
        fs.writeFileSync(path.join(stage, 'ntvdm64.ini'), '[Drives]\r\nC=' + drive + '\r\n', 'ascii');
        for (const name of names) {
            fs.copyFileSync(probe, path.join(stage, 'tests', name));
        }
        if (mode !== 'native') {
            const driver = path.join(binary, 'compat95.sys');
            fs.copyFileSync(Driver, driver);
            if (mode === 'duplicate') {
                const setver = path.join(binary, 'SETVER.EXE');
                fs.copyFileSync(path.join(repo, 'assets/release/SETVER.EXE'), setver);
                fs.appendFileSync(config, '\r\ndevice=' + setver + '\r\n', 'ascii');
            }
            fs.appendFileSync(config, '\r\ndevice=' + driver + ' /ROOT=' + stage + '\r\n', 'ascii');
        }
        fs.copyFileSync(config, path.join(log, 'CONFIG.NT'));
        saveRuntimeManifest(stage, path.join(log, 'components.json'));
        await observeDos(stage, binary, log, 'DOSEXEC.COM', { args: ['tests', ...names] });
        assert.match(fs.readFileSync(path.join(log, 'observer.txt'), 'utf8'), /^exit=0x00000000\r?$/m,
            'DOS version executor failed: ' + mode);

        assert.deepEqual(fs.readdirSync(drive).filter(name => /^VER.*\.BIN$/i.test(name)).sort(),
            names.map((_, index) => `VER${index + 1}.BIN`), 'Incomplete or unexpected DOS version records: ' + mode);
        for (const [index, name] of names.entries()) {
            const receipt = path.join(log, name + '.bin');
            fs.copyFileSync(path.join(drive, `VER${index + 1}.BIN`), receipt);
            const bytes = fs.readFileSync(receipt);
            assert(bytes.length === 34 && bytes.toString('ascii', 0, 4) === 'VER1', 'Invalid version record');
            const words = Array.from({ length: 15 }, (_, index) => bytes.readUInt16LE(4 + index * 2));
            const row = { mode, name, ah30: words.slice(0, 7), ax3306: words.slice(7, 14), presence: words[14] };
            writeJson(path.join(log, name + '.json'), row);
            if (mode === 'native') baseline.set(name, row);
            rows.push(row);
        }
    });
}
writeJson(path.join(out, 'observations.json'), rows);
for (const row of rows) {
    const reference = baseline.get(row.name);
    const label = row.mode + '/' + row.name;
    const ah30 = reference.ah30.slice();
    const ax3306 = reference.ax3306.slice();
    if (row.mode === 'compat' && row.name !== 'CONTROL.COM') {
        ah30[0] = row.name === 'CONAGENT.EXE' ? 0x0007 : 0x0a07;
        ax3306[1] = ah30[0];
    }
    assert.deepEqual(row.ah30, ah30, 'AH30 version/registers/FLAGS: ' + label);
    assert.deepEqual(row.ax3306, ax3306, 'AX3306 version/registers/FLAGS: ' + label);
    assert.equal(row.presence === 0, row.mode === 'compat', 'Provider presence: ' + label);
}
writeJson(path.join(out, 'result.json'), { passed: true, cases: rows.length, sessions: 3,
    elapsedMs: Math.round(performance.now() - started),
    probe: hashFile(probe), executor: hashFile(exec), driver: hashFile(Driver) });
console.log('PASS DOS version selection, registers/FLAGS and duplicate-provider rejection (' + rows.length + ' cases in 3 sessions)');
