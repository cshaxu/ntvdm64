import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../observation/fixture-process.mjs';
import { runSetupCommand, withShortSetupStage } from '../private-drives/win95-setup-fixture.mjs';

const { BuildRoot, Win95Source } = fixtureOptions(['BuildRoot', 'Win95Source']);
const source = fs.realpathSync(Win95Source);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const release = path.join(repo, 'assets/release');
const setup = path.join(repo, 'tools/win95-setup/SETUP.CMD');
const immutable = ['WIN.COM', 'SYSTEM/VMM32.VXD', 'SYSTEM/KRNL386.EXE', 'SYSTEM/IOSUBSYS/RMM.PDR'];
const sourceHashes = Object.fromEntries(immutable.map(name => [name, hashFile(path.join(source, name))]));
const labels = ['commented-only', 'multiple-active', 'dos0-driver0', 'dos0-driver1', 'dos1-driver0', 'dos1-driver1',
    'existing-preparation', 'missing-win'];
const results = [];
const at = name => path.join(out, name);
function line(input, expected) {
    return input.split(/\r?\n/).some(value => value.toLowerCase() === expected.toLowerCase());
}

await withShortSetupStage(async stage => {
    const bin = path.join(stage, 'bin');
    fs.mkdirSync(bin);
    fs.writeFileSync(path.join(bin, 'run16.cmd'), '@echo off\r\nexit /b 0\r\n', 'ascii');
    const env = { ...process.env, PATH: release + ';' + process.env.PATH };
    const testEnv = { ...env, PATH: bin + ';' + env.PATH };
    for (const [index, name] of labels.entries()) {
        const target = path.join(stage, 'W95P' + index);
        const config = path.join(target, 'SYSTEM.INI');
        const patch = path.join(target, 'PATCH');
        const rmm = path.join(target, immutable.at(-1));
        const system = () => fs.readFileSync(config, 'utf8');
        fs.mkdirSync(path.dirname(rmm), { recursive: true });
        for (const relative of immutable) {
            if (relative !== 'WIN.COM' || name !== 'missing-win') fs.copyFileSync(path.join(source, relative), path.join(target, relative));
        }
        fs.copyFileSync(path.join(release, 'MOUSE.DRV'), path.join(target, 'SYSTEM/MOUSE.DRV'));
        const ignoredMouseLines = [';mouse.drv=backup.drv', '#mouse.drv=another.drv'];
        const invalid = index < 2;
        const existing = name === 'existing-preparation';
        const missing = name === 'missing-win';
        const active = name === 'commented-only' ? ';mouse.drv=MOUSE.DRV'
            : name === 'multiple-active' ? 'mouse.drv=MOUSE.DRV\r\nmouse.drv=MOUSE.DRV'
                : [ignoredMouseLines[0], 'mouse.drv=MOUSE.DRV', ignoredMouseLines[1]].join('\r\n');
        fs.writeFileSync(config, '[boot]\r\n' + active + '\r\n[386Enh]\r\n', 'ascii');
        const before = hashFile(config);
        const privateSetver = path.join(patch, 'SETVER.EXE');
        const ownerImage = path.join(patch, 'WIN.CMD');
        if (!invalid) {
            fs.mkdirSync(patch);
            if (existing || missing) {
                fs.writeFileSync(ownerImage, 'owner data');
                if (existing) fs.mkdirSync(path.join(patch, 'PREPARE'));
            }
            else fs.copyFileSync(path.join(release, 'SETVER.EXE'), privateSetver);
        }

        async function invoke(script, args, action, input, expected, launchEnv = env) {
            const stem = name + '-' + action;
            const stdin = at(stem + '.input.txt');
            fs.writeFileSync(stdin, input, 'ascii');
            const outcome = await runSetupCommand(script, args, { out, name: stem, cwd: stage, env: launchEnv, stdin });
            assert.equal(outcome.exit, expected, 'Unexpected Win95 profile exit: ' + stem);
        }
        const expected = missing ? 2 : invalid || existing ? 5 : 0;
        await invoke(setup, ['--install'], 'apply', target + '\r\n', expected);
        if (expected) {
            assert.equal(hashFile(config), before, 'Rejected setup wrote SYSTEM.INI: ' + name);
            if (invalid) assert(!fs.existsSync(patch), 'Invalid mouse selection created PATCH');
            else assert.equal(fs.readFileSync(ownerImage, 'utf8'), 'owner data', 'Existing launcher overwritten');
            results.push({ name, exit: expected, configurationUnchanged: true });
            continue;
        }
        assert(!fs.existsSync(privateSetver), 'Obsolete private SETVER retained');
        assert(line(system(), 'mouse.drv=' + path.join(patch, 'MOUSE.DRV')), 'Wrong active mouse selection');
        for (const comment of ignoredMouseLines) assert(line(system(), comment), 'Mouse comment changed');
        assert.equal(hashFile(rmm), sourceHashes[immutable.at(-1)], 'Original RMM modified');
        assert(!fs.existsSync(rmm + '.BAK'), 'Unexpected RMM backup');
        const dosOnly = Number(name[3]);
        const multitask = Number(name.at(-1));
        await invoke(path.join(patch, 'WIN.CMD'), [], 'select', dosOnly + '\r\n' + (1 - multitask) + '\r\n', 0, testEnv);
        const nt = fs.readFileSync(path.join(patch, 'CONFIG.NT'), 'utf8');
        assert(!/SETVER\.EXE/i.test(nt), 'Obsolete SETVER configuration');
        assert.equal(/^dosonly\s*$/im.test(nt), dosOnly === 1, 'Wrong DOSONLY value');
        for (const driver of ['INSIGNIA.386', 'NTVDM64.386', 'rmmcmp95.386']) {
            const installed = path.join(patch, driver);
            assert.equal(hashFile(installed), hashFile(path.join(release, driver)), 'Released driver differs: ' + driver);
            const prefix = driver === 'NTVDM64.386' && !multitask ? ';' : '';
            assert(line(system(), prefix + 'device=' + installed), 'Wrong selected driver state: ' + driver);
        }
        assert.equal(fs.readFileSync(path.join(patch, 'MOUSE.REF'), 'utf8').trim().toUpperCase(), 'MOUSE.DRV', 'Original mouse reference lost');
        assert.equal(hashFile(path.join(target, 'SYSTEM/MOUSE.DRV')), hashFile(path.join(release, 'MOUSE.DRV')), 'Original mouse file changed');
        assert.equal(hashFile(rmm), sourceHashes[immutable.at(-1)], 'RMM changed by launch selection');
        assert(!fs.existsSync(config + '.BAK') && !fs.existsSync(rmm + '.BAK'), 'Unexpected installed-system backup');
        results.push({ name, exit: 0, dosOnly, multitask, originalInputsPreserved: true });
    }
});
for (const [name, digest] of Object.entries(sourceHashes)) assert.equal(hashFile(path.join(source, name)), digest, 'Original input changed');
writeJson(at('result.json'), { passed: true, cases: results, sourceHashes, guestExecution: false });
console.log('PASS four Win95 launch profiles and four no-write controls');
