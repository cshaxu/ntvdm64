import { formats } from './tools-exe/verify-formats.mjs';
import { registry } from './tools-exe/reg/verify-layout.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';

const { Profile, OutputRoot, MediaRoot, InstalledRoot } = fixtureOptions(['Profile', 'OutputRoot'], ['MediaRoot', 'InstalledRoot']);
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const bin = path.join(repo, 'assets/release');
const tool = name => path.join(bin, name + '.EXE');
const cases = [];
async function run(name, script, args, option = '--out') {
    const root = path.join(out, name);
    const result = await runOwned(process.execPath, [path.join(repo, 'test', script), ...args, option, root], {
        stdout: root + '.log', stderr: root + '.err', timeout: 300000
    });
    cases.push({ name, ...result });
    assert.equal(result.exit, 0, name + ' failed; see ' + root + '.err');
    console.log(fs.readFileSync(root + '.log', 'utf8').trimEnd());
}
async function check(name, verify, args) {
    const start = performance.now();
    function remaining(limit = 300000) {
        const left = 300000 - Math.floor(performance.now() - start);
        assert(left > 0, name + ' deadline');
        return Math.min(left, limit);
    }
    const result = await verify([...args, '--out', path.join(out, name)], remaining);
    remaining();
    cases.push({ name, exit: 0, elapsedMs: Math.round(performance.now() - start) });
    return result;
}
const reg = (mode, ...args) => check('reg-' + mode, registry, [mode, '--reg', tool('REG'), ...args]);
const relocate = (mode, ...args) => run('relocate-' + mode, 'integration/tools/win-path/verify-relocation.mjs',
    [mode, '--bin', bin, ...args]);

try {
    if (Profile === 'media-win9x') {
        assert(MediaRoot);
        await run(Profile, 'integration/vdmboot/verify-media.mjs',
            ['--media-root', MediaRoot], '--run-root');
    } else {
        assert(!MediaRoot && ['medium', 'win9x'].includes(Profile));
        const medium = Profile === 'medium';
        const system = medium ? path.join(InstalledRoot, 'win31-install', 'installed', 'WINDOWS') : path.join(process.env.NTVDM_TEMP, 'fixtures/vdmboot/95/WINDOWS');
        const inputs = medium ? ['REG.DAT', 'MAIN.GRP'] : ['SYSTEM.DAT', 'USER.DAT'];
        const original = inputs.map(file => hashFile(path.join(system, file)));
        for (const file of inputs) fs.copyFileSync(path.join(system, file), path.join(out, file));
        const hive = path.join(out, inputs[0]);
        if (medium) {
            await check('grp', formats,
                ['grp', '--tool', tool('GRP'), '--source', path.join(out, 'MAIN.GRP')]);
            await reg('hash', '--regdat', hive);
            await reg('batch', '--win31', hive);
            await reg('malformed', '--win31', hive);
            await relocate('registry', '--regdat', hive);
        } else {
            await reg('space', '--system', hive);
            const proof = await reg('batch', '--win95', out);
            await relocate('multisz', '--system', hive, '--root-proof', JSON.stringify(proof));
            await reg('malformed', '--system', hive);
        }
        assert.deepEqual(inputs.map(file => hashFile(path.join(system, file))), original);
    }
} finally {
    writeJson(path.join(out, 'result.json'), { profile: Profile, cases });
}
