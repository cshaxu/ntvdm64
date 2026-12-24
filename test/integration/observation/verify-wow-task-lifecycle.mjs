import { taskImage, verifyTaskWitnesses } from './verify-wow-task-host.mjs';
import { verifyMenuWitnesses } from './verify-wow-menus.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { withEvidence, buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const caseNames = [
    'original-hook-cleanup', 'task-lifecycle', 'process-retirement', 'menu-cleanup', 'menu-resource', 'page-domain',
    'native-dispatch-gate', 'window-procedure', 'standard-class', 'class-query', 'class-procedure', 'class-lifetime',
    'dialog-lifecycle', 'init-notification', 'start-notification', 'native-send', 'native-reply', 'native-nested',
    'native-seen', 'native-identity', 'native-foreign', 'native-indirect', 'task-order', 'class-client', 'window-borrow',
    'window-reclaim', 'graph-snapshot', 'thunk-scope', 'native-creation', 'task-close-result'
];
const switchNames = ['InitRollback', 'CreationUnwind', 'RetirementLockProbe', 'OriginalModalOnly', 'InitialPublicationOnly',
    'RealDialogLifecycleOnly', 'TerminalSchedule', 'CallbackGraphOverlap', 'HookGraphOverlap'];
const options = fixtureOptions([], ['Case', 'BuildRoot', ...switchNames]);
const requested = (options.Case ?? 'task-lifecycle').toLowerCase();
assert(caseNames.includes(requested), 'Unknown lifecycle fixture case: ' + requested);
for (const key of switchNames) assert(options[key] === undefined || /^[01]$/.test(options[key]), key + ' requires 0 or 1');
const enabled = key => options[key] === '1';
const selectedCase = ['page-domain', 'dialog-lifecycle'].includes(requested) ? 'window-borrow' : requested;
const initRollback = enabled('InitRollback');
const creationUnwind = enabled('CreationUnwind');
const retirementLockProbe = enabled('RetirementLockProbe');
const hookGraphOverlap = enabled('HookGraphOverlap');
const callbackGraphOverlap = enabled('CallbackGraphOverlap') || hookGraphOverlap;
const terminalSchedule = enabled('TerminalSchedule') || callbackGraphOverlap;
const initialPublicationOnly = enabled('InitialPublicationOnly');
const realDialogLifecycleOnly = enabled('RealDialogLifecycleOnly') || requested === 'dialog-lifecycle' || terminalSchedule;
const originalModalOnly = enabled('OriginalModalOnly') || realDialogLifecycleOnly;
assert(!initRollback || selectedCase === 'task-lifecycle', 'InitRollback requires task-lifecycle');
assert(!retirementLockProbe || (selectedCase === 'task-lifecycle' && !initRollback), 'RetirementLockProbe requires ordinary task-lifecycle');
assert(!creationUnwind || selectedCase === 'native-creation', 'CreationUnwind requires native-creation');
assert(!originalModalOnly || selectedCase === 'window-borrow', 'OriginalModalOnly requires window-borrow');
assert(!initialPublicationOnly || selectedCase === 'window-borrow', 'InitialPublicationOnly requires window-borrow');
assert(!initialPublicationOnly || !originalModalOnly, 'InitialPublicationOnly and OriginalModalOnly are exclusive');

const kinds = [
    [hookGraphOverlap, 'hook-graph'], [callbackGraphOverlap, 'callback-graph'], [terminalSchedule, 'terminal-schedule'],
    [initialPublicationOnly, 'initial-publication'], [realDialogLifecycleOnly, 'dialog-lifecycle'],
    [originalModalOnly, 'original-modal'], [retirementLockProbe, 'retirement-lock'], [creationUnwind, 'creation-unwind'],
    [initRollback, 'init-rollback'], [selectedCase === 'task-lifecycle', 'task']
];
const kind = kinds.find(([active]) => active)?.[1] ?? selectedCase;
const page = ['class-query', 'class-lifetime', 'class-client', 'window-procedure', 'native-dispatch-gate', 'thunk-scope',
    'window-borrow', 'graph-snapshot', 'standard-class', 'class-procedure', 'native-creation',
    'creation-unwind', 'window-reclaim', 'original-modal', 'initial-publication', 'dialog-lifecycle',
    'terminal-schedule', 'callback-graph', 'hook-graph'].includes(kind);
const retirementCases = ['menu-resource', 'menu-cleanup', 'process-retirement', 'retirement-lock'];
const target = selectedCase === 'task-close-result' ? 'wow-task-close-result' : 'wow-lifecycle-' + kind;
await withEvidence('wow-lifecycle', options.BuildRoot, async out => {
const file = name => path.join(out, name);
const built = await buildFixture(['x86', target], { stdout: file('build.log') });
assert.equal(built.exit, 0, 'Native lifecycle build failed: ' + file('build.log'));
const cache = path.join(repo, 'build/.ninja/msvc-x86-release',selectedCase === 'task-close-result' ? 'wow32' : 'wow-lifecycle');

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
            pid, start: new Date().toISOString(), case: evidence.kind ?? selectedCase, deadlineSeconds: timeout / 1000, executable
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

if (selectedCase === 'task-close-result') {
    for (const [name, args, marker] of [
        ['task-close', [], /^WOW_TASK_CLOSE_RESULT .*success-reopen=0\r?$/mi],
        ['task-close-failures', ['--failures'], /^WOW_TASK_CLOSE_FAILURES .*balanced=1\r?$/mi]
    ]) {
        const result = await runFixture(name + '.exe', args, {
            input: name === 'task-close' ? 'task-close-result.exe' : 'task-close-result-failures.exe', stdout: name + '.stdout.log', stderr: name + '.stderr.log',
            process: name + '.process.json', exit: name + '.exit'
        }, 30000);
        assert.equal(result.exit, 0, 'Task-close fixture failed: ' + name);
        assert.match(result.stdout, marker);
        console.log(result.stdout.trimEnd());
    }
} else for (const item of (kind === 'window-borrow' ? [kind, 'original-hook-cleanup', ...retirementCases] : [kind])) {
    const primary = item === kind;
    const prefix = primary ? '' : item + '-';
    const input = primary && page ? 'lifecycle-window-borrow.exe' : taskImage(item);
    const result = await runFixture(prefix + 'fixture.exe', [], {
        input, kind: primary ? selectedCase : item,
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
    console.log('WOW_FIXTURE_OK case=' + (primary ? selectedCase : item));
}

function verifyWitnesses(item, has) {
    if (retirementCases.includes(item)) return verifyMenuWitnesses(item, has);
    if (!page || item !== kind) return verifyTaskWitnesses(item, has);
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
