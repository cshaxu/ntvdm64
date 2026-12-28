import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { withMineObserver } from './observation/wow-mine-session.mjs';

const flags = ['VisibleDesktop', 'StartupOnly', 'RetiringSibling', 'CbtSibling', 'ExceptionSibling', 'StartupFailureSibling', 'ShellExceptionSibling'];
const values = ['WindowObserver', 'CommonDialogRounds', 'ShellExceptionResponse', 'CallbackAbortPhase', 'StartupDiagnosticManifest',
    'PrebuiltStartupProbe', 'PrebuiltStartupProbeSha256', 'Nasm', 'RuntimeImages'];
const named = [];
const opts = {};
const argv = process.argv.slice(2);
for (let index = 0; index < argv.length; ++index) {
    const option = argv[index].toLowerCase();
    const flag = flags.find(name => option === '-' + name.toLowerCase() || option === '--' +
        name.replace(/[A-Z]/g, (letter, pos) => (pos ? '-' : '') + letter.toLowerCase()));
    if (flag) {
        assert(!opts[flag], 'Duplicate flag: ' + flag);
        opts[flag] = true;
    } else if (option === '--runtime-images' || option === '-runtimeimages') {
        const images = [];
        while (argv[index + 1] && !argv[index + 1].startsWith('-')) images.push(argv[++index]);
        named.push(option, images.join(','));
    } else named.push(option, argv[++index]);
}
const config = { ...fixtureOptions(['PackageRoot', 'Observer', 'CompilerDriver', 'BuildRoot'], values, named), ...opts };
const { PackageRoot, Observer, BuildRoot, VisibleDesktop, StartupOnly, RetiringSibling, CbtSibling, ExceptionSibling,
    StartupFailureSibling, ShellExceptionSibling, StartupDiagnosticManifest, PrebuiltStartupProbe, PrebuiltStartupProbeSha256 } = config;
const siblingList = [RetiringSibling, CbtSibling, ExceptionSibling, StartupFailureSibling, ShellExceptionSibling];
const siblings = siblingList.filter(Boolean).length;
assert(siblings <= 1 && (!VisibleDesktop || !siblings), 'Select one private sibling or ordinary-desktop game');
const rounds = Number(config.CommonDialogRounds ?? 1);
assert(Number.isInteger(rounds) && rounds >= 1 && rounds <= 32 && (rounds === 1 || RetiringSibling), 'Invalid common-dialog rounds');
const response = (config.ShellExceptionResponse ?? 'Close').toLowerCase();
const abortPhase = config.CallbackAbortPhase?.toLowerCase();
assert(['close', 'ignore'].includes(response), 'Invalid Shell exception action');
assert(!abortPhase || (ShellExceptionSibling && ['preparation', 'returned'].includes(abortPhase)), 'Callback abort requires Shell diagnostic');
if (PrebuiltStartupProbe || PrebuiltStartupProbeSha256) {
    assert((StartupFailureSibling || RetiringSibling || CbtSibling) && PrebuiltStartupProbe &&
        /^[0-9a-f]{64}$/i.test(PrebuiltStartupProbeSha256 ?? ''), 'Prebuilt probe and SHA-256 require an eligible sibling');
}
if (CbtSibling) {
    assert.equal(PrebuiltStartupProbeSha256?.toUpperCase(), 'C133EEF5D498F91D2C06B80DB83DEA480129D2CECD24DFFC516141EBD8E4A7B6',
        'CBT requires the known prebuilt witness');
}
if (StartupFailureSibling || ShellExceptionSibling) {
    assert(StartupDiagnosticManifest, 'A diagnostic provider manifest is required');
    const diagnostic = JSON.parse(fs.readFileSync(StartupDiagnosticManifest, 'utf8').replace(/^\uFEFF/, ''));
    const target = ShellExceptionSibling ? 'SHLPROBE' : 'GENPROBE';
    assert(diagnostic.kind === 'diagnostic-only' && diagnostic.publishable === false && diagnostic.target === target &&
        hashFile(path.join(PackageRoot, 'system32/WOW32.DLL')) === diagnostic.diagnosticProvider.toUpperCase(),
        'Require exact isolated diagnostic provider');
    if (abortPhase) assert.equal(diagnostic.fault, 'actual CallBack16 resolver Preparation/Returned');
}
const knownImages = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe'];
const runtimeImages = config.RuntimeImages ? config.RuntimeImages.toLowerCase().split(',') : knownImages;
assert(runtimeImages.every(name => knownImages.includes(name)) && new Set(runtimeImages).size === runtimeImages.length, 'Invalid runtime image list');
const observer = fs.realpathSync(Observer);
const evidence = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const out = name => path.join(evidence, name);
const read = file => fs.readFileSync(out(file), 'utf8');
const lines = file => read(file).trimEnd().split(/\r?\n/);
const receipt = (file, value) => fs.writeFileSync(out(file), value + '\n');
const digest = file => ({ Path: file, Hash: hashFile(file) });
const stress = process.env.MVDM_WOW_MINE_STRESS_ROUNDS;
const stressRounds = stress ? Number(stress) : 0;
assert(!stress || (/^\d+$/.test(stress) && stressRounds > 0 && stressRounds <= 1000), 'MVDM_WOW_MINE_STRESS_ROUNDS must be 1..1000');
const timeout = Math.max(30000, 10000 + 50 * stressRounds);
if (!VisibleDesktop) requirePrivateDesktop(observer, out('environment.txt'));
const result = await buildFixture(['x86', siblings && !PrebuiltStartupProbe ? 'wow-mine-probes' : 'wow-mine-host'], {
    stdout: out('compile.txt'), stderr: out('compile.stderr.txt')
});
writeJson(out('producer.json'), result);
receipt('producer.exit.txt', result.exit);
assert.equal(result.exit, 0, 'Mine producer failed');
const cache = path.join(repo, 'build/.ninja/fixtures-x86');
const probes = path.join(cache, 'guest-probes/mine');

