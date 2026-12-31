import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { runConsole } from '../observation/console-receipt.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { withWowProfile } from '../observation/stage-package.mjs';
import { guestPayload } from '../../support/guest-payload.mjs';
import { withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { win16Image } from './images.mjs';
import { text } from './receipts.mjs';

const { PackageRoot, Observer, OutputRoot, Case } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case']);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const out = file => path.join(root, file);
const observer = fs.realpathSync(Observer);
const cache = path.join(repo, 'build/.ninja');
const peer = (...parts) => path.join(repo, 'assets/test/host', ...parts);
const system = path.join(process.env.SystemRoot, 'System32');

async function application(bin, work, name, report, signal) {
    const start = performance.now();
    const env = { ...process.env, PATH: bin + ';' + system };
    const run = await runOwned(path.join(bin, 'run16.exe'), ['--wait', name],
        {cwd: work, env, signal, timeout: 55000});
    assert.equal(run.exit, 0, report + ' ' + run.stderr);
    console.log(report, 'ms', Math.round(performance.now() - start));
}

function reportFailure(label, file, trace, begin) {
    for (const name of ['MSGSEND.BIN', 'MSGRECV.BIN', 'MSGHOST.BIN', 'MSGPEER-FAIL.txt']) {
        if (fs.existsSync(file(name))) console.error(label, name, fs.readFileSync(file(name)).toString('hex'));
    }
    if (fs.existsSync(trace)) console.error(label, fs.readFileSync(trace).subarray(begin).subarray(-2048).toString());
}

// Only the expected reverse-callback failure needs a disposable job.
// Run it before opening the shared service on the suite desktop.
function session(stage, bin) {
    const launcher = path.join(bin, 'run16.exe');
    const taskLog = ['messages', 'controls', 'idle'].includes(Case) ? out('tasks.trace') : undefined;
    const env = { ...process.env, PATH: [bin, stage, system].join(';'), MVDM_WOW_WINDOW_TRACE_PATH: taskLog };
    return async (label, files, program, args = []) => {
        const work = path.join(stage, 'tests', label);
        fs.mkdirSync(work, { recursive: true });
        const file = name => path.join(work, name);
        // Only peers that the guest opens by fixed name belong in the
        // working directory. Launch the selected image from its input.
        const image = files[program] ? guestPayload(work, files[program], program) : program;
        for (const [name, src] of Object.entries(files)) if (name !== program) fs.copyFileSync(src, file(name), fs.constants.COPYFILE_EXCL);
        const isolated = label === 'nonblock';
        // The WOW worker inherits the trace path from its first launcher.
        const trace = isolated ? undefined : taskLog;
        const begin = trace ? fs.statSync(trace, {throwIfNoEntry: false})?.size ?? 0 : 0;
        const options = {
            cwd: work, timeout: ['clock', 'mciole', 'olesvr'].includes(label) ? 55000 : 70000,
            env: isolated ? { ...env, ...privateDesktop, MVDM_WOW_WINDOW_TRACE_PATH: undefined } : env
        };
        if (label === 'separate') options.onOutput = chunk => process.stdout.write(chunk);
        const started = performance.now();
        let result;
        const params = args.map(a => a.startsWith('@') ? file(a.slice(1)) :
            a.startsWith(win16Image('') + path.sep) ? guestPayload(work, a) : a);
        if (isolated) {
            result = await runConsole(observer, [launcher, work, '-', '--wait', image,
                ...params,
                '--observation-timeout-ms', '60000', '--observer-own-job'], options);
        } else {
            try {
                result = await runOwned(launcher, ['--wait', image, ...params], options);
            } catch (error) {
                if (Case === 'messages') reportFailure(label, file, trace, begin);
                throw error;
            }
        }
        console.log(label, 'ms', Math.round(performance.now() - started));
        const records = () => trace && fs.existsSync(trace) ? fs.readFileSync(trace).subarray(begin).toString() : '';
        assert.equal(result.exit, 0, label + ' exit ' + result.exit + ' ' + result.stderr + result.stdout);
        if (!isolated) return {file, trace: {file: trace, read: records}, log: result.stdout};
        assert.match(result.stdout, /^result=exited\r?$/m);
        assert.match(text(file('MSGPEER-FAIL.txt')), /FAIL reverse callback before blocked send returned/);
    };
}

const cases = {
    messages: async context => (await import('./messages.mjs')).messages(context),
    controls: async context => {
        const [c, s, { startTimer }] = await Promise.all([
            import('./controls.mjs'), import('./services.mjs'), import('./media.mjs')
        ]);
        const { run, bin } = context;
        const timer = startTimer(context);
        try {
            await timer.ready;
            const worker = await c.user(run, bin);
            await c.kernelPalette(run);
            await c.clipboard(run);
            await s.toolHelp(run, bin);
            await s.winsock(run);
            await c.hooks(run);
            await c.shellChild(run);
            await c.keyboard(run);
            timer.verify(await timer.done, worker);
        } finally {
            await Promise.allSettled([timer.done]);
        }
    },
    lfn: async context => (await import('./files.mjs')).filenames(context),
    media: async context => (await import('./media.mjs')).media(context),
    documents: async ({stage, bin, profile, queryPid}) => (await import('./documents.mjs')).documents({
        stage, bin, observer, out, tool: peer, profile, queryPid, sharedIdle: (await import('./idle.mjs')).sharedIdle
    }),
    idle: async ({run, bin}) => (await import('./idle.mjs')).separateIdle(run, bin, peer('wow-idle-workers.exe'), out('tasks.trace'))
};
assert(Object.hasOwn(cases, Case));
const nativePeers = [];
if (Case === 'controls') {
    nativePeers.push(path.join(cache, 'fixtures-x86-ole/guest-probes/shell/OLEHOST.DLL'));
    nativePeers.push(peer('CARHOST.DLL'));
}
// Keep ownership until the runtime stage has retired its workers.
await withWowProfile(create => withPhysicalRuntimeStage(PackageRoot, observer, async (stage, bin, retire, _, queryPid) => {
    if (Case === 'controls') {
        assert.equal(hashFile(path.join(bin, 'WOW32.DLL')), hashFile(path.join(cache, 'msvc-x86-release/wow32/wow32.dll')));
        create(bin, 'NTVDM.REG');
    }
    const profile = data => create(path.dirname(bin), 'PROGMAN.INI', data);
    try { await cases[Case]({stage, bin, retire, peer, observer, out, application, profile, queryPid, run: session(stage, bin)}); }
    catch (error) {
        console.error('FAIL', Case, error.stack.replace(/\r?\n/g, ' ').slice(0,480));
        throw error;
    }
}, { retireOwnedUsers: true, serialRetirement: Case === 'messages', nativePeers }));
