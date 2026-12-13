import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, writeJson } from '../../../support/fixture-process.mjs';
import { createSetupMedia, runSetupCommand, withShortSetupStage } from './win95-setup-fixture.mjs';

const { BuildRoot, Win95Source } = fixtureOptions(['BuildRoot', 'Win95Source']);
const source = fs.realpathSync(Win95Source);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const release = path.join(repo, 'assets/release');
const setup = path.join(repo, 'tools/win95-setup/SETUP.CMD');
const mouse = 'SYSTEM/MOUSE.DRV';
const immutable = ['WIN.COM', 'COMMAND.COM', 'SYSTEM/VMM32.VXD', 'SYSTEM/KRNL386.EXE', 'SYSTEM/IOSUBSYS/RMM.PDR', mouse];
const backups = ['SYSTEM/VMM32.VXD.BAK', 'SYSTEM/MOUSE.DRV.BAK'];
const sourceHashes = Object.fromEntries(immutable.map(name => [name, hashFile(path.join(source, name))]));
const labels = ['commented-only', 'multiple-active', 'dos0', 'dos1',
    'existing-preparation', 'missing-win'];
const results = [];
const at = name => path.join(out, name);
function line(input, expected) {
    return input.split(/\r?\n/).some(value => value.toLowerCase() === expected.toLowerCase());
}

await withShortSetupStage(async stage => {
    const fixture = await createSetupMedia(stage, out);
    const bin = path.join(stage, 'bin');
    fs.mkdirSync(bin);
    fs.writeFileSync(path.join(bin, 'run16.cmd'), '@echo off\r\nexit /b 0\r\n', 'ascii');
    const env = fixture.env;
    const testEnv = { ...env, PATH: bin + ';' + env.PATH };
    for (const [index, name] of labels.entries()) {
        const target = path.join(stage, 'W95P' + index);
        const config = path.join(target, 'SYSTEM.INI');
        const patch = path.join(target, 'PATCH');
        const rmm = path.join(target, 'SYSTEM/IOSUBSYS/RMM.PDR');
        const system = () => fs.readFileSync(config, 'utf8');
        fs.mkdirSync(path.dirname(rmm), { recursive: true });
        for (const relative of immutable) {
            if (relative !== 'WIN.COM' || name !== 'missing-win') fs.copyFileSync(path.join(source, relative), path.join(target, relative));
        }
        const repeated = name === 'dos0';
        const existingBackups = new Map();
        if (repeated) {
            for (const relative of backups) {
                const file = path.join(target, relative);
                fs.writeFileSync(file, 'existing backup: ' + relative);
                existingBackups.set(relative, hashFile(file));
            }
        }
        const ignoredMouseLines = [';mouse.drv=backup.drv', '#mouse.drv=another.drv'];
        const invalid = index < 2;
        const existing = name === 'existing-preparation';
        const missing = name === 'missing-win';
        const active = name === 'commented-only' ? ';mouse.drv=MOUSE.DRV'
            : name === 'multiple-active' ? 'mouse.drv=MOUSE.DRV\r\nmouse.drv=MOUSE.DRV'
                : [ignoredMouseLines[0], 'mouse.drv=MOUSE.DRV', ignoredMouseLines[1]].join('\r\n');
        fs.writeFileSync(path.join(target, 'SYSTEM.CB'), '[intl]\r\nSystemLocale=00000804\r\nOEMCP=936\r\n');
        fs.writeFileSync(config, '[boot]\r\n' + active + '\r\n[386Enh]\r\n', 'ascii');
        for (const name of ['WININIT.EXE', 'WININIT.INI']) fs.writeFileSync(path.join(target, name), 'fixture');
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
        const expected = missing || existing ? 4 : 0;
        await invoke(fixture.setup, [], 'apply', target + '\r\nC:\\WINDOWS\r\n', expected);
        if (expected) {
            assert.equal(hashFile(config), before, 'Rejected setup wrote SYSTEM.INI: ' + name);
            assert.equal(fs.readFileSync(ownerImage, 'utf8'), 'owner data', 'Existing launcher overwritten');
            results.push({ name, exit: expected, configurationUnchanged: true });
            continue;
        }
        assert(!fs.existsSync(privateSetver), 'Obsolete private SETVER retained');
        assert.equal(system().split(/\[386Enh\]/i)[0], '[boot]\r\n' + active + '\r\n', 'Mouse configuration changed');
        if (repeated) await invoke(fixture.setup, [], 'reapply', target + '\r\nC:\\WINDOWS\r\n', 0);
        for (const [relative, digest] of Object.entries(sourceHashes)) {
            assert.equal(hashFile(path.join(target, relative)), digest, 'Original input changed by apply or reapply: ' + relative);
        }
        const actualBackups = fs.readdirSync(target, { recursive: true, withFileTypes: true })
            .filter(entry => entry.isFile() && /\.bak$/i.test(entry.name))
            .map(entry => path.relative(target, path.join(entry.parentPath, entry.name)).replaceAll('\\', '/')).sort();
        assert.deepEqual(actualBackups, [...existingBackups.keys()].sort(), 'Installed backup inventory changed');
        for (const [relative, digest] of existingBackups) assert.equal(hashFile(path.join(target, relative)), digest, 'Existing backup changed');
        assert(!fs.existsSync(rmm + '.BAK'), 'Unexpected RMM backup');
        const dosOnly = name === 'dos1' ? 1 : 0;
        await invoke(path.join(patch, 'WIN.CMD'), [], 'select', dosOnly + '\r\nunexpected-extra-prompt\r\n', 0, testEnv);
        const nt = fs.readFileSync(path.join(patch, 'CONFIG.NT'), 'utf8');
        assert(!/SETVER\.EXE/i.test(nt), 'Obsolete SETVER configuration');
        assert.equal(/^dosonly\s*$/im.test(nt), dosOnly === 1, 'Wrong DOSONLY value');
        for (const name of ['PDBCMP95.386', 'KRNLEXEC.SYS', 'ioscmp95.386']) {
            assert.equal(hashFile(path.join(patch, name)), hashFile(path.join(release, name)), 'Released payload differs: ' + name);
        }
        for (const driver of ['INSIGNIA.386', 'MLTITASK.386', 'rmmcmp95.386']) {
            const installed = path.join(patch, driver);
            assert.equal(hashFile(installed), hashFile(path.join(release, driver)), 'Released driver differs: ' + driver);
            assert(line(system(), 'device=C:\\WINDOWS\\PATCH\\' + driver), 'Wrong selected driver state: ' + driver);
        }
        assert(!fs.existsSync(path.join(patch, 'MOUSE.REF')) && !fs.existsSync(path.join(patch, 'MOUSE.DRV')), 'Unneeded mouse copy/reference');
        for (const [relative, digest] of Object.entries(sourceHashes)) {
            assert.equal(hashFile(path.join(target, relative)), digest, 'Original input changed by launch selection: ' + relative);
        }
        assert(!fs.existsSync(config + '.BAK') && !fs.existsSync(rmm + '.BAK'), 'Unexpected installed-system backup');
        results.push({ name, exit: 0, dosOnly, originalInputsPreserved: true, reapplied: repeated, backups: existingBackups.size });
    }
});
for (const [name, digest] of Object.entries(sourceHashes)) assert.equal(hashFile(path.join(source, name)), digest, 'Original input changed');
writeJson(at('result.json'), { passed: true, cases: results, sourceHashes, guestExecution: false });
console.log('PASS preserved mouse bindings, DOS launch choices and preparation refusal controls');
