import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { freshEvidence, repo, writeJson } from '../../support/fixture-process.mjs';
import { runSetupCommand, withShortSetupStage } from '../tools/setup/win95-setup-fixture.mjs';
import { disableSetupVxds } from '../private-drives/disable-setup-vxds.mjs';

const out = freshEvidence('Output');
const results = [];
let sequence = 0;
for (const name of ['direct', 'profile', 'multiple', 'missing-setting', 'duplicate-setting', 'invalid-name', 'duplicate-device']) {
    const task = path.join(out, String(sequence++));
    const install = path.join(task, 'W');
    const patch = path.join(install, 'PATCH');
    const file = path.join(patch, 'WIN.CMD');
    const sys = path.join(install, 'SYSTEM.INI');
    fs.mkdirSync(patch, { recursive: true });
    fs.copyFileSync(path.join(repo, 'tools/common/drvcfg.cmd'), path.join(patch, 'DRVCFG.CMD'));
    fs.copyFileSync(path.join(repo, 'assets/release/INI.EXE'), path.join(patch, 'INI.EXE'));
    fs.writeFileSync(path.join(patch, 'ROOT.DOS'), 'C:\\WINDOWS');
    for (const input of ['LOCALE.EXE', 'NLSSET.COM', 'PIF.EXE', 'KRNLEXEC.SYS', 'w9xcore.sys', 'INSIGNIA.386', 'MLTITASK.386',
        'w9xcore.386', 'w9xlfn.386', 'W9XLFN.DLL', 'w9xtimer.386', 'W9XTIMER.DLL']) {
        fs.copyFileSync(path.join(repo, 'assets/release', input), path.join(patch, input));
    }
    fs.writeFileSync(path.join(install, 'WIN.COM'), 'presence-only fixture');
    fs.writeFileSync(path.join(install, 'COMMAND.COM'), 'fixture');
    fs.writeFileSync(path.join(install, 'SYSTEM.CB'), '[intl]\r\nSystemLocale=00000804\r\nOEMCP=936\r\n');
    const lfn = 'device=C:\\WINDOWS\\PATCH\\w9xlfn.386\r\n';
    const source = '[386Enh]\r\n' + ['INSIGNIA', 'MLTITASK', 'w9xtimer']
        .map(name => 'device=C:\\WINDOWS\\PATCH\\' + name + '.386\r\n').join('') + lfn + (name === 'duplicate-device' ? lfn : '') +
        'device=C:\\WINDOWS\\PATCH\\w9xcore.386\r\ndevice=KEEP.386\r\n';
    fs.writeFileSync(sys, source, 'latin1');
    let original = fs.readFileSync(path.join(repo, 'tools/win95-setup/WIN.CMD'), 'latin1');
    if (name === 'missing-setting') original = original.replace('on=w9xlfn.386', 'off=w9xlfn.386');
    if (name === 'duplicate-setting') original = original.replace('on=w9xlfn.386', 'on=w9xlfn.386;on=w9xlfn.386');
    fs.writeFileSync(file, original, 'latin1');
    const disabled = name === 'invalid-name' ? ['../bad.386'] : ['W9XLFN.386'];
    if (name === 'multiple') disabled.push('w9xcore.386');
    const packageProfile = name !== 'direct';
    const run = () => disableSetupVxds(patch, task, packageProfile, disabled);
    const expected = {
        'invalid-name': /Disabled VxD needs an 8.3 name/,
        'missing-setting': /Disabled VxD requires exactly one launcher setting/,
        'duplicate-setting': /Disabled VxD requires exactly one launcher setting/,
        'duplicate-device': /Disabled VxD control requires exactly one existing entry/
    }[name];
    if (expected) {
        assert.throws(run, expected);
        assert.equal(fs.readFileSync(file, 'latin1'), original, 'Rejected profile modified WIN.CMD');
        assert.equal(fs.readFileSync(sys, 'latin1'), source, 'Rejected profile modified SYSTEM.INI');
    } else {
        run();
        if (packageProfile) {
            const bin = path.join(task, 'bin'); fs.mkdirSync(bin);
            fs.writeFileSync(path.join(bin, 'run16.cmd'), '@echo off\r\nexit /b 0\r\n');
            const stdin = path.join(task, 'choice.txt'); fs.writeFileSync(stdin, '0\r\n');
            await withShortSetupStage(async stage => {
                const copy = path.join(stage, 'W');
                fs.cpSync(install, copy, { recursive: true });
                const result = await runSetupCommand(path.join(copy, 'PATCH/WIN.CMD'), [], {
                    out: task, name: 'launch', cwd: stage, stdin,
                    env: {...process.env, PATH: bin + ';' + process.env.PATH}
                });
                assert.equal(result.exit, 0, 'Actual launcher regeneration failed');
                fs.copyFileSync(path.join(copy, 'SYSTEM.INI'), sys);
            });
        } else assert.equal(fs.readFileSync(file, 'latin1'), original, 'Direct mode changed launcher');
        const loaded = fs.readFileSync(sys, 'latin1').split(/\r?\n/).filter(line => /^device\s*=/i.test(line))
            .map(line => path.win32.basename(line.split('=')[1].trim()).toLowerCase());
        for (const adapter of disabled) assert(!loaded.includes(adapter.toLowerCase()), 'Driver re-enabled: ' + adapter);
        assert(loaded.includes('keep.386'), 'Unrelated driver lost');
        if (name !== 'multiple') assert(loaded.includes('w9xcore.386'), 'Other adapter lost');
    }
    results.push({ name, passed: true, expectedRefusal: expected?.source });
}
writeJson(path.join(out, 'result.json'), { passed: true, results });
console.log('PASS ' + results.length + ' DisabledVxd direct/profile/refusal cases');
