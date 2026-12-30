import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { runConsole } from '../observation/console-receipt.mjs';
import { privateDesktop } from '../../support/integration-process.mjs';
import { checkedPath } from '../../support/output-path.mjs';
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
const copy = (src, dst) => fs.copyFileSync(src, dst, fs.constants.COPYFILE_EXCL);

async function application(bin, work, name, report, signal) {
    const start = performance.now();
    const env = { ...process.env, PATH: bin + ';' + path.join(process.env.SystemRoot, 'System32') };
    const run = await runOwned(path.join(bin, 'run16.exe'), ['--wait', name],
        {cwd: work, env, signal, timeout: 55000});
    assert.equal(run.exit, 0, report + ' ' + run.stderr);
    console.log(report, 'ms', Math.round(performance.now() - start));
}

// Only the expected reverse-callback failure needs a disposable job.
// Run it before opening the shared service on the suite desktop.
function session(stage, bin) {
    const launcher = path.join(bin, 'run16.exe');
    return async (label, files, program, args = []) => {
        const work = path.join(stage, 'tests', label);
        fs.mkdirSync(work, { recursive: true });
        const file = name => path.join(work, name);
        // Only peers that the guest opens by fixed name belong in the
        // working directory. Launch the selected image from its input.
        const image = files[program] ? guestPayload(work, files[program], program) : program;
        for (const [name, src] of Object.entries(files)) if (name !== program) copy(src, file(name));
        const isolated = label === 'nonblock';
        // The WOW worker inherits the trace path from its first launcher.
        const trace = !isolated && ['messages', 'controls', 'idle'].includes(Case) ? out('tasks.trace') : undefined;
        const begin = trace ? fs.statSync(trace, {throwIfNoEntry: false})?.size ?? 0 : 0;
        const options = {
            cwd: work, timeout: ['clock', 'mciole', 'olesvr'].includes(label) ? 55000 : 70000,
            env: { ...process.env, MVDM_WOW_WINDOW_TRACE_PATH: trace,
                PATH: [bin, stage, path.join(process.env.SystemRoot, 'System32')].join(';') }
        };
        if (label === 'separate') options.onOutput = chunk => process.stdout.write(chunk);
        const started = performance.now();
        let result;
        const params = args.map(a => a.startsWith('@') ? file(a.slice(1)) :
            a.startsWith(win16Image('') + path.sep) ? guestPayload(work, a) : a);
        if (isolated) {
            Object.assign(options.env, privateDesktop);
            result = await runConsole(observer, [launcher, work, '-', '--wait', image,
                ...params,
                '--observation-timeout-ms', '60000', '--observer-own-job'], options);
        } else {
            try {
                result = await runOwned(launcher, ['--wait', image, ...params], options);
            } catch (error) {
                if (Case === 'messages') {
                    for (const name of ['MSGSEND.BIN', 'MSGRECV.BIN', 'MSGHOST.BIN', 'MSGPEER-FAIL.txt']) {
                        if (fs.existsSync(file(name))) console.error(label, name, fs.readFileSync(file(name)).toString('hex'));
                    }
                    if (fs.existsSync(trace)) console.error(label, fs.readFileSync(trace).subarray(begin).subarray(-2048).toString());
                }
                throw error;
            }
        }
        console.log(label, 'ms', Math.round(performance.now() - started));
        const records = () => fs.existsSync(trace) ? fs.readFileSync(trace).subarray(begin).toString() : '';
        assert.equal(result.exit, 0, label + ' exit ' + result.exit + ' ' + result.stderr + result.stdout);
        if (!isolated) return {file, trace: records, log: result.stdout};
        assert.match(result.stdout, /^result=exited\r?$/m);
        assert.match(text(file('MSGPEER-FAIL.txt')), /FAIL reverse callback before blocked send returned/);
    };
}

const cases = {
    messages: async context => (await import('./messages.mjs')).messages(context),
    controls: async context => {
        const { timedControls } = await import('./media.mjs');
        return timedControls(context, (await import('./controls.mjs')).controls);
    },
    lfn: async context => (await import('./files.mjs')).filenames(context),
    media: async context => (await import('./media.mjs')).media(context),
    documents: async ({stage, bin}) => (await import('./documents.mjs')).documents({stage, bin, observer, out, tool: peer, profile}),
    idle: async ({run, bin}) => (await import('./idle.mjs')).separateIdle(run, bin, peer('wow-idle-workers.exe'), out('tasks.trace'))
};
assert(Object.hasOwn(cases, Case));
const provider = path.join(cache, 'msvc-x86-release/wow32');
const nativePeers = [];
if (Case === 'controls') {
    nativePeers.push(path.join(cache, 'fixtures-x86-ole/guest-probes/shell/OLEHOST.DLL'));
    nativePeers.push(peer('CARHOST.DLL'));
}
// The XP registry and profile APIs each resolve one file relative to the
// installation. A single case owns each new file until its workers retire.
let profile;
await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, bin, retire) => {
    if (Case === 'controls') profile = checkedPath(path.join(bin, 'NTVDM.REG'));
    if (Case === 'documents') profile = checkedPath(path.join(path.dirname(bin), 'PROGMAN.INI'));
    if (profile) assert(!fs.existsSync(profile), 'Occupied WOW profile ' + profile);
    if (Case === 'controls') assert.equal(hashFile(path.join(bin, 'WOW32.DLL')), hashFile(path.join(provider, 'wow32.dll')));
    try { await cases[Case]({stage, bin, retire, peer, observer, out, application, run: session(stage, bin)}); }
    catch (error) {
        console.error('FAIL', Case, error.stack.replace(/\r?\n/g, ' ').slice(0,480));
        throw error;
    }
}, { retireOwnedUsers: true, serialRetirement: Case === 'messages', nativePeers });
if (profile) fs.unlinkSync(profile);
