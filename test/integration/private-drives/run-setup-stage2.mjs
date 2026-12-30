import { ownedDesktop } from '../../support/integration-process.mjs';
import {retireCopiedDrivers} from '../setup/stage-win9x.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { scratchDirectory, buildFixture, buildOwnedPath, cmdLine, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, retirePhysicalRuntimeUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { disableSetupVxds } from './disable-setup-vxds.mjs';
import { observer } from './observe-private-dos.mjs';

const assets = path.join(repo, 'assets/release');
const tools = path.join(repo, 'tools');
const inputs = path.join(process.env.NTVDM_TEMP, 'private-drives/setup-addon');
const probes = path.join(repo, 'assets/test/dos');
const command = path.join(process.env.SystemRoot, 'System32/cmd.exe');
const modes = ['EarlyCompat', 'IgnoreSerialWarnings', 'ManualWitness', 'PackageProfile', 'SourcePackage', 'Relaunch', 'SetverControl'];
const named = ['CompatDriver', 'WitnessExe', 'ExtraVxd', 'ExtraVdd', 'OutputRoot', 'DosMode', 'TimeoutMs'];

function readOptions(args) {
    const options = {};
    const values = [];
    const disabled = [];
    for (let index = 0; index < args.length; ++index) {
        const option = args[index].toLowerCase();
        const flag = modes.find(name => ['-' + name.toLowerCase(),
            '--' + name.replace(/[A-Z]/g, (c, pos) => (pos ? '-' : '') + c.toLowerCase())].includes(option));
        if (flag) {
            assert(!options[flag], 'Duplicate mode: ' + flag);
            options[flag] = true;
        } else if (option === '--disabled-vxd' || option === '-disabledvxd') {
            while (args[index + 1] && !args[index + 1].startsWith('-')) disabled.push(...args[++index].split(','));
            assert(disabled.length, 'A disabled VxD name is required');
        } else values.push(args[index], args[++index]);
    }
    return { ...fixtureOptions(['InstalledRoot', 'PackageRoot'], named, values), ...options, DisabledVxd: disabled };
}

