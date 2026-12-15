import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { observeDos, observer, stageDos } from './observe-private-dos.mjs';
import { requirePrivateDesktop, saveRuntimeManifest } from '../observation/runtime-package.mjs';

const started = performance.now();
const { PackageRoot, Driver, OutputRoot } = fixtureOptions(['PackageRoot', 'Driver', 'OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const probe = path.join(repo, 'build/.ninja/addon/w9xcore-sys-tests/DOSVER.COM');
const exec = path.join(repo, 'build/.ninja/addon/w9xcore-sys-exec-test/DOSEXEC.COM');
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const rows = [];
const baseline = new Map();
const names = ['CONTROL.COM', 'WIN.COM', 'VMM32.VXD', 'WININIT.EXE', 'CONAGENT.EXE'];
const images = new Map([
    ['win95', ['W4', 0x0400, 0x0007]],
    ['win98', ['W4', 0x040a, 0x0a07]],
    ['me-first', ['W3', 0x045a, 0x0008]],
    ['me-restart', ['W4', 0x045a, 0x0008]],
    ['truncated', ['W4', 0x045a, 0x0a07]],
    ['unknown', ['XX', 0x045a, 0x0a07]],
]);
const modes = ['native', 'compat', 'duplicate', ...images.keys()];
for (const mode of modes) {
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
            const driver = path.join(binary, 'w9xcore.sys');
            fs.copyFileSync(Driver, driver);
            if (mode === 'duplicate') {
                const setver = path.join(binary, 'SETVER.EXE');
                fs.copyFileSync(path.join(repo, 'assets/release/SETVER.EXE'), setver);
                fs.appendFileSync(config, '\r\ndevice=' + setver + '\r\n', 'ascii');
            }
            if (images.has(mode)) {
                const [magic, version] = images.get(mode);
                const system = path.join(drive, 'WINDOWS', 'SYSTEM');
                fs.mkdirSync(system, { recursive: true });
                const header = Buffer.alloc(0x104);
                header.write('MZ');
                header.writeUInt32LE(0x100, 0x3c);
                header.write(magic, 0x100);
                header.writeUInt16LE(version, 0x102);
                fs.writeFileSync(path.join(system, 'VMM32.VXD'), mode === 'truncated' ? header.subarray(0, -1) : header);
            }
            fs.appendFileSync(config, '\r\ndevice=' + driver + ' /ROOT=C:\\WINDOWS\r\n', 'ascii');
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
    const active = row.mode === 'compat' || images.has(row.mode);
    if (active && row.name !== 'CONTROL.COM') {
        ah30[0] = row.name === 'CONAGENT.EXE' ? 0x0007 : (images.get(row.mode)?.[2] ?? 0x0a07);
        ax3306[1] = ah30[0];
    }
    assert.deepEqual(row.ah30, ah30, 'AH30 version/registers/FLAGS: ' + label);
    assert.deepEqual(row.ax3306, ax3306, 'AX3306 version/registers/FLAGS: ' + label);
    assert.equal(row.presence === 0, active, 'Provider presence: ' + label);
}
writeJson(path.join(out, 'result.json'), { passed: true, cases: rows.length, sessions: modes.length,
    elapsedMs: Math.round(performance.now() - started),
    probe: hashFile(probe), executor: hashFile(exec), driver: hashFile(Driver) });
console.log('PASS DOS version selection, registers/FLAGS and duplicate-provider rejection (' + rows.length + ' cases in ' + modes.length + ' sessions)');
