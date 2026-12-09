import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { Case, LogicOnly = '0', BuildRoot } = fixtureOptions(['Case', 'BuildRoot'], ['LogicOnly']);
const selected = Case.toLowerCase();
const markers = {
    hook: /^WOW_HOOK_CREATION_GUARD errors=0 enrollment=6 accepted=1 rollback=4\r?$/im,
    idle: /^WOW_IDLE_HOOK_GUARD errors=0 calls=5 nested=1 exception=1 denied=2 foreign=2 retired=1 worker_shared=1\r?$/im,
    'common-dialog': /^WOW_COMMDLG_EXIT_GUARD errors=0 entries=3 resource_branch=1 nested=1 exception=1 denied=3 early_order=1 rejected_free=1\r?$/im,
    menu: /^WOW_CREATION_MENU errors=0 loads=6\r?$/im
};
assert(Object.hasOwn(markers, selected), 'Invalid WOW creation fixture: ' + Case);
assert(/^[01]$/.test(LogicOnly) && (LogicOnly === '0' || selected === 'idle'), 'LogicOnly is valid only for the idle fixture');
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const file = name => path.join(root, name);
const result = await buildFixture(['x86', 'wow-creation-' + selected], { stdout: file('build.log') });
assert.equal(result.exit, 0, 'Native creation fixture build failed: ' + file('build.log'));
const image = file('fixture.exe');
fs.copyFileSync(path.join(repo, 'build/.ninja/msvc-x86-release/wow32/creation-' + selected + '.exe'), image, fs.constants.COPYFILE_EXCL);
const run = await runOwned(image, LogicOnly === '1' ? ['--logic-only'] : [], {
    stdout: file('stdout.txt'), stderr: file('stderr.txt'), timeout: 30000,
    onSpawn: pid => writeJson(file('process.json'), {
        pid, start: new Date().toISOString(), deadline: new Date(Date.now() + 30000).toISOString()
    })
});
fs.writeFileSync(file('fixture-exit.txt'), String(run.exit) + '\n');
const output = fs.readFileSync(file('stdout.txt'), 'utf8') + '\n' + fs.readFileSync(file('stderr.txt'), 'utf8');
console.log(output.trimEnd());
assert.equal(run.exit, 0, 'Creation fixture failed');
assert.match(output, markers[selected], 'Creation fixture completion assertions missing');
if (selected === 'idle') {
    const chain = LogicOnly === '1' ? /^WOW_IDLE_NATIVE_CHAIN unavailable=logic-only\r?$/im
        : /^WOW_IDLE_NATIVE_CHAIN errors=0 next=[1-9][0-9]* registered_and_unregistered=1 direct_not_forwarded=1 trigger=private-queue foreground_notification=not-exercised\r?$/im;
    assert.match(output, chain, 'Idle hook forwarding witness missing');
}
if (selected === 'common-dialog') {
    assert.match(output, /^WOW_COMMDLG_RESOURCE_FAILURE errors=0 fatal_edges=3 skipped_free=0\r?$/im);
    assert.match(output, /^WOW_COMMDLG_RESOURCE_ASSOCIATION errors=0 bound_before_callback=1 consumed_before_release=1 failures_fatal=2\r?$/im);
    assert.match(output, /^WOW_UNINITIALIZED_CLEANUP errors=0 exact_td=1 foreign_rejected=1 committed_rejected=1 retired_rejected=1\r?$/im);
}
console.log('WOW_CREATION_BOUNDARY_OK case=' + selected);