async function prepare(label, args) {
    const script = path.join(repo, 'test/integration/setup/prepare-test-inputs.cmd');
    const copied = await runOwned(process.env.ComSpec, ['/d', '/v:off', '/s', '/c', cmdLine(script, [evidence, ...args])],
        { stdout: out(label + '.log'), stderr: out(label + '.err'), windowsVerbatimArguments: true, timeout: 60000 });
    assert.equal(copied.exit, 0, 'Input preparation failed: ' + label);
}
if (config.WindowObserver) {
    assert(RetiringSibling && !VisibleDesktop);
    const dialog = await buildFixture(['x86', 'wow-multi-dialog'], { stdout: out('compile-dialog.txt') });
    assert.equal(dialog.exit, 0, 'Menu observer build failed');
}
let name, siblingSource;
const testFiles = [];
if (siblings) {
    name = ShellExceptionSibling ? 'SHLPROBE' : CbtSibling ? 'CBTPROB' :
        ExceptionSibling || StartupFailureSibling ? 'GENPROBE' : 'CDLPROBE';
    const stem = { SHLPROBE: 'shell', CBTPROB: 'hook', GENPROBE: 'generic', CDLPROBE: 'common_dialog' }[name];
    siblingSource = path.join(repo, 'test/integration/observation/win16_' + stem + '_probe.asm');
    let kind = RetiringSibling ? 'dialog-' + rounds : ExceptionSibling ? 'fault' : 'generic';
    if (ShellExceptionSibling) kind = 'shell' + (response === 'ignore' ? '-ignore' : '') + (abortPhase ? '-abort' : '');
    if (PrebuiltStartupProbe) {
        const prebuilt = fs.realpathSync(PrebuiltStartupProbe);
        assert.equal(hashFile(prebuilt), PrebuiltStartupProbeSha256.toUpperCase(), 'Prebuilt sibling identity differs');
        await prepare('prepare-sibling', [prebuilt, name + '.EXE']);
    } else await prepare('prepare-sibling', [path.join(probes, kind + '.exe'), name + '.EXE',
        path.join(probes, kind + '.lst'), 'sibling.lst']);
    testFiles.push(out(name + '.EXE'));
    if (ShellExceptionSibling) {
        await prepare('prepare-child', [path.join(probes, 'child.exe'), 'SHLCHILD.EXE']);
        testFiles.push(out('SHLCHILD.EXE'));
    }
    if (ExceptionSibling) {
        await prepare('prepare-exception', [path.join(probes, 'GENHOST.DLL'), 'GENHOST.DLL']);
        testFiles.push(out('GENHOST.DLL'));
        writeJson(out('native-inputs.json'), [path.join(repo, 'test/integration/observation/wow_generic_callback_probe.c'), out('GENHOST.DLL')].map(digest));
    }
}

const binaryReceipt = file => fs.readFileSync(out(file));
function retirement(worker, task, tid) {
    const word = task.toString(16).padStart(8, '0');
    const thread = tid === undefined ? '.*' : 'tid=' + tid + ' ';
    const pattern = new RegExp('^' + worker + ' TaskRetirement ' + thread + 'task=' + word + ' stage=complete status=0\\r?$', 'igm');
    assert(task && [...read('lifetime.txt').matchAll(pattern)].length === 1, 'Expected exactly one task retirement');
}

