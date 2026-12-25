// Probe the original driver's assembly step. It does not qualify a desktop.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { withPhysicalRuntimeStage, runtimePackageUsers, requirePrivateDesktop } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, DosRoot, Kit, RunRoot } =
    fixtureOptions(['PackageRoot', 'Observer', 'DosRoot', 'Kit', 'RunRoot']);
const observer = fs.realpathSync(Observer);
const snapshot = path.join(path.dirname(observer), 'console-live-snapshot.exe');
const actions = [
    [/C:\\>$/, 'cd kit\r'],
    [/C:\\KIT>$/, 'setup /Q C:\\WINDOWS1 SYSTEM.DRV KEYBUS.DRV MOUSE.DRV EGAHIRES.DRV SOUND.DRV COMM.DRV HIFONTS.FON\r'],
    [/writing the Windows startup files[\s\S]*C:\\WINDOWS1\\ directory\.[\s\S]*C:\\KIT>$/i, 'c:\\end.com\r']
];

await withEvidence('setup101', RunRoot, async logs => {
    requirePrivateDesktop(observer, path.join(logs, 'environment.txt'));
    assert.equal(hashFile(path.join(Kit, 'SETUP.EXE')), 'AFC04027F24815D5B89B09094C5A116D9D8E77D144889FB4BC64F8BDBD073257');
    await withPhysicalRuntimeStage(fs.realpathSync(PackageRoot), observer, async (stage, bin) => {
        const cwd = path.join(stage, 'BOOT');
        const drive = path.join(cwd, 'C');
        const report = path.join(logs, 'boot.txt');
        fs.mkdirSync(drive, { recursive: true });
        for (const file of ['VDMBOOT.COM','VDMFAT.DLL'])
            fs.copyFileSync(path.join(repo, 'assets/release', file), path.join(cwd, file));
        for (const file of ['COMMAND.COM','IO.SYS','MSDOS.SYS'])
            fs.copyFileSync(path.join(DosRoot, file), path.join(drive, file));
        fs.writeFileSync(path.join(drive, 'CONFIG.SYS'), 'FILES=16\r\nBUFFERS=8\r\n');
        fs.writeFileSync(path.join(drive, 'AUTOEXEC.BAT'), '@echo off\r\nprompt $p$g\r\necho on\r\n');
        fs.writeFileSync(path.join(drive, 'END.COM'), Buffer.from('b40dcd21b80753bb0100b90300cd15cd19', 'hex'));
        fs.cpSync(Kit, path.join(drive, 'KIT'), { recursive: true });
        let done = false, step = 0;
        const task = runOwned(observer, [path.join(bin, 'run16.exe'), cwd, report, '--id=' + process.pid,
            'VDMBOOT.COM', drive, '--dedicated-console', '--observation-timeout-ms', '45000'], {
            cwd, stdout: report + '.out', stderr: report + '.err', timeout: 60000,
            env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1',
                MVDM_OBSERVER_SERIAL_NTVDM: path.join(bin, 'ntvdm.exe') }
        }).finally(() => done = true);
        try {
            while (!done && step < actions.length) {
                await delay(250);
                const row = runtimePackageUsers(observer, stage).split(/\r?\n/).find(l => /\\ntcon.exe$/i.test(l));
                if (!row) continue;
                const pid = row.split('\t')[0];
                const screen = path.join(logs, 'step' + step + '.txt');
                execFileSync(snapshot, [pid, screen], { windowsHide: true });
                const text = fs.readFileSync(screen, 'utf8').replace(/^\d+\|/gm, '').trim();
                const [ready, keys] = actions[step];
                if (!ready.test(text)) continue;
                execFileSync(snapshot, [pid, screen, 'setup-keys', keys], { windowsHide: true });
                step++;
            }
        } finally {
            assert.equal((await task).exit, 0);
        }
        assert.equal(step, actions.length);
        assert.match(fs.readFileSync(report, 'utf8'), /^exit=0x00000000$/m);
        const installed = path.join(drive, 'WINDOWS1');
        for (const file of ['WIN.COM','WIN.INI','WIN100.BIN','WIN100.OVL','WINOLDAP.GRB'])
            assert(fs.statSync(path.join(installed, file)).size > 0);
        console.log('Native assembly only', fs.readdirSync(installed));
        console.log(fs.readFileSync(path.join(installed, 'WIN.INI'), 'latin1').match(/^run=.*$/im)?.[0]);
    });
});
