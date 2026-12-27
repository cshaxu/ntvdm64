import { verifyMenuWitnesses } from './verify-wow-menus.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { withEvidence, buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { Case: kind, BuildRoot } = fixtureOptions(['Case', 'BuildRoot']);
assert(['window-borrow', 'task-order'].includes(kind), 'Unknown lifecycle fixture case: ' + kind);
const retirementCases = ['menu-resource', 'menu-cleanup', 'process-retirement', 'retirement-lock'];
const target = 'wow-lifecycle-' + kind;
await withEvidence('wow-lifecycle', BuildRoot, async out => {
const file = name => path.join(out, name);
const built = await buildFixture(['x86', target], { stdout: file('build.log') });
assert.equal(built.exit, 0, 'Native lifecycle build failed: ' + file('build.log'));
const cache = path.join(repo, 'build/.ninja/msvc-x86-release', 'wow-lifecycle');

async function runFixture(binary, args, evidence, timeout) {
    const executable = file(binary);
    fs.copyFileSync(path.join(cache, evidence.input), executable, fs.constants.COPYFILE_EXCL);
    if (evidence.hash) {
        const csvPath = '"' + executable.replaceAll('"', '""') + '"';
        fs.writeFileSync(file(evidence.hash), '"Algorithm","Hash","Path"\n"SHA256","' + hashFile(executable) + '",' + csvPath + '\n');
    }
    const result = await runOwned(executable, args, {
        stdout: file(evidence.stdout), stderr: file(evidence.stderr), timeout,
        onSpawn: pid => writeJson(file(evidence.process), {
            pid, start: new Date().toISOString(), case: evidence.kind ?? kind, deadlineSeconds: timeout / 1000, executable
        })
    });
    fs.writeFileSync(file(evidence.exit), String(result.exit) + '\n');
    return { exit: result.exit, stdout: fs.readFileSync(file(evidence.stdout), 'utf8'), stderr: fs.readFileSync(file(evidence.stderr), 'utf8') };
}

if (kind === 'window-borrow') {
    // The first page and a subsequent page must both survive each failed allocation or publication step.
    for (const suffix of [[], ['next']]) for (const step of [1, 2, 3, 4]) {
        const name = `entry-${suffix[0] ?? 'first'}-${step}`;
        const result = await runFixture(name + '.exe', ['1024', String(step), ...suffix], {
            input: 'wow-window-entry-scale.exe', stdout: name + '.txt', stderr: name + '.err',
            process: name + '.json', exit: name + '.exit'
        }, 60000);
        assert.equal(result.exit, 0, name);
        assert.match(result.stdout, /^ENTRY count=1024 .*code_bytes=16384 /m);
    }
}

for (const item of (kind === 'window-borrow' ? [kind, 'original-hook-cleanup', ...retirementCases] : [kind])) {
    const primary = item === kind;
    const prefix = primary ? '' : item + '-';
    const input = item === 'task-order' ? 'lifecycle-host-task.exe' : 'lifecycle-' + item + '.exe';
    const result = await runFixture(prefix + 'fixture.exe', [], {
        input, kind: item,
        stdout: prefix + 'stdout.txt', stderr: prefix + 'stderr.txt', process: prefix + 'fixture-process.json',
        exit: prefix + 'fixture-exit.txt', hash: prefix + 'artifact.csv'
    }, 60000);
    const output = [...result.stdout.split(/\r?\n/), ...result.stderr.split(/\r?\n/)];
    const unavailable = output.find(line => /^WOW_PAGE_DOMAIN_DESKTOP_UNAVAILABLE error=\d+$/i.test(line));
    if (result.exit === 2 && unavailable) throw new Error('Isolated page-domain desktop is unavailable: ' + unavailable);
    assert.equal(result.exit, 0, 'Task cleanup fixture failed: ' + item);
    const has = pattern => output.some(line => pattern.test(line));
    verifyWitnesses(item, has);
    for (const text of [result.stdout, result.stderr]) if (text) console.log(text.trimEnd());
    console.log('WOW_FIXTURE_OK case=' + item);
}

function verifyWitnesses(item, has) {
    if (retirementCases.includes(item)) return verifyMenuWitnesses(item, has);
    if (item === 'task-order') {
        assert(has(/^WOW_TASK_PAIR sent_only=1 quit=39 survivor=7$/), 'Missing task pair and quit ordering');
        assert(has(/^WOW_HOST_TASK checks=[1-9]\d+ reports=2 task=7 version=778$/), 'Missing host task run');
        return;
    }
    if (item === 'original-hook-cleanup') {
        assert(has(/^WOW_ORIGINAL_HOOK_CLEANUP errors=0 removed=1 foreign_preserved=1 failed_unhook_cleared=1 reusable=1$/));
        return;
    }
    // The real page fixture now runs the full cycle together. USER32 owns
    // classes, graph membership, nested callbacks and destruction.
    verifyMenuWitnesses('window-borrow', has);
    assert(has(/^WOW_USER_THUNK_SCOPE errors=0 calls=4 exception=1$/));
    assert(has(/^WOW_TYPED_CLASS_EXTRA_AND_PREDECESSOR errors=0$/));
    assert(has(/^WOW_TYPED_PROCEDURE_CALLERS errors=0 actual_wu32=4 guest_ffff=1 setters=4 getters=4$/));
    for (const marker of ['WOW_PAGE_DOMAIN_LIFECYCLE_OK', 'WOW_NATIVE_CLASS_OK',
        'WOW_CLASS_DISPATCH_OK', 'WOW_HWND_REUSE_OK',
        'WOW_NATIVE_DIALOG_OK', 'WOW_NATIVE_GRAPH_OK', 'WOW_CALLBACK_BORROWS_OK']) {
        assert(has(new RegExp('^' + marker + '$')), 'Missing ' + marker);
    }
}
});