function verifyShell(worker, copy) {
    copy('SHLPROBE.BIN', 'sibling-report.bin');
    const bytes = binaryReceipt('sibling-report.bin');
    if (response === 'close') {
        assert(bytes.length === 14 && bytes.toString('ascii', 0, 4) === 'SHL1' &&
            bytes.readUInt16LE(4) === 0, 'Shell guest continued after Close');
    } else {
        assert.equal(bytes.length, 42, 'Ignore did not reach all checkpoints');
        for (let record = 0; record < 3; record++) {
            const offset = 14 * record;
            assert(bytes.toString('ascii', offset, offset + 4) === 'SHL1' && bytes.readUInt16LE(offset + 4) === record &&
                bytes.readUInt16LE(offset + 6) === 0, 'Ignore guest continuation or child failed');
        }
        assert(bytes.readUInt16LE(38) <= 32, 'Missing target did not fail normally after Ignore');
        if (!abortPhase) {
            copy('SHLCHILD.BIN', 'child-report.bin');
            const child = binaryReceipt('child-report.bin');
            assert(child.length === 14 && child.readUInt16LE(4) === 3, 'Original Shell child did not complete');
        }
    }

    let pid, tid, task;
    if (abortPhase) {
        const boundary = lines('shell-exception.txt.frame');
        const pattern = /^(\d+) (\d+) (\d+) (enter|unwind) resolve=(\d+) entry=([0-9A-F]{8}) logical=([0-9A-F]{8}) cpu=([0-9A-F]{8}) entrycpu=([0-9A-F]{8}) cs=([0-9A-F]{4})\/([0-9A-F]{4}) ip=([0-9A-F]{4})\/([0-9A-F]{4})$/;
        const [enter, unwind] = boundary.map(line => pattern.exec(line));
        assert(boundary.length === 2 && enter?.[4] === 'enter' && unwind?.[4] === 'unwind', 'Missing original callback frame evidence');
        [pid, tid, task] = enter.slice(1, 4).map(Number);
        assert(pid === worker && task && unwind.slice(1, 4).every((value, i) => value === enter[i + 1]) &&
            Number(unwind[5]) === (abortPhase === 'preparation' ? 2 : 3) &&
            [6, 7, 8].every(index => unwind[index] === enter[6]) && unwind[10] === unwind[11] && unwind[12] === unwind[13],
            'Original callback frame was not restored');
    } else {
        const boundary = lines('shell-exception.txt');
        const returned = /^(\d+) (\d+) (\d+) original-return (\d+)$/.exec(boundary[0]);
        assert(returned && boundary.length >= 2 && (response !== 'close' || boundary.length === 2), 'Missing original Shell return identity');
        [pid, tid, task] = returned.slice(1, 4).map(Number);
        assert(pid === worker && Number(returned[4]) > 32);
        const restored = [pid, tid, task, 'tls-clear', 1].join(' ');
        assert(boundary[1] === restored && (response !== 'ignore' ||
            boundary.length >= 3 && boundary.slice(1).every(line => line === restored)), 'Same-task TLS restoration failed');
        const stack = lines('shell-exception.txt.stack');
        const phases = ['before-original', 'after-original', ...Array(boundary.length - 1).fill('unwind')];
        assert.equal(stack.length, phases.length, 'Unexpected Shell callback count');
        for (const [i, phase] of phases.entries()) assert.match(stack[i],
            new RegExp('^' + pid + ' ' + tid + ' ' + task + ' ' + phase + ' logical=[0-9A-F]{8} cpu=[0-9A-F]{8}$'));
    }
    retirement(pid, task, tid);
    receipt('sibling-result.txt', 'PASS Shell ' + response + ', callback restoration and task retirement');
}

