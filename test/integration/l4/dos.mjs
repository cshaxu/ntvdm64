import { runConsole } from '../observation/console-receipt.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, withEvidence } from '../../support/fixture-process.mjs';
import { withConsole } from '../observation/console.mjs';
import { ownedDesktop } from '../../support/integration-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { testMedia } from '../../support/test-media.mjs';
import { dosJourneys, kernels } from './journeys.mjs';
import { applications } from './dos-user.mjs';
import { ownership, policy, dosOnly, recovery } from './dos-lifecycle.mjs';

const input = fixtureOptions(['System32Root', 'Observer', 'WindowReader', 'BootRoot',
    'Journey', 'RunRoot']);
const { Journey: journey, Observer: observer } = input;
assert(dosJourneys.includes(journey));
assert.equal(path.basename(input.WindowReader).toLowerCase(), 'worker-window-snapshot.exe');

function files(root) {
    const file = name => path.join(root, name);
    const copy = (source, name) => fs.copyFileSync(source, file(name), fs.constants.COPYFILE_EXCL);
    const write = (name, value) => fs.writeFileSync(file(name), value);
    return { root, file, copy, write,
        lines: (name, ...lines) => write(name, lines.join('\r\n') + '\r\n'),
        read: name => fs.readFileSync(file(name), 'ascii').trim(),
        has: name => fs.existsSync(file(name)),
        com: (...names) => names.forEach(name => copy(path.join(repo, 'assets/test/dos', name + '.COM'), name + '.COM'))
    };
}

async function run(id, stage, bin, _, empty, processPid) {
    const cwd = path.join(stage, id.length === 3 ? id : 'DOS');
    fs.mkdirSync(cwd);
    const home = files(cwd);
    for (const name of ['VDMBOOT.COM', 'VDMFAT.DLL']) {
        if (kernels.has(id)) {
            assert(!home.has(name));
            assert.equal(hashFile(path.join(bin,name)),hashFile(path.join(input.BootRoot,name)));
            continue;
        }
        const direct = path.join(input.BootRoot, name);
        home.copy(fs.existsSync(direct) ? direct : path.join(input.BootRoot, path.parse(name).name, name), name);
    }
    const volumes = [];
    function disk(name, version = '622') {
        const d = files(home.file(name));
        fs.mkdirSync(d.root);
        const hashes = kernels.get(version);
        const source = testMedia('msdos' + version);
        function check() {
            for (const [file, expected] of Object.entries(hashes))
                assert.equal(hashFile(d.file(file)), expected, d.file(file));
        }
        for (const file of Object.keys(hashes)) d.copy(path.join(source, file), file);
        check();
        volumes.push({ d, check });
        return d;
    }
    async function launch(tag, args, code, { shared, live, interact } = {}) {
        const start = performance.now();
        const capture = {};
        const cmd = [path.join(bin, 'run16.exe'), cwd, '-', '--id=' + process.pid, ...args];
        if (!shared) cmd.push('--dedicated-console');
        cmd.push('--observation-timeout-ms', '30000');
        let done = false;
        const result = runConsole(observer, cmd, { cwd, capture, timeout: 45000, env: {
            ...process.env, ...ownedDesktop, PATH: bin + ';' + process.env.PATH, MVDM_OBSERVER_SERIAL_NTVDM: path.join(bin, 'ntvdm.exe')
        }}).then(value => assert.equal(value.exit, 0, tag))
            .finally(() => { done = true; }).catch(error => error);
        let problem;
        try {
            if (interact) await interact(() => !done);
        } catch (error) { problem = error; }
        const failure = await result;
        if (problem || failure) {
            if (capture.stderr || capture.stdout) console.error(capture.stdout + capture.stderr);
            throw problem ?? failure;
        }
        const record = capture.stdout;
        assert.match(record, shared ? /^container=console-owning-nondebug$/m : /^container=dedicated-console$/m);
        assert.match(record, /^result=exited$/m);
        assert.equal(Number(record.match(/^exit=(0x[0-9a-f]+)$/im)?.[1]), code, tag);
        if (!live) await empty();
        console.log(tag + ' launch ms ' + Math.round(performance.now() - start));
    }
    async function waitFor(alive, condition, limit = 15000) {
        const end = performance.now() + limit;
        while (alive() && performance.now() < end) {
            if (await condition()) return;
            await delay(50);
        }
        assert.fail('No guest response: ' + condition.name);
    }
    async function enter(alive, disk) {
        let pid, snapshots = 0;
        await withConsole(io => waitFor(alive, async function basic() {
            // QBASIC closes USER.OUT before it prints the on-screen witness.
            if (!disk.has('USER.OUT')) return false;
            if (!Number(pid)) pid = await processPid();
            if (!Number(pid)) return false;
            snapshots++;
            // SYSTEM can still consume a key after PRINT. Wait for COMMAND's PAUSE.
            const screen = await io.screen(pid, {optional: true});
            if (!/XP-QBASIC-EXEC-OK[\s\S]*Press any key to continue/i.test(screen)) return false;
            await io.send(pid, '\r');
            return true;
        }, 30000));
        console.log('QBASIC snapshots', snapshots);
    }
    const session = { stage, bin, observer, home, disk, launch, waitFor, enter,
        worker: () => processPid('worker'), reader: input.WindowReader, evidence: input.RunRoot };
    try {
        if (id === 'policy') await policy(session);
        else if (id === 'dosonly') await dosOnly(session);
        else if (id === 'recovery') await recovery(session);
        else if (id === '622') await ownership(session, sub => applications(session, id, sub));
        else await applications(session, id);
        for (const { check } of volumes) check();
    } catch (error) {
        const log = name => path.join(input.RunRoot, id + '-' + name);
        for (const { d } of volumes) {
            const base = path.basename(d.root);
            const entries = fs.readdirSync(d.root);
            fs.writeFileSync(log(base + '.files'), entries.join('\n'));
            for (const name of entries.filter(n => /\.(txt|log|bin)$/i.test(n)))
                fs.copyFileSync(d.file(name), log(base + '-' + name));
        }
        throw error;
    }
}

await withEvidence('dos-' + journey, input.RunRoot, async () => {
    requirePrivateDesktop(observer);
    const system = fs.realpathSync(input.System32Root);
    const root = /^system32$/i.test(path.basename(system)) ? path.dirname(system) : system;
    await withPhysicalRuntimeStage(root, observer, async (...stage) => {
        await run(journey, ...stage);
    }, { retireOwnedUsers: true });
});
