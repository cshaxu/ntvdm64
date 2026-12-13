import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';
import { createSetupMedia, runSetupCommand, withShortSetupStage } from './win95-setup-fixture.mjs';

const [mode, ...args] = process.argv.slice(2);
assert(['lfn', 'initializer'].includes(mode), 'Use lfn or initializer');
const options = fixtureOptions(mode === 'initializer' ? ['InstalledRoot', 'Output'] : ['Output'], ['Scripts', 'Payload'], args);
const scripts = fs.realpathSync(options.Scripts ?? path.join(repo, 'tools/win95-setup'));
const payload = fs.realpathSync(options.Payload ?? path.join(repo, 'assets/release'));
const setup = path.join(scripts, 'SETUP.CMD');
const out = freshEvidence('Output', ['--output', options.Output]);
const lfn = ['compat95.sys', 'lfncmp95.386', 'LFNCMP95.DLL'];
const fat = ['FATCMP95.SYS', 'FATCMP95.DLL'];

const results = await withShortSetupStage(async stage => {
    const target = path.join(stage, 'WINDOWS');
    const patch = path.join(target, 'PATCH');
    const system = path.join(target, 'SYSTEM');
    const ini = path.join(target, 'SYSTEM.INI');
    const mouse = path.join(system, 'MOUSE.DRV');
    const bin = path.join(stage, 'bin');
    fs.mkdirSync(bin);
    fs.writeFileSync(path.join(bin, 'run16.cmd'), '@echo off\r\necho(\r\nset PATH\r\nexit /b 0\r\n');
    const env = { ...process.env, PATH: bin + ';' + process.env.PATH };
    const cases = [];

    async function run(name, script, args, expected = 0, choices) {
        let stdin;
        if (choices !== undefined) {
            stdin = path.join(out, name + '.input.txt');
            fs.writeFileSync(stdin, choices, 'ascii');
        }
        const outcome = await runSetupCommand(script, args, { name, out, cwd: stage, env, stdin });
        assert.equal(outcome.exit, expected, 'Wrong setup or launch result: ' + name);
        cases.push({ name, exit: outcome.exit });
    }
    async function install(name, directory = payload, expected = 0) {
        const fixture = await createSetupMedia(stage, out, directory, scripts);
        const stdin = path.join(out, name + '.input.txt');
        fs.writeFileSync(stdin, target + '\r\n' + target + '\r\n');
        const result = await runSetupCommand(fixture.setup, [], {out, name, cwd: stage, env: fixture.env, stdin});
        assert.equal(result.exit, expected, 'Wrong setup result: ' + name);
        cases.push({name, exit: result.exit});
    }
    const launch = (name, choices, expected = 0) => run(name, path.join(patch, 'WIN.CMD'), [], expected, choices);
    function verifyPayload(names) {
        for (const name of names) assert.equal(hashFile(path.join(patch, name)), hashFile(path.join(payload, name)),
            'Target payload differs: ' + name);
    }
    if (mode === 'lfn') {
        fs.mkdirSync(system, { recursive: true });
        fs.writeFileSync(path.join(target, 'WIN.COM'), 'fixture only');
        fs.writeFileSync(path.join(target, 'SYSTEM.CB'), '[intl]\r\nSystemLocale=00000804\r\nOEMCP=936\r\n');
        fs.writeFileSync(mouse, 'original mouse');
        fs.writeFileSync(ini, '[boot]\r\nmouse.drv=mouse.drv\r\n[386Enh]\r\ndevice=USERKEEP.386\r\n');
        const originalMouse = hashFile(mouse);
        const originalIni = hashFile(ini);
        const incomplete = path.join(out, 'incomplete');
        fs.mkdirSync(incomplete);
        for (const entry of fs.readdirSync(payload, { withFileTypes: true })) {
            if (entry.isFile() && entry.name.toUpperCase() !== 'LFNCMP95.DLL') {
                fs.copyFileSync(path.join(payload, entry.name), path.join(incomplete, entry.name));
            }
        }
        for (const name of ['WININIT.EXE', 'WININIT.INI']) fs.writeFileSync(path.join(target, name), 'fixture');
        await install('missing-member', incomplete, 4);
        assert(!fs.existsSync(patch) && hashFile(ini) === originalIni, 'Partial install on missing payload');
        const pair = '*vmouse, msmouse.vxd';
        for (const [name, boot, input, expected = input] of [
            ['standard-pair', 'mouse.drv', 'mouse=' + pair, 'mouse=*vmd'],
            ['inline-comment', 'Mouse.DRV', 'Mouse = *VMOUSE,\tMSMOUSE.VXD ; keep', 'Mouse = *vmd ; keep'],
            ['custom-boot', 'custom.drv', 'mouse=' + pair],
            ['custom-enh', 'mouse.drv', 'mouse=*vmouse, custom.vxd'],
            ['inactive', 'mouse.drv', ';mouse=' + pair],
            ['ambiguous', 'mouse.drv', 'mouse=' + pair + '\r\nmouse=custom.vxd'],
            ['already-vmd', 'mouse.drv', 'mouse=*vmd'],
        ]) {
            const base = '[boot]\r\nmouse.drv=' + boot + '\r\n[386Enh]\r\n;mouse=ignored\r\n';
            const tail = '\r\n[other]\r\nmouse=' + pair;
            fs.writeFileSync(ini, base + input + tail);
            await install(name);
            assert(fs.readFileSync(ini, 'latin1').endsWith(';mouse=ignored\r\n' + expected + tail), name);
            assert.equal(hashFile(mouse), originalMouse);
        }
        fs.writeFileSync(ini, '[boot]\r\nmouse.drv=mouse.drv\r\n[386Enh]\r\ndevice=USERKEEP.386\r\n');
        const inf = path.join(target, 'INF');
        const sourceDisplay = path.join(inf, 'MILLDISP.INF');
        const detected = path.join(inf, 'MSDISP.INF');
        const vga = path.join(system, 'VGA.DRV');
        fs.mkdirSync(inf);
        const sourceText = [
            '[Version]', 'Class=Display', '[Mfg.Std]', '%*PNP0900.DeviceDesc%=VGA,*PNP0900',
            '[VGA]', 'AddReg=VGA.AddReg', '[VGA.AddReg]', 'HKR,DEFAULT,drv,,vga.drv',
            '[Strings]', '*PNP0900.DeviceDesc="Standard VGA"'
        ].join('\r\n');
        fs.writeFileSync(sourceDisplay, sourceText);
        await install('missing-vga');
        assert(!fs.existsSync(detected));
        fs.writeFileSync(vga, 'fixture');
        const native = '[Mfg.Video7]\r\n%*PNP0901.DeviceDesc%=Video7, *PNP0901\r\n';
        fs.writeFileSync(detected, native);
        await install('native-video7');
        assert.equal(fs.readFileSync(detected, 'latin1'), native);
        fs.unlinkSync(detected);
        for (const [name, contents] of [
            ['existing-model', sourceText + '\r\n' + native],
            ['inactive-vga', sourceText.replace('AddReg=', ';AddReg=')],
            ['wrong-class', sourceText.replace('Class=Display', 'Class=DisplayOther')],
            ['missing-addreg', sourceText.replace('[VGA.AddReg]', '[Other]')],
        ]) {
            fs.writeFileSync(sourceDisplay, contents);
            await install(name);
            assert(!fs.existsSync(detected), name);
            assert.equal(fs.readFileSync(sourceDisplay, 'latin1'), contents);
        }
        fs.writeFileSync(sourceDisplay, sourceText);
        const expectedDisplay = sourceText
            .replace('[Mfg.Std]', '[Mfg.Std]\r\n%*PNP0901.DeviceDesc%=VGA,*PNP0901')
            .replace('[Strings]', '[Strings]\r\n*PNP0901.DeviceDesc=Video Seven (VGA)');
        await install('install');
        assert.equal(fs.readFileSync(detected, 'latin1'), expectedDisplay);
        await install('reinstall');
        assert.equal(fs.readFileSync(detected, 'latin1'), expectedDisplay);
        assert.equal(fs.readFileSync(sourceDisplay, 'latin1'), sourceText);
        verifyPayload(lfn);
        const text = () => fs.readFileSync(ini, 'utf8');
        const activeLfn = /^device=.*\\lfncmp95\.386\s*$/gim;
        const after = text();
        assert.equal([...after.matchAll(activeLfn)].length, 1, 'Duplicate LFN registration');
        const rows = after.toLowerCase();
        assert(rows.includes('\\insignia.386') && rows.indexOf('\\lfncmp95.386') < rows.indexOf('\\insignia.386'),
            'Qualified driver order changed');
        verifyPayload(fat);

        for (const dos of [0, 1]) {
            const name = 'launch-' + dos;
            await launch(name, dos + '\r\nunexpected-extra-prompt\r\n');
            assert.equal([...text().matchAll(activeLfn)].length, 1, 'LFN disabled by launch choice');
            const transcript = fs.readFileSync(path.join(out, name + '.log'), 'utf8');
            const first = /^PATH=([^;\r\n]+)/im.exec(transcript)?.[1].replace(/[\\/]+$/, '');
            assert.equal(first?.toLowerCase(), patch.toLowerCase(), 'Missing DLL search directory');
            const config = fs.readFileSync(path.join(patch, 'CONFIG.NT'), 'utf8');
            assert(config.includes('device=' + path.join(patch, 'compat95.sys') + ' /ROOT=' + target), 'Missing COMPAT95');
            assert.equal(/^dosonly\s*$/im.test(config), dos === 1, 'Wrong DOSONLY profile');
            assert.equal(/^device=.*\\MLTITASK\.386\s*$/im.test(text()), true, 'MLTITASK.386 should always load');
        }
        const profile = path.join(patch, 'WIN.PIF');
        const before = hashFile(profile);
        fs.unlinkSync(path.join(patch, 'LFNCMP95.DLL'));
        await launch('missing-launch', undefined, 2);
        assert.equal(hashFile(profile), before, 'Missing payload changed the last profile');
        assert.equal(hashFile(mouse), originalMouse, 'Original mouse changed');
        assert.match(text(), /^mouse\.drv=mouse\.drv\s*$/im);
        assert(!fs.existsSync(path.join(patch, 'MOUSE.DRV')));
        assert(!fs.existsSync(path.join(patch, 'MOUSE.REF')));
        assert(text().includes('device=USERKEEP.386'), 'User driver changed');
    } else {
        const source = fs.realpathSync(options.InstalledRoot);
        fs.cpSync(path.join(source, 'WINDOWS'), target, { recursive: true });
        const old = ['WIN.COM', 'WININIT.EXE', 'SYSTEM/KRNL386.EXE', 'SYSTEM/VMM32.VXD'];
        const identities = old.map(name => [name, hashFile(path.join(target, name))]);
        const newIni = path.join(out, 'system.ini');
        const restore = await runOwned(path.join(payload, 'INI.EXE'), [ini, newIni, 'set', 'boot', 'mouse.drv', 'mouse.drv'],
            { stdout: path.join(out, 'original-mouse.log'), timeout: 10000 });
        assert.equal(restore.exit, 0, 'Cannot prepare original mouse binding');
        fs.copyFileSync(newIni, ini);
        await install('install');
        for (const name of fat) fs.copyFileSync(path.join(payload, name), path.join(patch, name));
        assert.equal(fs.readFileSync(path.join(patch, 'ROOT.DOS'), 'utf8').trim().toLowerCase(), target.toLowerCase());
        await launch('pending-initializer', '0\r\n');
        const config = fs.readFileSync(path.join(patch, 'CONFIG.NT'), 'utf8');
        assert(config.includes('device=' + path.join(patch, 'FATCMP95.SYS')) && !/SETVER/i.test(config), 'Wrong disk/version devices');
        const autoexec = () => fs.readFileSync(path.join(patch, 'WIN.PIF')).toString('latin1');
        assert(autoexec().includes('WININIT.EXE WIN.COM'), 'Original initializer was not scheduled');
        for (const [name, digest] of identities) {
            assert.equal(hashFile(path.join(target, name)), digest, 'Original changed: ' + name);
            assert.equal(hashFile(path.join(source, 'WINDOWS', name)), digest, 'Source changed: ' + name);
        }
        verifyPayload([...fat, ...lfn]);
        const pending = path.join(target, 'WININIT.INI');
        fs.copyFileSync(pending, path.join(out, 'pending-wininit.ini'));
        fs.unlinkSync(pending);
        await launch('ordinary-launch', '0\r\n');
        assert(!/WININIT\.EXE/i.test(autoexec()), 'Initializer scheduled after its INI was removed');
    }
    return cases;
});
writeJson(path.join(out, 'result.json'), { passed: true, mode, stageRemoved: true, cases: results, guestExecution: false });
console.log('PASS Win95 ' + mode + ' setup and launch profiles');