function verifySibling(worker, runtime) {
    const location = file => path.join(runtime, 'tests', file);
    const copy = (file, output) => fs.copyFileSync(location(file), out(output));
    if (ExceptionSibling) {
        copy('GENPROBE.BIN', 'sibling-report.bin');
        const bytes = binaryReceipt('sibling-report.bin');
        assert(bytes.length === 18 && bytes.toString('ascii', 0, 4) === 'GEN1' && bytes.readUInt16LE(4) === 0,
            'Faulting guest continued or did not initialize');
        retirement(worker, bytes.readUInt16LE(16));
        receipt('sibling-result.txt', 'PASS original exception Close and task retirement');
    } else if (ShellExceptionSibling) verifyShell(worker, copy);
    else if (StartupFailureSibling) {
        assert(!fs.existsSync(location('GENPROBE.BIN')), 'Startup-rejected guest reached its checkpoint');
        const registration = read('registration.txt');
        const prefix = '^' + worker + ' ';
        const failures = [...registration.matchAll(new RegExp(prefix + 'InitTaskError result=00000008\\r?$', 'gm'))];
        const rejected = [...registration.matchAll(new RegExp(prefix + 'InitTask result=00000000\\r?$', 'gm'))];
        assert(failures.length === 7 && rejected.length === 7, 'Original seven allocation failures were not reached');
        const last = failures.at(-1);
        assert.match(registration.slice(last.index + last[0].length), new RegExp(prefix + 'WOWCleanup result=00000001\\r?$', 'm'));
        const identities = lines('startup-identity.txt');
        assert(identities.length === 7 && new Set(identities).size === 1, 'Failed TaskInit did not retain one task/thread identity');
        const host = read('probe.txt');
        assert.match(host, /startup-thread-live=\d+ worker=\d+/);
        assert.match(host, /startup-thread-exit=\d+ wait=0 code=1/);
        receipt('sibling-result.txt', 'PASS original InitTask errors, registered cleanup, and host thread exit 1');
    } else if (CbtSibling) {
        copy('CBTPROB.BIN', 'sibling-report.bin');
        const bytes = binaryReceipt('sibling-report.bin');
        assert.equal(bytes.length, 600, 'Unexpected CBT report length');
        const expected = [[0, 0, 0, 0, 0, 0, 0, 0, 0], [1, 0, 2, 2, 1, 0, 2, 0, 0],
            [2, 0, 3, 3, 1, 1, 2, 0, 0], [4, 0, 4, 4, 1, 1, 3, 1, 1]];
        for (const [record, fields] of expected.entries()) {
            const offset = 22 * record;
            assert.equal(bytes.toString('ascii', offset, offset + 4), 'CBT1');
            assert.deepEqual(fields.map((_, index) => bytes.readUInt16LE(offset + 4 + 2 * index)), fields, 'CBT checkpoint differs');
        }
        const complete = [...read('lifetime.txt').matchAll(new RegExp('^' + worker +
            ' TaskRetirement .*task=([0-9A-Fa-f]{8}) stage=complete status=0\\r?$', 'gm'))];
        assert(complete.length === 2 && new Set(complete.map(row => row[1].toUpperCase())).size === 2, 'Missing two distinct CBT retirements');
        receipt('sibling-result.txt', 'PASS same-worker CBT hook and two task retirements');
    } else if (RetiringSibling) {
        copy('CDLPROBE.BIN', 'sibling-report.bin');
        const bytes = binaryReceipt('sibling-report.bin');
        const size = 24;
        assert.equal(bytes.length, (rounds + 3) * size, 'Unexpected CDL2 lifetime record count');
        const keys = ['phase', 'errors', 'created', 'closed', 'hooks', 'leaving', 'task', 'dialog', 'destroy_ax', 'iswindow_ax'];
        const records = Array.from({ length: rounds + 3 }, (_, index) => {
            const offset = size * index;
            assert.equal(bytes.toString('ascii', offset, offset + 4), 'CDL2');
            return Object.fromEntries(keys.map((name, field) => [name, bytes.readUInt16LE(offset + 4 + 2 * field)]));
        });
        writeJson(out('sibling-report.json'), records);
        for (const [i, row] of records.slice(2, -1).entries()) {
            const expected = i + 1;
            assert(row.phase === 1 && row.created === expected && row.closed === expected && row.hooks === expected &&
                row.destroy_ax === 1 && row.iswindow_ax === 0, 'Dialog destroy witness failed');
        }
        const last = records.at(-1);
        assert(records[0].phase === 0 && records[1].phase === 1 && last.phase === 2 && records.every(row => row.errors === 0) &&
            last.created === rounds + 1 && last.closed === rounds && last.hooks === rounds + 1 &&
            last.leaving === 1 && last.task && last.dialog, 'Sibling lifetime assertions failed');
        retirement(worker, last.task);
        receipt('sibling-result.txt', 'PASS same-worker sibling normal exit and resource cleanup');
    }
}

