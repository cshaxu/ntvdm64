import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

const [stage, ...args] = process.argv.slice(2);
const optional = {
    stage1: ['Command', 'RequirePreparedTarget'],
    stage2: ['ReadyFile']
};
assert(Object.hasOwn(optional, stage), 'Use stage1 or stage2');
const options = fixtureOptions(stage === 'stage1' ? ['CaseRoot', 'Prepared', 'Mouse'] : ['CaseRoot'], optional[stage], args);
const root = fs.realpathSync(options.CaseRoot);
const drive = path.join(root, 'retained-drivec');
const evidence = buildOwnedPath(path.join(root, 'verified-' + stage + '.json'));
const artifact = name => path.join(drive, name);
const text = name => fs.readFileSync(name, 'utf8').replace(/^\uFEFF/, '');
const log = () => text(artifact('SETUPLOG.TXT')).split(/\r?\n/);
const identity = name => ({ path: name, sha256: hashFile(artifact(name)), bytes: fs.statSync(artifact(name)).size });

function verifyStageOne() {
    assert(options.RequirePreparedTarget === undefined || ['0', '1'].includes(options.RequirePreparedTarget),
        'RequirePreparedTarget must be 0 or 1');
    const preparedTarget = options.RequirePreparedTarget === '1';
    const stopped = text(path.join(root, 'stage.txt')).trim();
    assert(stopped && !fs.existsSync(stopped), 'Requires a stopped case with removed runtime stage');
    const events = log();
    for (const marker of ['FileCopy=Passed', 'Detection=Passed', 'RootFilesRenamed=OK']) {
        assert(events.includes(marker), 'Missing original Setup marker: ' + marker);
    }
    const commands = options.Command ?? path.join(repo, 'assets/release/COMMAND.COM');
    const checks = [
        ['WINDOWS/WININIT.EXE', path.join(options.Prepared, 'main/files/wininit.exe')],
        ['WINDOWS/SYSTEM/KRNL386.EXE', path.join(options.Prepared, 'main/files/krnl386.exe')],
        ['WINDOWS/SYSTEM/MOUSE.DRV', options.Mouse],
        ['COMMAND.COM', commands], ['WINDOWS/COMMAND.COM', commands]
    ];
    for (const [name, input] of checks) assert.equal(hashFile(artifact(name)), hashFile(input), 'Installed input differs: ' + name);
    if (preparedTarget) {
        assert(events.includes('Restart=Passed'), 'Original Setup did not complete restart preparation');
        const observer = text(path.join(root, 'observer.txt')).split(/\r?\n/);
        assert(observer.includes('result=exited') && observer.includes('exit=0x00000000'), 'Source SETUP.CMD failed');
        const host = path.join(root, 'setup-host-drive.txt');
        const expected = (fs.existsSync(host) ? text(host).trim() : 'C:') + '\\WINDOWS';
        assert.equal(text(artifact('WINDOWS/PATCH/ROOT.DOS')).trim(), expected, 'Target guest root mismatch');
        for (const name of ['WIN.CMD', 'DRVCFG.CMD', 'PIF.EXE', 'INI.EXE', 'LOCALE.EXE', 'NLSSET.COM', 'KRNLEXEC.SYS',
            'compat95.sys', 'lfncmp95.386', 'LFNCMP95.DLL', 'INSIGNIA.386', 'MLTITASK.386', 'rmmcmp95.386',
            'ioscmp95.386', 'pdbcmp95.386', 'tmrcmp98.386', 'TMRCMP98.DLL', 'FATCMP95.SYS', 'FATCMP95.DLL']) {
            assert.equal(hashFile(artifact('WINDOWS/PATCH/' + name)), hashFile(artifact('SETUPIN/PATCH/' + name)),
                'Automatic deployment differs: ' + name);
        }
        for (const folder of ['SETUPIN/PATCH', 'WINDOWS/PATCH']) {
            assert(!fs.existsSync(artifact(folder + '/MOUSE.DRV')), 'Mouse must come from installation CABs');
        }
        assert(!fs.existsSync(artifact('SETUPIN/PATCH/FINISH.CMD')), 'Unexpected separate FINISH entry');
    }
    const identities = ['IO.SYS', 'MSDOS.SYS', 'COMMAND.COM', 'WINDOWS/WIN.COM', 'WINDOWS/WININIT.INI',
        'WINDOWS/WININIT.EXE', 'WINDOWS/SYSTEM/KRNL386.EXE', 'WINDOWS/SYSTEM/MOUSE.DRV',
        'WINDOWS/SYSTEM/VMM32.VXD', 'WINDOWS/SYSTEM/KOMMCTRL.DLL'].map(identity);
    const windowsFiles = fs.readdirSync(artifact('WINDOWS'), { recursive: true, withFileTypes: true }).filter(entry => entry.isFile()).length;
    return { automaticTargetDeployment: preparedTarget, identities, windowsFiles,
        scope: 'Original file copy, hardware detection, and installed file identity' };
}

