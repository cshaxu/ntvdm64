import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { Case, LogicOnly = '0', BuildRoot } = fixtureOptions(['Case', 'BuildRoot'], ['LogicOnly']);
const selected = Case.toLowerCase();
const markers = {
    hook: /^WOW_HOOK_CONTEXT errors=0 nested=1 exception=1\r?$/im,
    idle: /^WOW_IDLE_REGISTRATION errors=0 task_cleanup=1 async_retire=1 native=[01]\r?$/im,
    'common-dialog': /^WOW_COMMDLG_EXIT_GUARD errors=0 nested=1 exception=1 denied=3 fatal_edges=3 destruction_paths=2\r?$/im,
    menu: /^WOW_CREATION_MENU errors=0 loads=5 unlocks=3 frees=4\r?$/im
};
assert(selected === 'all' || Object.hasOwn(markers, selected), 'Invalid WOW creation fixture: ' + Case);
assert(/^[01]$/.test(LogicOnly) && (LogicOnly === '0' || selected === 'idle'), 'LogicOnly is valid only for the idle fixture');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const log = path.join(root, 'build.log');
const target = selected === 'all' ? 'wow-creation' : 'wow-creation-' + selected;
const result = await buildFixture(['x86', target], { stdout: log });
assert.equal(result.exit, 0, 'Native creation fixture build failed: ' + log);
if (selected === 'all') {
    for (const name of Object.keys(markers)) await verify(name, false);
    await verify('idle', true);
} else await verify(selected, LogicOnly === '1');

async function verify(name, logic) {
    const dir = selected === 'all' ? path.join(root, logic ? 'idle-logic' : name) : root;
    if (dir !== root) fs.mkdirSync(dir);
    const file = leaf => path.join(dir, leaf);
    const image = file('fixture.exe');
    fs.copyFileSync(path.join(repo, 'build/.ninja/msvc-x86-release/wow32/creation-' + name + '.exe'), image, fs.constants.COPYFILE_EXCL);
    const run = await runOwned(image, logic ? ['--logic-only'] : [], {
        stdout: file('stdout.txt'), stderr: file('stderr.txt'), timeout: 30000,
        onSpawn: pid => writeJson(file('process.json'), {
            pid, start: new Date().toISOString(), deadline: new Date(Date.now() + 30000).toISOString()
        })
    });
    fs.writeFileSync(file('fixture-exit.txt'), String(run.exit) + '\n');
    const output = fs.readFileSync(file('stdout.txt'), 'utf8') + '\n' + fs.readFileSync(file('stderr.txt'), 'utf8');
    console.log(output.trimEnd());
    assert.equal(run.exit, 0, 'Creation fixture failed');
    assert.match(output, markers[name], 'Creation fixture completion assertions missing');
    if (name === 'idle') assert.match(output, logic ? /native=0/ : /native=1/);
    console.log('WOW_CREATION_BOUNDARY_OK case=' + name + (logic ? '-logic' : ''));
}
