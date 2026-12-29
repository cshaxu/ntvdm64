import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, hashFile, repo, runOwned, withEvidence } from '../../support/fixture-process.mjs';
import { ownedDesktop, spawnSync } from '../../support/integration-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { dos622, familyMedia } from '../boot-media/kernels.mjs';
import { dosCases } from './journeys.mjs';
import { applications } from './dos-user.mjs';
import { ownership, policy, recovery } from './dos-lifecycle.mjs';

const input = fixtureOptions(['System32Root', 'Observer', 'WindowReader', 'BootRoot',
    'Journey', 'RunRoot']);
const { Journey: journey, Observer: observer } = input;
assert(Object.hasOwn(dosCases, journey));
assert.equal(path.basename(input.WindowReader).toLowerCase(), 'worker-window-snapshot.exe');
const sources = new Map([
    ['330', [path.join(repo,'assets/setups/dos/330'), {
        'IO.SYS': '72409F20FE41E7DE729E5961DB8D634D85D69E3682ACE37317D0C5078A9000BF',
        'MSDOS.SYS': '09CD823F8817C87406FBFC3AAB49E39421E3EA90F815FF6D934A586AEEB56DCB',
        'COMMAND.COM': '1619D4E38E14CA649818A7BE9C15D181964FF8D59693CB5A7D98FFDE9A1811A7'
    }]],
    ['622', [path.join(repo,'assets/setups/dos/622'), dos622]],
    ...familyMedia.map(([, label, hashes]) =>
        [label.substring(1), [path.join(repo,'assets/setups/dos',label.slice(1)), hashes]])
]);

function files(root) {
    const file = name => path.join(root, name);
    const copy = (source, name) => fs.copyFileSync(source, file(name), fs.constants.COPYFILE_EXCL);
    const write = (name, value) => fs.writeFileSync(file(name), value);
    return { root, file, copy, write,
        lines: (name, ...lines) => write(name, lines.join('\r\n') + '\r\n'),
        read: name => fs.readFileSync(file(name), 'ascii').trim(),
        has: name => fs.existsSync(file(name)),
        com: (...names) => names.forEach(name => copy(path.join(repo, 'assets/test', name + '.COM'), name + '.COM'))
    };
}

async function run(id, stage, bin, _, empty, frontend) {
    const cwd = path.join(stage, id.length === 3 ? id : 'DOS');
    const evidence = path.join(input.RunRoot, id);
    fs.mkdirSync(evidence);
    fs.mkdirSync(cwd);
    const home = files(cwd);
    for (const name of ['VDMBOOT.COM', 'VDMFAT.DLL']) {
        const direct = path.join(input.BootRoot, name);
        home.copy(fs.existsSync(direct) ? direct : path.join(input.BootRoot, path.parse(name).name, name), name);
    }
    const volumes = [];
    function disk(name, version = '622') {
        const d = files(home.file(name));
        fs.mkdirSync(d.root);
        const [source, hashes] = sources.get(version);
        function check() {
            for (const [file, expected] of Object.entries(hashes))
                assert.equal(hashFile(d.file(file)), expected, d.file(file));
        }
        for (const file of Object.keys(hashes)) d.copy(path.join(source, file), file);
        check();
        volumes.push({ d, check });
        return d;
    }
    const log = name => path.join(evidence, name);
    async function launch(tag, args, code, { shared, live, interact } = {}) {
        const report = log(tag + '.txt');
        const start = performance.now();
        const capture = {};
        const cmd = [path.join(bin, 'run16.exe'), cwd, report, '--id=' + process.pid, ...args];
        if (!shared) cmd.push('--dedicated-console');
        cmd.push('--observation-timeout-ms', '30000');
        let done = false;
        const result = runOwned(observer, cmd, { cwd, capture, timeout: 45000, env: {
            ...process.env, ...ownedDesktop, MVDM_OBSERVER_SERIAL_NTVDM: path.join(bin, 'ntvdm.exe')
        }}).then(value => assert.equal(value.exit, 0, tag))
            .finally(() => { done = true; }).catch(error => error);
        let problem;
        try {
            if (interact) await interact(() => !done);
        } catch (error) { problem = error; }
        const failure = await result;
        if (capture.stderr || capture.stdout) fs.writeFileSync(report + '.out', capture.stdout + capture.stderr);
        if (problem || failure) throw problem ?? failure;
        const record = fs.readFileSync(report, 'utf8');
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
        const tool = path.join(path.dirname(observer), 'console-live-snapshot.exe');
        const screen = log('basic.screen');
        let pid, snapshots = 0;
        await waitFor(alive, async function basic() {
            // QBASIC closes USER.OUT before it prints the on-screen witness.
            if (!disk.has('USER.OUT')) return false;
            if (!Number(pid)) pid = await frontend();
            if (!Number(pid)) return false;
            snapshots++;
            const args = [String(pid), screen];
            if (spawnSync(tool, args, { timeout: 5000 }).status !== 0 ||
                !fs.readFileSync(screen, 'utf8').includes('XP-QBASIC-EXEC-OK')) return false;
            assert.equal(spawnSync(tool, [...args, 'setup-keys', '\r'], { timeout: 5000 }).status, 0);
            return true;
        }, 30000);
        console.log('QBASIC snapshots', snapshots);
    }
    const session = { stage, bin, observer, home, disk, launch, waitFor, enter, log,
        reader: input.WindowReader, evidence };
    try {
        if (id === 'policy') await policy(session);
        else if (id === 'recovery') await recovery(session);
        else if (id === '622') await ownership(session, sub => applications(session, id, sub));
        else await applications(session, id);
        for (const { check } of volumes) check();
    } catch (error) {
        for (const { d } of volumes) {
            const base = path.basename(d.root);
            fs.writeFileSync(log(base + '.files'), fs.readdirSync(d.root).join('\n'));
            for (const name of fs.readdirSync(d.root).filter(n => /\.(txt|log|bin)$/i.test(n)))
                fs.copyFileSync(d.file(name), log(base + '-' + name));
        }
        throw error;
    }
}

await withEvidence('dos-' + journey, input.RunRoot, async out => {
    requirePrivateDesktop(observer, path.join(out, 'desktop.txt'));
    const system = fs.realpathSync(input.System32Root);
    const root = /^system32$/i.test(path.basename(system)) ? path.dirname(system) : system;
    await withPhysicalRuntimeStage(root, observer, async (...stage) => {
        for (const id of dosCases[journey]) await run(id, ...stage);
    }, { retireOwnedUsers: true });
});
