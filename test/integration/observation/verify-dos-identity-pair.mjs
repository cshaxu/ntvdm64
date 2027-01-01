import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { performance } from 'node:perf_hooks';
import { buildFixture, buildOwnedPath, fixtureOptions, repo, writeJson } from '../../support/fixture-process.mjs';
import { stageSystem32 } from './runtime-package.mjs';
import { processCommandRowsForImage } from './pinned-test-process.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from '../run-prepared-windows-desktop.mjs';

const { DosOnly = '0', Run = 'a', BaselineRoot, Observer, InstallSource } = fixtureOptions(
    ['BaselineRoot', 'Observer', 'InstallSource'], ['DosOnly', 'Run']);
assert(['0','1'].includes(DosOnly) && /^[a-z0-9_-]+$/i.test(Run), 'Invalid DOSONLY or run label');
const base = path.join(process.env.NTVDM_TEMP, 'side-dos-identity');
fs.mkdirSync(base, { recursive: true });
const task = buildOwnedPath(path.join(base, 'dos' + DosOnly + '-' + Run));
const output = name => path.join(task, name), destination = freshGuestProbePath('31');
const patch = name => path.join(destination, 'PATCH', name);
const packageRoot = output('package'), cache = path.join(repo, 'build/.ninja/msvc-x86-release/worker');
const log = patch('DOSID.LOG');
const copy = await prepareGuestProbeCopy({ Version:'31', DriverImage:path.join(repo,'assets/release/addon.drivers/MLTITASK.386'),
    InstallSource, InstallRoot:destination, OutputRoot:task });

function save(name, from) {
    fs.copyFileSync(from, output(name), fs.constants.COPYFILE_EXCL);
}
function snapshot(stage, name) {
    const rows = processCommandRowsForImage(path.join(stage,'system32','run16.exe'));
    writeJson(output(name), rows.map(({pid,parent,commandLine}) =>
        ({ ProcessId:pid, ParentProcessId:parent, CommandLine:commandLine })));
}
const releases = [
    {marker:'B.RUN', event:'both', snapshot:'both-run16.json', release:'A.GO', command:'go'},
    {marker:'A.END', event:'after-a', snapshot:'after-a-run16.json', release:'B.GO', command:'go', delay:2000},
    {marker:'B.END', event:'after-b', release:'ALL.DON', command:'done', delay:2000}
];
let index = 0, started, observed, releasedAll;
const RuntimeWatch = {
    async sample(stage) {
        const step = releases[index];
        const now = performance.now();
        if (!step) {
            assert(now - releasedAll <= 30000, 'Runner did not retire after both guests exited');
            return;
        }
        started ??= now;
        assert(now - started <= 100000, 'Deadline waiting for ' + step.marker);
        if (!fs.existsSync(patch(step.marker))) return;
        observed ??= now;
        if (now - observed < (step.delay ?? 0)) return;
        if (index === 0) for (const role of ['A','B']) save(role+'.RUN', patch(role+'.RUN'));
        if (index === 2) for (const role of ['A','B']) save(role+'.END', patch(role+'.END'));
        if (step.snapshot) snapshot(stage, step.snapshot);
        save(step.event+'-events.log', log);
        fs.writeFileSync(patch(step.release),step.command,{ flag:'wx' });
        index++;
        if (index === releases.length) releasedAll = now;
        started = undefined;
        observed = undefined;
    },
    verify() {
        assert.equal(index,releases.length,'Runner exited before all DOS identity markers were captured');
    }
};

try {
    const built = await buildFixture(['x86','dos-identity-observer'], { stdout:output('diagnostic-build.log') });
    assert.equal(built.exit,0,'Diagnostic worker build failed');
    const stage = await stageSystem32({
        BaselineRoot:fs.realpathSync(BaselineRoot), BuildCache:cache,
        Wow32:path.join(repo,'build/.ninja/msvc-x86-release/wow32/wow32.dll'), OutputRoot:packageRoot,
        NativeHook:path.join(cache,'nthook32.dll'), NativeHook64:path.join(repo,'assets/release/core/nthook64.dll'),
        NativeWorker:path.join(cache,'ntvwm.exe'), NativeFrontend:path.join(cache,'ntcon.exe'),
        NativeMonitor:path.join(cache,'ntmon.exe'), NativeLauncher:path.join(cache,'run16.exe'),
        NativeService:path.join(cache,'ntsrv.exe'), DiagnosticNtvdm:path.join(cache,'diagnostics/dos-identity/ntvdm.exe')
    }, output('diagnostic-stage.log'));
    assert.equal(stage.exit,0,'Diagnostic package stage failed');
    await runGuestCommand('prepare-dos-identity',[destination,task,DosOnly],task,'guest-prepare.log');
    assert(!fs.existsSync(log),'Copied installation already contains a DOS identity log');
    await runPreparedWindowsDesktop({ PackageRoot:packageRoot, InstallRoot:destination, Observer, OutputRoot:output('run'),
        Case:'386-dosonly'+DosOnly, WindowsProbeImage:output('fixtures/controller.exe'), TimeoutMs:120000,
        ObserverEnvironment:{ ...process.env, MVDM_DOS_IDENTITY_LOG:log }, RuntimeWatch });
    fs.writeFileSync(output('result.txt'),'runner_exit=0\n');
} catch (error) {
    fs.writeFileSync(output('failure.txt'),error.stack+'\n');
    fs.writeFileSync(output('result.txt'),'runner_exit=1\n');
    throw error;
} finally {
    removeGuestProbeCopy(destination,task,copy.Source);
}