function verifyStageTwo() {
    const { packageProfile, relaunch } = JSON.parse(text(path.join(root, 'run.json')));
    const cleanup = JSON.parse(text(path.join(root, 'cleanup.json')));
    assert(cleanup.scopeStopped && cleanup.stageRemoved, 'Requires a stopped, retained case');
    const readyFile = options.ReadyFile ?? 'DESKRDY.BIN';
    assert(['DESKRDY.BIN', 'DESKREAD.BIN'].includes(readyFile), 'Invalid readiness file name');
    let init = null;
    if (!packageProfile) {
        init = fs.readFileSync(artifact('INITRET.BIN'));
        assert(init.length === 18 && init.toString('ascii', 0, 4) === 'INI1', 'Invalid initializer receipt');
        assert.equal(init.readUInt16LE(10), 0, 'Initializer child failed');
        assert.equal(init.readUInt16LE(4), init.readUInt16LE(12), 'DOS version was not restored');
        assert.equal(init.readUInt32LE(6), init.readUInt32LE(14), 'INT21 vector was not restored');
    }
    const events = log();
    assert(events.includes('FileCopy=Passed'), 'Original file copy did not pass');
    assert.match(events.join('\n'), /\[DMFirstTimeSetup\][\s\S]*?Sending DIF_FIRSTTIMESETUP[\s\S]*?\nCOMPLETE\n/,
        'Original second-stage setup completion is missing');
    assert(fs.statSync(artifact('DESKBOOT.BIN')).isFile(), 'Win16 witness did not initialize');
    const ready = fs.readFileSync(artifact(readyFile));
    assert(ready.length === 10 && ready.toString('ascii', 0, 4) === 'W31C', 'Invalid desktop witness');
    assert(ready.readUInt16LE(8), 'Win16 USER desktop handle is missing');
    if (!relaunch) {
        assert(!fs.existsSync(artifact('WINDOWS/WININIT.INI')), 'WININIT work remains pending');
        assert.equal(hashFile(path.join(root, 'before-WININIT.INI')), hashFile(artifact('WINDOWS/WININIT.BAK')), 'WININIT INI/BAK mismatch');
        assert.equal(hashFile(path.join(root, 'before-KOMMCTRL.DLL')), hashFile(artifact('WINDOWS/SYSTEM/COMMCTRL.DLL')), 'COMMCTRL rename mismatch');
        assert.notEqual(hashFile(path.join(root, 'before-VMM32.VXD')), hashFile(artifact('WINDOWS/SYSTEM/VMM32.VXD')), 'VMM32 was not combined');
    }
    const names = ['DESKBOOT.BIN', readyFile, 'SETUPLOG.TXT', 'WINDOWS/WININIT.BAK',
        'WINDOWS/SYSTEM/COMMCTRL.DLL', 'WINDOWS/SYSTEM/VMM32.VXD'];
    if (!packageProfile) names.push('INITRET.BIN');
    const hex = bytes => bytes.toString('hex').toUpperCase().match(/../g).join('-');
    return { relaunch: Boolean(relaunch), readyFile, packageProfile: Boolean(packageProfile), initReceipt: init ? hex(init) : null,
        desktopReceipt: hex(ready), files: names.map(identity), scope: 'Original second-stage completion and Win16 USER desktop witness' };
}
const result = stage === 'stage1' ? verifyStageOne() : verifyStageTwo();
writeJson(evidence, { passed: true, case: root, ...result });
console.log('PASS retained Win95 Setup ' + stage + ' evidence');