export async function runSetupStage2(input, { signal } = {}) {
    const { InstalledRoot, PackageRoot, CompatDriver, WitnessExe, ExtraVxd, ExtraVdd, OutputRoot,
        DisabledVxd = [], EarlyCompat, IgnoreSerialWarnings, ManualWitness, PackageProfile, SourcePackage,
        Relaunch, SetverControl, DosMode = '0' } = input;
    const timeout = Number(input.TimeoutMs ?? 900000);
    assert(Number.isInteger(timeout) && timeout >= 60000 && timeout <= 3600000, 'Invalid Setup timeout');
    assert(/^[01]$/.test(DosMode), 'Invalid DOSONLY mode');
    assert(!Relaunch || !SetverControl, 'Select relaunch or SETVER control');
    assert(!PackageProfile || (CompatDriver && !SetverControl), 'Package profile requires COMPAT95');
    assert(!SourcePackage || PackageProfile, 'Source package requires a package profile');
    assert(!EarlyCompat || PackageProfile, 'Early COMPAT requires a package profile');
    const source = fs.realpathSync(InstalledRoot);
    assert(fs.statSync(path.join(source, 'WINDOWS/WIN.COM')).isFile(), 'Requires a retained C drive with Windows installed');
    const probe = SetverControl ? 'SETTEST.COM' : Relaunch ? 'AGAIN95.COM' : CompatDriver ? 'DIRECT.COM' : 'BOOT95.COM';
    for (const file of [path.join(probes, probe), path.join(inputs, 'DESKTOP.EXE')])
        assert(fs.statSync(file).size > 0, 'Missing fixture: ' + file);
    const evidence = path.join(process.env.NTVDM_TEMP, 'private-drives');
    fs.mkdirSync(evidence, { recursive: true });
    const output = OutputRoot ? buildOwnedPath(OutputRoot) : scratchDirectory('stage2');
    if (OutputRoot) fs.mkdirSync(output);
    else fs.writeFileSync(path.join(evidence, 'latest-stage2.txt'), output + '\n');
    const out = name => path.join(output, name);
    const json = (name, data) => writeJson(out(name), data);
    const ascii = (file, lines) => fs.writeFileSync(file, lines.join('\r\n') + '\r\n', 'ascii');
    const digest = file => ({ Path: file, Hash: hashFile(file), Algorithm: 'SHA256' });
    const digests = dir => fs.readdirSync(dir, { withFileTypes: true }).filter(item => item.isFile())
        .map(item => digest(path.join(dir, item.name)));
    async function run(label, file, args, options = {}) {
        const receipt = await runOwned(file, args, { stdout: out(label + '.log'), stderr: out(label + '.err'),
            timeout: 30000, ...options });
        assert.equal(receipt.exit, 0, 'Failed ' + label + ': ' + output);
        return receipt;
    }
    function cmd(label, script, args) {
        return run(label, command, ['/d', '/v:off', '/s', '/c', cmdLine(script, args)],
            { windowsVerbatimArguments: true, timeout: 120000 });
    }
    function native(label, name, args) {
        return run(label, path.join(assets, name), args);
    }
    const copyBuild = await buildFixture(['x64', 'guest-tree-copy'], {
        stdout: out('guest-tree-copy-build.log'), stderr: out('guest-tree-copy-build.err')
    });
    assert.equal(copyBuild.exit, 0, 'Could not build the guest metadata copy fixture');
    const treeCopy = path.join(repo, 'build/.ninja/build-tools/guest-tree-copy.exe');
    function copyGuest(from, to, name) {
        return run(name, treeCopy, [from, to], { stdout: out(name + '.json'), timeout: 180000 });
    }

    let stageRoot;
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, bin) => {
        stageRoot = stage;
        const launcher = path.join(bin, 'run16.exe');
        const drive = path.join(stage, 'drivec');
        const windows = path.join(drive, 'WINDOWS');
        const systemIni = path.join(windows, 'SYSTEM.INI');
        const patch = path.join(windows, 'PATCH');
        const bootIni = path.join(windows, 'WIN.INI');
        const retire = () => retirePhysicalRuntimeUsers(inspectPhysicalRuntimeStage(stage), observer);
        const copyTo = (folder, name, target) => fs.copyFileSync(path.join(folder, name), path.join(target, name));
        const env = { ...process.env, ...ownedDesktop };
        for (const property of Object.keys(env)) if (property.toUpperCase() === 'PATH') delete env[property];
        env.PATH = bin + ';' + path.dirname(command);
        const assertFiles = (folder, names) => {
            for (const name of names) assert(fs.statSync(path.join(folder, name)).isFile(), 'Missing package file: ' + name);
        };

        fs.writeFileSync(out('stage.txt'), stage + '\n');
        saveRuntimeManifest(stage, out('components.json'));
        try {
            await copyGuest(source, drive, 'input-metadata');
            signal?.throwIfAborted();
            fs.mkdirSync(path.join(patch, 'TEMP'), { recursive: true });
            if (!SourcePackage) retireCopiedDrivers(patch);
            let names = ['KRNLEXEC.SYS', 'SETVER.EXE', 'w9xcore.sys', 'INSIGNIA.386', 'MLTITASK.386',
                'w9xcore.386', 'w9xtimer.386', 'W9XTIMER.DLL'];
            if (PackageProfile && !SourcePackage) names.push('w9xlfn.386', 'W9XLFN.DLL');
            if (SourcePackage) {
                assertFiles(patch, ['WIN.CMD', 'ROOT.DOS', 'W9XFAT.SYS', 'W9XFAT.DLL', 'INI.EXE', 'PIF.EXE', 'DRVCFG.CMD', 'w9xcore.sys']);
                json('first-stage-patch.json', digests(patch));
            } else for (const name of names) copyTo(assets, name, patch);

            if (CompatDriver) {
                if (SourcePackage) assert.equal(hashFile(path.join(patch, 'w9xcore.sys')), hashFile(CompatDriver), 'COMPAT95 selection differs');
                else fs.copyFileSync(CompatDriver, path.join(patch, 'w9xcore.sys'));
                for (const name of ['INIT95.COM', 'SETVER.EXE']) fs.rmSync(path.join(patch, name), { force: true });
                names = names.filter(name => name !== 'SETVER.EXE');
            } else {
                copyTo(probes, 'INIT95.COM', patch);
                names.push('INIT95.COM');
            }
            copyTo(probes, probe, patch);
            json('addons.json', [...names, probe].map(name => ({ name, sha256: hashFile(path.join(patch, name)) })));
            if (!CompatDriver) {
                const versions = SetverControl ? ['WIN.COM', 'VMM32.VXD', 'WININIT.EXE', 'SETTEST.COM'] : ['WIN.COM', 'VMM32.VXD'];
                for (const name of versions) {
                    const label = 'setver-' + name;
                    const report = out(label + '.txt');
                    await run(label, observer, [launcher, stage, report, '--wait', path.join(patch, 'SETVER.EXE'), patch, name,
                        '7.0', '--observation-timeout-ms', '20000'], { cwd: stage, env });
                    assert.match(fs.readFileSync(report, 'utf8'), /^exit=0x00000000\r?$/m, 'SETVER guest did not return zero');
                }
                json('setver-configured.json', digest(path.join(patch, 'SETVER.EXE')));
                retire();
            }
            if (!SourcePackage) {
                await cmd('configure-drivers', path.join(tools, 'common/DRVCFG.CMD'),
                    [systemIni, out('system.ini'), path.join(assets, 'INI.EXE'), 'install', 'C:\\WINDOWS',
                        'on=INSIGNIA.386;on=MLTITASK.386;on=w9xcore.386']);
                fs.copyFileSync(out('system.ini'), systemIni);
            }
            const rootDos = SourcePackage ? fs.readFileSync(path.join(patch, 'ROOT.DOS'), 'ascii').trim().toUpperCase() : 'C:\\WINDOWS';
            assert(/^[A-Z]:\\WINDOWS$/.test(rootDos) && rootDos[0] !== stage[0], 'Unsupported retained installation root');
            const witnessRun = ManualWitness ? '' : rootDos.slice(0, 2) + '\\' + (WitnessExe ? 'WITNESS.EXE' : 'DESKTOP.EXE');
            await native('configure-witness', 'INI.EXE', [bootIni, out('win.ini'), 'set', 'windows', 'run', witnessRun]);
            fs.copyFileSync(out('win.ini'), bootIni);
            const desktop = fs.readFileSync(path.join(inputs, 'DESKTOP.EXE'));
            for (const [placeholder, target] of [['@W31_BOOT_PATH@', 'C:\\DESKBOOT.BIN'], ['@W31_READY_PATH@', 'C:\\DESKRDY.BIN']]) {
                const index = desktop.indexOf(placeholder);
                assert(index >= 0 && index + 128 <= desktop.length, 'Missing desktop path slot');
                desktop.fill(0, index, index + 128);
                desktop.write(target, index, 'ascii');
            }
            fs.writeFileSync(path.join(drive, 'DESKTOP.EXE'), desktop);
            for (const name of ['DESKBOOT.BIN', 'DESKRDY.BIN', 'DESKREADY.BIN', 'DESKREAD.BIN', 'INITBEG.BIN', 'INITRET.BIN', 'INITCHEC.BIN']) {
                fs.rmSync(path.join(drive, name), { force: true });
            }
            for (const name of ['WININIT.INI', 'SYSTEM/VMM32.VXD', 'SYSTEM/KOMMCTRL.DLL', 'SYSTEM/COMMCTRL.DLL']) {
                const file = path.join(windows, name);
                if (fs.existsSync(file)) fs.copyFileSync(file, out('before-' + path.basename(name)));
            }

            const config = ['dos=high, umb', 'device=%SystemRoot%\\system32\\himem.sys', 'device=C:\\WINDOWS\\PATCH\\KRNLEXEC.SYS'];
            if (!CompatDriver) config.push('device=C:\\WINDOWS\\PATCH\\SETVER.EXE');
            config.push('files=128', 'device=C:\\WINDOWS\\PATCH\\w9xcore.sys /ROOT=C:\\WINDOWS', 'device=C:\\WINDOWS\\IFSHLP.SYS', 'device=C:\\W9XFAT.SYS');
            if (DosMode === '1') config.push('dosonly');
            const preserved = new Set(['COMSPEC', 'SYSTEMROOT', 'BLASTER', 'SOUND']);
            const auto = Object.keys(process.env).filter(name => /^[a-z_][a-z_0-9()]*$/i.test(name) && !preserved.has(name.toUpperCase()))
                .map(name => 'SET ' + name + '=');
            ascii(path.join(bin, 'CONFIG.NT'), config);
            ascii(path.join(bin, 'AUTOEXEC.NT'), ['@echo off', ...auto, 'SET PROMPT=$P$G', 'SET windir=C:\\WINDOWS',
                'SET winbootdir=C:\\WINDOWS', 'SET TEMP=C:\\WINDOWS\\PATCH\\TEMP', 'SET TMP=C:\\WINDOWS\\PATCH\\TEMP',
                'SET PATH=C:\\WINDOWS;C:\\WINDOWS\\SYSTEM;%SystemRoot%\\system32']);
            for (const name of ['CONFIG.NT', 'AUTOEXEC.NT']) copyTo(bin, name, output);
            copyTo(assets, 'W9XFAT.SYS', drive);
            if (!PackageProfile) copyTo(assets, 'W9XFAT.DLL', bin);
            json('extra-inputs.json', ['W9XFAT.SYS', 'W9XFAT.DLL'].map(name => digest(path.join(assets, name))).concat(digest(path.join(drive, 'DESKTOP.EXE'))));

            if (PackageProfile) {
                if (SourcePackage) {
                    const payload = path.join(drive, 'SETUPIN/PATCH');
                    assertFiles(payload, ['SETUP.CMD', 'WIN.CMD', 'DRVCFG.CMD', 'W9XFAT.SYS', 'W9XFAT.DLL', 'w9xcore.sys']);
                    json('source-package-inputs.json', digests(payload));
                } else {
                    const payload = path.join(stage, 'setup-package');
                    fs.mkdirSync(payload);
                    for (const name of names) copyTo(patch, name, payload);
                    for (const name of ['PIF.EXE', 'INI.EXE', 'W9XFAT.SYS', 'W9XFAT.DLL']) copyTo(assets, name, payload);
                    for (const name of ['SETUP.CMD', 'WIN.CMD']) copyTo(path.join(tools, 'win95-setup'), name, payload);
                    fs.copyFileSync(path.join(tools, 'common/DRVCFG.CMD'), path.join(payload, 'DRVCFG.CMD'));
                    // This is an installed-system fixture; only SourcePackage qualifies Setup handoff.
                    for (const name of ['WIN.CMD', 'DRVCFG.CMD', 'PIF.EXE', 'INI.EXE']) copyTo(payload, name, patch);
                    await cmd('install-drivers', path.join(patch, 'DRVCFG.CMD'),
                        [systemIni, out('installed-system.ini'), path.join(patch, 'INI.EXE'), 'install', rootDos,
                            'on=w9xlfn.386;on=INSIGNIA.386;on=MLTITASK.386;on=w9xcore.386;on=w9xtimer.386']);
                    fs.copyFileSync(out('installed-system.ini'), systemIni);
                    ascii(path.join(patch, 'ROOT.DOS'), [rootDos]);
                    for (const name of ['W9XFAT.SYS', 'W9XFAT.DLL']) copyTo(payload, name, patch);
                    assert.equal(fs.readFileSync(path.join(patch, 'ROOT.DOS'), 'ascii').trim(), rootDos);
                    assert(!fs.existsSync(path.join(patch, 'MOUSE.DRV')), 'Unexpected PATCH mouse copy');
                }
            }

            const runtime = path.join(stage, 'driveroot');
            const guestRoot = path.join(runtime, stage.slice(3));
            const empty = path.join(stage, 'empty');
            fs.mkdirSync(guestRoot, { recursive: true });
            fs.mkdirSync(empty);
            for (const name of ['system32', 'system', 'softpc', 'SYSTEM.INI', 'tests']) {
                const file = path.join(stage, name);
                if (fs.existsSync(file)) fs.cpSync(file, path.join(guestRoot, name), { recursive: true });
            }
            const mappings = [...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(letter => letter + '=' +
                (letter === stage[0] ? runtime : letter === 'C' || letter === rootDos[0] ? drive : empty));
            ascii(path.join(stage, 'ntvdm64.ini'), ['[Drives]', ...mappings]);
            copyTo(stage, 'ntvdm64.ini', output);
            fs.writeFileSync(path.join(drive, 'MARKER.TXT'), 'C', 'ascii');

            const report = out('observer.txt');
            const pif = path.join(stage, 'tests/BOOT95.PIF');
            let args;
            if (PackageProfile) {
                args = [command, stage, report, '/d', '/c', path.join(patch, 'WIN.CMD'),
                    '--observation-timeout-ms', String(timeout), '--observe-console-input-marker',
                    'DOSONLY', '--observe-console-input-escaped', DosMode + '\\r'];
            } else {
                await native('create-pif', 'PIF.EXE', ['create', pif, '--title', 'Win95 Setup',
                    '--program', 'C:\\WINDOWS\\PATCH\\' + probe, '--directory', 'C:\\WINDOWS', '--arguments', ' ',
                    '--config', path.join(bin, 'CONFIG.NT'), '--autoexec', path.join(bin, 'AUTOEXEC.NT'),
                    '--close-on-exit', '--w386-max-xms', '65535', '--w386-flags', '0x1003', '--nt31-flags', '1']);
                fs.copyFileSync(pif, path.join(guestRoot, 'tests/BOOT95.PIF'));
                fs.copyFileSync(pif, out('BOOT95.PIF'));
                args = [launcher, stage, report, '--wait', pif, '--observation-timeout-ms', String(timeout)];
            }
            if (ExtraVdd) {
                fs.copyFileSync(ExtraVdd, path.join(patch, path.basename(ExtraVdd)));
                env.PATH = patch + ';' + env.PATH;
            }
            if (WitnessExe) fs.copyFileSync(WitnessExe, path.join(drive, 'WITNESS.EXE'));
            if (ExtraVxd) {
                const name = path.basename(ExtraVxd);
                assert(/^[a-z0-9_]{1,8}\.386$/i.test(name), 'VxD needs an 8.3 name');
                fs.copyFileSync(ExtraVxd, path.join(patch, name));
                const bytes = fs.readFileSync(systemIni, 'latin1');
                const header = /^\[386Enh\]\r?$/im;
                assert.match(bytes, header, 'Missing 386Enh section');
                const entry = 'device=C:\\WINDOWS\\PATCH\\' + name;
                if (!bytes.split(/\r?\n/).some(line => line.trimEnd().toLowerCase() === entry.toLowerCase())) {
                    fs.writeFileSync(systemIni, bytes.replace(header, '[386Enh]\r\n' + entry + '\r'), 'latin1');
                }
            }
            if (DisabledVxd.length) {
                disableSetupVxds(patch, output, !!PackageProfile, DisabledVxd);
                json('disabled-vxd.json', DisabledVxd);
            }
            if (EarlyCompat) {
                const win = path.join(patch, 'WIN.CMD');
                const before = fs.readFileSync(win, 'ascii').replaceAll('\r\n', '\n');
                const first = '>>"%WORK%\\CONFIG.NT" echo device=%DOSROOT%\\IFSHLP.SYS';
                const second = '>>"%WORK%\\CONFIG.NT" echo device=%DOSPATCH%w9xcore.sys /ROOT=%DOSROOT%%LOGO_OPTION%';
                if (!before.includes(second + '\n' + first)) {
                    assert(before.includes(first + '\n' + second), 'Unexpected CONFIG order');
                    fs.writeFileSync(win, before.replace(first + '\n' + second, second + '\n' + first).replaceAll('\n', '\r\n'), 'ascii');
                }
            }
            json('selected-prototype-inputs.json', [CompatDriver, WitnessExe, ExtraVxd, ExtraVdd].filter(Boolean).map(digest));
            if (IgnoreSerialWarnings) env.MVDM_OBSERVER_SERIAL_NTVDM = path.join(bin, 'ntvdm.exe');

            let completed;
            try {
                completed = await runOwned(observer, args, { cwd: stage, env, stdout: out('observer.log'), stderr: out('observer.err'),
                    timeout: timeout + 15000, signal, onSpawn: pid => json('run.json', {
                        pid, start: new Date().toISOString(), arguments: args, relaunch: !!Relaunch, setverControl: !!SetverControl,
                        compatVersion: !!CompatDriver, packageProfile: !!PackageProfile, sourcePackage: !!SourcePackage,
                        dosMode: DosMode, manualWitness: !!ManualWitness
                    }) });
            } catch (error) {
                if (error !== signal?.reason) throw error;
            }
            for (const name of PackageProfile ? ['CONFIG.NT', 'AUTOEXEC.NT', 'WIN.PIF'] : []) {
                if (fs.existsSync(path.join(patch, name))) copyTo(patch, name, output);
            }
            if (completed) {
                assert.equal(completed.exit, 0, 'Stage2 observer failed');
                assert.match(fs.readFileSync(report, 'utf8'), /^result=(?:exited|timeout)\r?$/m, 'Incomplete stage2 observation');
            }
        } finally {
            retire();
            if (fs.existsSync(drive)) await copyGuest(drive, out('retained-drivec'), 'file-metadata');
        }
    }, { testFiles: [path.join(probes, probe)], retireOwnedUsers: true, removeOnExit: true });
    json('cleanup.json', { stageRemoved: !fs.existsSync(stageRoot), scopeStopped: true, completionNotInferred: true });
    return output;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const output = await runSetupStage2(readOptions(process.argv.slice(2)));
    console.log('Stopped Win95 Setup stage2 observation: ' + output);
}
