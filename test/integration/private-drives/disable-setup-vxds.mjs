import { shortPattern } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import { spawnSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { scratchDirectory, buildOwnedPath, repo } from '../../support/fixture-process.mjs';

import { inspectPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const ini = path.join(repo, 'assets/release/addon.tools/INI.EXE');

function execute(args) {
    const result = spawnSync(ini, args, { encoding: 'latin1', timeout: 10000 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, 'INI editor failed: ' + result.stderr.trim());
    return result.stdout;
}

export function disableSetupVxds(patch, evidence, packageProfile, disabled) {
    if (!disabled.length) return;
    for (const name of disabled) assert(/^[a-z0-9_]{1,8}\.386$/i.test(name), 'Disabled VxD needs an 8.3 name');
    assert.equal(new Set(disabled.map(name => name.toLowerCase())).size, disabled.length, 'Duplicate disabled VxD request');
    const output = fs.realpathSync(evidence);
    const physical = fs.realpathSync(patch);
    assert.equal(path.resolve(evidence).toLowerCase(), output.toLowerCase(), 'Linked evidence root');
    assert.equal(path.resolve(patch).toLowerCase(), physical.toLowerCase(), 'Linked guest patch directory');
    buildOwnedPath(output);
    assert.equal(path.basename(physical).toUpperCase(), 'PATCH', 'Expected staged guest PATCH directory');
    const relative = path.relative(output, physical);
    if (path.isAbsolute(relative) || relative.startsWith('..')) {
        const stage = new RegExp(String.raw`^(${shortPattern}\\[0-9a-f])\\drivec\\windows\\patch$`, 'i').exec(physical)?.[1];
        assert(stage, 'Expected test-owned Win95 fixture or runtime stage');
        inspectPhysicalRuntimeStage(stage);
    }
    const system = path.join(patch, '..', 'SYSTEM.INI');
    const launcher = path.join(patch, 'WIN.CMD');
    const rows = execute(['list', system]).split(/\r?\n/).map(line => line.split('\t'));
    let editedLauncher = packageProfile ? fs.readFileSync(launcher, 'latin1') : '';
    const occurrences = [];
    for (const name of disabled) {
        const matches = rows.filter(([, state, section, key, value]) =>
            state?.toLowerCase() === 'active' && section?.toLowerCase() === '386enh' && key?.toLowerCase() === 'device' &&
            path.win32.basename(value.trim().replaceAll('"', '')).toLowerCase() === name.toLowerCase());
        assert.equal(matches.length, 1, 'Disabled VxD control requires exactly one existing entry');
        occurrences.push(Number(matches[0][0]));
        if (packageProfile) {
            const setting = new RegExp('\\bon=' + name.replace('.', '\\.') + '(?=[;"])', 'gi');
            assert.equal([...editedLauncher.matchAll(setting)].length, 1, 'Disabled VxD requires exactly one launcher setting');
            editedLauncher = editedLauncher.replace(setting, 'off=' + name);
        }
    }
    const work = scratchDirectory('disable-vxd', evidence);
    let current = system;
    try {
        for (const [index, occurrence] of occurrences.sort((a, b) => b - a).entries()) {
            const next = path.join(work, index + '.ini');
            execute([current, next, packageProfile ? 'comment' : 'delete', '386Enh', 'device', '--occurrence', String(occurrence)]);
            current = next;
        }
        fs.copyFileSync(current, system);
        if (packageProfile) fs.writeFileSync(launcher, editedLauncher, 'latin1');
    } finally {
        for (const name of fs.readdirSync(work)) fs.unlinkSync(path.join(work, name));
        fs.rmdirSync(work);
    }
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const [patch, evidence, profile, ...names] = process.argv.slice(2);
    assert(patch && evidence && /^[01]$/.test(profile), 'Expected patch path, evidence path, profile 0/1 and driver names');
    disableSetupVxds(patch, evidence, profile === '1', names);
}