await withPhysicalRuntimeStage(PackageRoot, observer, async (runtime, binary) => {
    saveRuntimeManifest(runtime, out('manifest.json'));
    if (siblings) writeJson(out('sibling-inputs.json'), [siblingSource, out(name + '.EXE'),
        path.join(runtime, 'system/COMMDLG.DLL'), path.join(binary, 'KRNL386.EXE'), path.join(binary, 'USER.EXE')].map(digest));
    const target = path.join(runtime, 'WINMINE.EXE');
    writeJson(out('inputs.json'), [target, ...['ntvdm.exe', 'WOW32.DLL', 'run16.exe'].map(image => path.join(binary, image))]
        .map(file => ({ File: path.relative(runtime, file), SHA256: hashFile(file) })));
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) =>
        !/^(?:PATH|TEMP|TMP|MVDM_OBSERVER_PRIVATE_DESKTOP|MVDM_WOW_WINDOW_TRACE_PATH|MVDM_WOW_REGISTRATION_TRACE_PATH|MVDM_TEST_STARTUP_IDENTITY|MVDM_TEST_SHELL_EXCEPTION|MVDM_TEST_CALLBACK_ABORT)$/i.test(key)));
    Object.assign(env, { TEMP: runtime, TMP: runtime, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32') });
    if (!VisibleDesktop) Object.assign(env, privateDesktop);
    if (siblings) env.MVDM_WOW_WINDOW_TRACE_PATH = out('lifetime.txt');
    if (StartupFailureSibling) {
        env.MVDM_WOW_REGISTRATION_TRACE_PATH = out('registration.txt');
        env.MVDM_TEST_STARTUP_IDENTITY = out('startup-identity.txt');
    }
    if (ShellExceptionSibling) {
        env.MVDM_TEST_SHELL_EXCEPTION = out('shell-exception.txt');
        if (abortPhase) env.MVDM_TEST_CALLBACK_ABORT = abortPhase === 'preparation' ? 'Preparation' : 'Returned';
    }
    await withMineObserver(observer, runtime, binary, out('observer.txt'),
        { env, target, startupOnly: StartupOnly, inheritedDesktop: VisibleDesktop, timeout }, async session => {
            const { worker, pid, desktop } = session;
            receipt('observer.pid', pid);
            if (StartupOnly) receipt('startup-result.txt', 'PASS launcher returned successfully before gameplay or close input');
            if (config.WindowObserver) {
                const custom = await runOwned(path.join(cache, 'wow-multi-dialog.exe'),
                    [String(worker), 'winmine', out('custom.txt'), '1', desktop, '--keep-open'],
                    { cwd: runtime, env, stdout: out('custom-process.txt'), timeout });
                assert.equal(custom.exit, 0, 'Custom dialog failed');
                assert.equal(read('custom.txt').match(/^PASS menu dialog and parent recovery$/gm)?.length, 1);
                const sample = await runOwned(fs.realpathSync(config.WindowObserver), [String(worker), desktop],
                    { cwd: runtime, env, stdout: out('windows.txt'), timeout: 8000 });
                assert.equal(sample.exit, 0, 'Window observation failed');
                const windows = read('windows.txt').toLowerCase();
                assert(windows.startsWith('pid=' + worker + ' image=' + path.join(binary, 'ntvdm.exe').toLowerCase() + ' alive=1'));
                assert(!/open-desktop-error=|enumeration-error=/.test(windows));
            }
            const probeArgs = [String(worker), desktop, out('mine'), '0'];
            if (siblings) probeArgs.push(path.join(binary, 'run16.exe'), path.join(runtime, 'tests', name + '.EXE'), String(process.pid));
            if (ShellExceptionSibling && response === 'ignore') probeArgs.push('exception-ignore');
            else if (ExceptionSibling || ShellExceptionSibling) probeArgs.push('exception');
            if (StartupFailureSibling) probeArgs.push(out('startup-identity.txt'));
            const gameplay = await runOwned(path.join(cache, 'wow-mine-host.exe'), probeArgs, {
                cwd: runtime, env, stdout: out('probe.txt'), timeout: timeout + 25000
            });
            for (const [selected, file, dest] of [[RetiringSibling, 'CDLPROBE.BIN', 'sibling-report.partial.bin'],
                [ExceptionSibling, 'GENPROBE.BIN', 'sibling-report.bin']]) {
                const report = path.join(runtime, 'tests', file);
                if (selected && fs.existsSync(report)) fs.copyFileSync(report, out(dest));
            }
            if (RetiringSibling && gameplay.exit === 17)
                await runOwned(path.join(cache, 'wow-thread-snapshot.exe'), [String(worker)],
                    { stdout: out('worker-threads.txt'), timeout: 10000 });
            assert.equal(gameplay.exit, 0, 'Actual flag/reset/open/close gameplay probe failed');
            await session.launcherExited();
            verifySibling(worker, runtime);
        });
}, { runtimeImages, testFiles, retireOwnedUsers: true });
receipt('result.txt', 'PASS flag/counter, reset, open cell, WM_CLOSE and run16 completion');
console.log('PASS real WinMine gameplay and launcher completion');
