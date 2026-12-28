import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { packageBinaryRoot, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from './prepare-guest-probe-copy.mjs';
import { runGuestCommand } from './run-prepared-windows-desktop.mjs';

const { OutputRoot, RuntimeRoot, InstallSource, Observer, GuestProbe,
    Case = 'PagingOn', ObservationTimeoutMs = '60000' } = fixtureOptions(
    ['OutputRoot', 'RuntimeRoot', 'InstallSource', 'Observer', 'GuestProbe'], ['Case', 'ObservationTimeoutMs']);
assert(['PagingOff', 'PagingOn', 'Menu', 'MenuPaths', 'AppsOnly'].includes(Case), 'Unknown Win95 diagnostic case');
const timeout = Number(ObservationTimeoutMs);
assert(Number.isInteger(timeout) && timeout >= 30000 && timeout <= 180000, 'Invalid observation deadline');
const isMenu = !Case.startsWith('Paging');
const paging = Case === 'PagingOff' ? 'Off' : 'On';
const root = fs.realpathSync(RuntimeRoot);
const source = fs.realpathSync(InstallSource);
const observer = fs.realpathSync(Observer);
const probe = fs.realpathSync(GuestProbe);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const task = path.join(out, 'guest');
const release = path.join(repo, 'assets/release');
const destination = freshGuestProbePath('95', source);
const patch = path.join(destination, 'PATCH');
const logs = ['MENU95.LOG', 'CHILD95.LOG'];
const readGbk = file => new TextDecoder('gbk').decode(fs.readFileSync(file));
const targets = [
    ['NOTEPAD', 'NOTE.LNK', path.join(destination, 'NOTEPAD.EXE')],
    ['PAINT', 'PAINT.LNK', path.join(destination, 'APPS95/ACCESS~1/MSPAINT.EXE')],
    ['WORDPAD', 'WORD.LNK', path.join(destination, 'APPS95/ACCESS~1/WORDPAD.EXE')]
];

const preflight = await runOwned(observer, ['--environment-check', '9', path.join(out, 'environment.txt')],
    { stdout: path.join(out, 'environment.stdout'), timeout: 15000 });
assert.equal(preflight.exit, 0, 'Win95 desktop/audio environment unavailable: ' + path.join(out, 'environment.txt'));
let copy;
try {
    copy = await prepareGuestProbeCopy({ Version: '95', InstallSource: source, InstallRoot: destination, OutputRoot: task,
        DriverImage: path.join(release, 'MLTITASK.386'), InstanceDriver: path.join(release, 'INSIGNIA.386') });
    for (const file of [...logs, 'INSPECT.TAG', 'APPS.TAG']) fs.rmSync(path.join(patch, file), { force: true });
    await runGuestCommand('prepare-test-inputs', ['-GuestPatch', destination, task,
        path.join(release, 'w9xcore.sys'), 'w9xcore.sys', probe, 'MENU95.EXE'], out, 'stage-inputs.txt');
    await runGuestCommand('select-guest-launch', [destination, task, '95', '0', '0', 'install'], out, 'select.txt');
    const system = path.join(destination, 'SYSTEM.INI');
    const win = path.join(destination, 'WIN.INI');
    const systemCandidate = path.join(out, 'SYSTEM.INI.candidate');
    const winRun = path.join(out, 'WIN.INI.run');
    const winCandidate = path.join(out, 'WIN.INI.candidate');
    await addon('INI', ['list', system], 'system-ini');
    const entries = fs.readFileSync(path.join(out, 'system-ini.txt'), 'utf8').split(/\r?\n/);
    const pagingEntries = entries.filter(line => /^\d+\tactive\t386Enh\tPaging\t/i.test(line));
    assert(pagingEntries.length <= 1, 'Ambiguous Paging setting in the prepared guest');
    const operation = pagingEntries.length === 1 ? 'set' : 'append';
    await addon('INI', [system, systemCandidate, operation, '386Enh', 'Paging', paging], 'paging-ini');
    fs.copyFileSync(systemCandidate, system);
    await addon('INI', [win, winRun, 'set', 'windows', 'run', path.join(patch, 'MENU95.EXE')], 'run-ini');
    await addon('INI', [winRun, winCandidate, 'set', 'windows', 'load', ''], 'load-ini');
    fs.copyFileSync(winCandidate, win);
    if (isMenu) await prepareMenu();

    const result = await withPhysicalRuntimeStage(root, observer, observe, {
        retireOwnedUsers: true
    });
    result.originalChanged = copy.Original.filter(row => {
        const file = copy.Source + row.path;
        return !fs.existsSync(file) || hashFile(file) !== row.sha256;
    });
    result.passed &&= result.originalChanged.length === 0;
    writeJson(path.join(out, 'result.json'), result);
    assert(result.originalChanged.length === 0, 'Win95 source changed during isolated integration test');
    assert(result.passed, 'Win95 diagnostic contract failed. Inspect result and guest output.');
    console.log('PASS Win95 loader case ' + Case);
} finally {
    try {
        if (copy) {
            for (const file of logs) {
                const guest = path.join(patch, file);
                if (fs.existsSync(guest)) fs.copyFileSync(guest, path.join(out, file), fs.constants.COPYFILE_EXCL);
            }
        }
    } finally {
        removeGuestProbeCopy(destination, task, InstallSource);
    }
}

async function addon(name, args, label) {
    const result = await runOwned(path.join(release, name + '.EXE'), args,
        { stdout: path.join(out, label + '.txt'), timeout: 15000 });
    assert.equal(result.exit, 0, 'Win95 preparation failed: ' + label);
}

async function prepareMenu() {
    // CP437 display characters for the four bytes B2 E2 CA D4. The guest
    // interprets those bytes as the CP936 canary filename.
    const chinese = '\u2593\u0393\u2569\u2558.LNK';
    const links = [...targets.map(([, file, target]) => [file, target]), [chinese, targets[0][2]]];
    for (const [index, [name, target]] of links.entries()) {
        assert(fs.statSync(target).isFile(), 'Missing owned canary input: ' + target);
        await addon('LNK', ['create', path.join(patch, name), '--target', target,
            '--directory', path.dirname(target), '--codepage', '936'], 'canary-link-' + index);
    }
    if (Case === 'MenuPaths') fs.writeFileSync(path.join(patch, 'INSPECT.TAG'), 'path inspection');
    if (Case === 'AppsOnly') fs.writeFileSync(path.join(patch, 'APPS.TAG'), 'application lifecycle');
}

async function observe(stage, binary) {
    saveRuntimeManifest(stage, path.join(out, 'runtime-manifest.json'));
    const report = path.join(out, 'observer.txt');
    const env = { ...process.env, ...privateDesktop,
        MVDM_OBSERVER_SERIAL_NTVDM: path.join(binary, 'ntvdm.exe'),
        PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        TEMP: path.join(patch, 'TEMP'), TMP: path.join(patch, 'TEMP') };
    delete env.MVDM_OBSERVER_OWN_JOB;
    const observed = await runOwned(observer, [path.join(process.env.SystemRoot, 'System32/cmd.exe'), destination,
        report, '/d', '/c', 'call', path.join(binary, 'run16.exe'), path.join(patch, 'WIN.PIF'),
        '--observation-timeout-ms', String(timeout)],
        { env, cwd: destination, stdout: report + '.stdout', timeout: timeout + 20000 });
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    const guestExited = observed.exit === 0 && status.includes('result=exited') &&
        (status.includes('exit=0x00000000') || status.includes('exit=0x00000001'));
    const diagnostic = path.join(patch, logs[0]);
    const reported = fs.existsSync(diagnostic);
    const log = reported ? readGbk(diagnostic) : '';
    const rows = log.split(/\r?\n/);
    // Shutdown can close the probe before ExitWindowsEx writes its result.
    const desktop = rows.includes('DESKTOP=READY') && !rows.includes('SHUTDOWN_REQUESTED=00000000');
    const complete = rows.includes(isMenu ? 'MENU_INSPECTION_COMPLETE' : 'LOADER_DIAGNOSTIC_COMPLETE=1');
    const result = { diagnosticComplete: guestExited && desktop && complete, case: Case, paging, install: destination,
        stage, guestExited, observerExit: observed.exit, probeSha256: hashFile(probe),
        workerSha256: hashFile(path.join(packageBinaryRoot(root), 'ntvdm.exe')) };
    if (!reported) return { ...result, passed: false, failure: 'Guest diagnostic did not write its report' };
    if (isMenu) inspectMenu(result, rows);
    else {
        const child = path.join(patch, logs[1]);
        result.childEntry = fs.existsSync(child) && /^CHILD_ENTRY=OK\r?$/m.test(readGbk(child));
        result.passed = result.diagnosticComplete && result.childEntry;
    }
    return result;
}

function inspectMenu(result, rows) {
    function numeric(key) {
        const row = rows.find(line => line.startsWith(key + '='));
        assert(row && /^[0-9a-f]{8}$/i.test(row.slice(key.length + 1)), 'Win95 menu probe did not report ' + key);
        return parseInt(row.slice(key.length + 1), 16);
    }
    result.menuLinks = numeric('MENU_LINKS');
    result.missingTargets = numeric('MENU_MISSING');
    result.enumerationErrors = numeric('MENU_ENUM_ERRORS');
    const firstCanary = rows.findIndex(line => line.startsWith('CANARY='));
    const prefix = rows.slice(0, firstCanary === -1 ? rows.length : firstCanary);
    const targetMatches = (lines, target) => lines.some(line => line.toLowerCase() === 'target=' + target.toLowerCase());
    result.chinese = prefix.some(line => /^LINK=.*\u6d4b\u8bd5\.LNK$/i.test(line)) &&
        targetMatches(prefix, targets[0][2]) && prefix.includes('CHINESE_FILENAME=00000001');
    result.canaries = Object.fromEntries(targets.map(([name, , target]) => {
        const start = rows.indexOf('CANARY=' + name);
        const end = rows.findIndex((line, index) => index > start &&
            (line.startsWith('CANARY=') || line === 'MENU_INSPECTION_COMPLETE'));
        const details = start === -1 ? [] : rows.slice(start + 1, end === -1 ? rows.length : end);
        return [name, { target: targetMatches(details, target) && details.includes('CANARY_TARGET_OK=00000001'),
            launched: details.includes('CREATEPROCESS=00000001'), window: details.includes('CANARY_WINDOW=00000001'),
            closed: details.includes('CANARY_CLOSE_WAIT=00000000') }];
    }));
    result.pathsPassed = result.chinese && Object.values(result.canaries).every(row => row.target);
    result.launchPassed = Object.values(result.canaries).every(row => row.launched && row.window && row.closed);
    result.passed = result.diagnosticComplete && result.pathsPassed && (Case === 'MenuPaths' || result.launchPassed) &&
        (Case === 'AppsOnly' || (result.menuLinks >= 25 && result.missingTargets === 0 && result.enumerationErrors === 0));
}
