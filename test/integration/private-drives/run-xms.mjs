import { ownedDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { observer, stageDos } from './observe-private-dos.mjs';

const { PackageRoot, Driver, OutputRoot } = fixtureOptions(['PackageRoot', 'Driver', 'OutputRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const probe = path.join(repo, 'build/.ninja/addon/w9xcore-sys-xms-test/XMS.COM');
for (const kib of [15360, 49152]) {
    const log = path.join(out, String(kib));
    fs.mkdirSync(log);
    await stageDos(PackageRoot, [probe], async (stage, bin) => {
        const drive = path.join(stage, 'drivec');
        const cwd = path.join(stage, 'tests');
        fs.mkdirSync(drive);
        fs.writeFileSync(path.join(stage, 'ntvdm64.ini'), '[Drives]\r\nC=' + drive + '\r\n');
        const config = path.join(bin, 'CONFIG.NT');
        const driver = path.join(bin, 'W9XCORE.SYS');
        fs.copyFileSync(Driver, driver);
        fs.appendFileSync(config, '\r\ndevice=' + driver + ' /ROOT=C:\\WINDOWS\r\n');
        const pif = path.join(cwd, 'XMSCASE.PIF');
        const create = await runOwned(path.join(repo, 'assets/release/PIF.EXE'), ['create', pif,
            '--title', 'XMS', '--program', path.join(cwd, 'XMS.COM'), '--directory', cwd, '--arguments', ' ',
            '--config', config, '--autoexec', path.join(bin, 'AUTOEXEC.NT'), '--close-on-exit',
            '--w386-max-xms', String(kib), '--w386-flags', '0x1003', '--nt31-flags', '1'],
            { stdout: path.join(log, 'pif.log'), stderr: path.join(log, 'pif.err'), timeout: 10000 });
        assert.equal(create.exit, 0);
        const report = path.join(log, 'observer.txt');
        const result = await runOwned(observer, [path.join(bin, 'run16.exe'), cwd, report, '--wait', pif,
            '--observation-timeout-ms', '30000'], { cwd: stage, timeout: 45000,
            stdout: path.join(log, 'observer.log'), stderr: path.join(log, 'observer.err'),
            env: { ...process.env, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32'),
                ...ownedDesktop } });
        assert.equal(result.exit, 0);
        assert.match(fs.readFileSync(report, 'utf8'), /^exit=0x00000000\r?$/m);
        const data = fs.readFileSync(path.join(drive, 'XMS.BIN'));
        const rows = [];
        for (let i = 0; i < data.length; i += 14) {
            rows.push({ fn: data[i], ax: data.readUInt32LE(i + 1), bl: data[i + 5],
                cx: data.readUInt32LE(i + 6), dx: data.readUInt32LE(i + 10) });
        }
        writeJson(path.join(log, 'records.json'), rows);
        let pos = 0;
        function check(fn, status, error = 0) {
            const row = rows[pos++];
            assert.equal(row.fn, fn);
            assert.equal(row.ax & 0xffff, status);
            if (!status) assert.equal(row.bl, error);
        }
        function query(largest, total) {
            const old = rows[pos++], ext = rows[pos++];
            const error = total ? 0 : 0xa0;
            assert.deepEqual([old.fn, old.ax & 0xffff, old.dx & 0xffff, old.bl], [8, largest, total, error]);
            assert.deepEqual(ext, { fn: 0x88, ax: largest, bl: error, cx: (kib + 1024) * 1024 - 1, dx: total });
        }
        const free = rows[0].dx & 0xffff;
        assert(free > 2048 && free <= kib - 64);
        query(free, free);
        check(0x89, 1);
        check(0x89, 1);
        check(0x0a, 1);
        query(free - 2048, free - 1024);
        check(0x89, 0, 0xa0);
        check(0x89, 1);
        check(0x0a, 1);
        check(0x0a, 1);
        query(free, free);
        check(0x89, 1);
        query(0, 0);
        check(0x89, 0, 0xa0);
        check(0x0a, 1);
        query(free, free);
        assert.equal(pos, rows.length);
    });
}
writeJson(path.join(out, 'result.json'), { passed: true, driver: hashFile(Driver), probe: hashFile(probe) });
console.log('PASS COMPAT95 XMS fragmentation, exhaustion, bounds and reuse at 15 and 48 MiB');
