import assert from 'node:assert/strict';
import { spawn, spawnSync } from 'node:child_process';
import { once } from 'node:events';
import fs from 'node:fs';
import path from 'node:path';
import { freshGuestProbePath, freshShortGuestPath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { freshEvidence, writeJson } from '../../support/fixture-process.mjs';
import { runWin31Identity } from '../ntvdm64-386/verify-win31-identity.mjs';
import { invokeRuntimeCmd } from './runtime-package.mjs';

const task = freshEvidence('OutputRoot');
const source = path.join(task, 'source');
fs.mkdirSync(source);
fs.mkdirSync(path.join(source, 'PATCH'));
fs.writeFileSync(path.join(source, 'PATCH/A.TXT'), 'original');
const results = [];

const createProbe = args => invokeRuntimeCmd('test/integration/setup/create-guest-probe.cmd', args);
const marker = '.ntvdm64-guest-owner';
process.env.LOCALAPPDATA = path.join(task, 'local-profile');
const local = path.join(process.env.LOCALAPPDATA, 'Temp', 'probe');
fs.mkdirSync(path.dirname(local), { recursive: true });
assert.equal(createProbe([local, task, '--local']).status, 2);
assert(!fs.existsSync(local));
fs.mkdirSync(local);
fs.writeFileSync(path.join(local, marker), task);
assert.throws(() => removeGuestProbeCopy(local, task, source, { local: true }), /outside the owned guest copy/);
assert(fs.existsSync(local));
await assert.rejects(runWin31Identity({ LocalDirectoryControl: true }), /LocalDirectoryControl is disabled/);
results.push('Physical system-drive probe creation, cleanup and Win31 control disabled');

function create(destination) {
    const result = createProbe([destination, task]);
    assert.equal(result.status, 0, result.stdout + result.stderr);
    return destination;
}

for (let length = 2; length <= 12; ++length) {
    const target = freshShortGuestPath(length);
    assert.equal(path.basename(target).length, length);
    assert.match(path.basename(target), /^[a-z0-9]{1,8}(\.[a-z0-9]{1,3})?$/);
    assert(!fs.existsSync(target));
    removeGuestProbeCopy(create(target), task, source);
    assert(!fs.existsSync(target));
}
assert.throws(() => freshShortGuestPath(13), /equal-length/);
results.push('DOS 8.3 path lengths 2 through 12 and overlong rejection');

const first = freshShortGuestPath(3);
const second = freshShortGuestPath(3);
assert.notEqual(first, second);
removeGuestProbeCopy(first, task, source);
const reused = freshShortGuestPath(3);
assert.equal(reused, first);
removeGuestProbeCopy(reused, task, source);
removeGuestProbeCopy(second, task, source);
results.push('Occupied slot skipped and released slot reused');

const target = create(freshShortGuestPath(8));
let child;
let childExit;
try {
    const wrong = path.join(task, 'wrong');
    fs.mkdirSync(wrong);
    assert.throws(() => removeGuestProbeCopy(target, wrong, source), /owner differs/);
    const linkedTask = path.join(task, 'linked-task');
    fs.symlinkSync(task, linkedTask, 'junction');
    try {
        assert.throws(() => removeGuestProbeCopy(target, linkedTask, source), /Linked evidence/);
    } finally {
        fs.unlinkSync(linkedTask);
    }
    for (const name of ['.git', 'linked']) {
        const item = path.join(target, name);
        if (name === '.git') fs.writeFileSync(item, 'fixture');
        else fs.symlinkSync(source, item, 'junction');
        try {
            assert.throws(() => removeGuestProbeCopy(target, task, source), /links or version-control/);
        } finally {
            fs.unlinkSync(item);
        }
    }
    results.push('Wrong owner, linked evidence, Git data and junction rejected');

    child = spawn(process.execPath, ['-e', 'process.stdin.resume()', path.join(target, 'busy')], {
        windowsHide: true, stdio: ['pipe', 'ignore', 'ignore']
    });
    childExit = once(child, 'close');
    await once(child, 'spawn');
    assert.throws(() => removeGuestProbeCopy(target, task, source), error =>
        error.message.includes('still in use') && error.message.includes('PID=' + child.pid));
    child.stdin.end();
    await childExit;
    child = undefined;
    results.push('Actual process with guest path in command line prevented cleanup');

    const nested = path.join(target, 'child');
    fs.mkdirSync(nested);
    fs.copyFileSync(path.join(target, marker), path.join(nested, marker));
    removeGuestProbeCopy(nested, task, source);
    assert(!fs.existsSync(nested));
    const patch = path.join(target, 'PATCH');
    fs.mkdirSync(patch);
    fs.writeFileSync(path.join(patch, 'DONE.BIN'), 'evidence');
    fs.copyFileSync(path.join(source, 'PATCH/A.TXT'), path.join(patch, 'A.TXT'));
    removeGuestProbeCopy(target, task, source);
    assert(!fs.existsSync(target));
    assert.equal(fs.readFileSync(path.join(task, 'guest-witnesses/DONE.BIN'), 'utf8'), 'evidence');
    assert(!fs.existsSync(path.join(task, 'guest-witnesses/A.TXT')));
    results.push('Nested cleanup, changed witness retained and unchanged source witness excluded');
} finally {
    if (child) {
        child.stdin.end();
        await childExit;
    }
    removeGuestProbeCopy(target, task, source);
}

// Simulate abrupt exit after the copier starts, then a failed takeover and a retry.
const disk = path.join(task, 'w95c');
const windows = path.join(disk, 'WINDOWS');
fs.mkdirSync(path.join(windows, 'PATCH'), { recursive: true });
fs.writeFileSync(path.join(windows, 'PATCH/ROOT.DOS'), 'C:\\WINDOWS');
const helper = new URL('../prepare-guest-probe-copy.mjs', import.meta.url).href;
const attemptCopy = () => spawnSync(process.execPath, ['--input-type=module', '-e', `
    import fs from 'node:fs';
    import path from 'node:path';
    import { withWin9xRuntime } from '${helper}';
    const [, disk, task] = process.argv;
    await withWin9xRuntime(null, null, disk, task, (_, [, drive, mode]) => {
        if (mode !== '--owned' || fs.readFileSync(path.join(drive, '.ntvdm64-guest-owner'), 'utf8') !== task)
            throw Error('Missing guest owner before copy');
        fs.writeFileSync(path.join(drive, 'partial'), 'interrupted');
        fs.writeFileSync(path.join(task, 'interrupted-drive'), drive);
        process.exit(0);
    });
`, disk, task], {windowsHide: true, encoding: 'utf8', timeout: 30000});
const interrupted = attemptCopy();
assert.equal(interrupted.status, 0, interrupted.stderr);
const drive = fs.readFileSync(path.join(task, 'interrupted-drive'), 'utf8');
const busy = spawn(process.execPath, ['-e', 'process.stdin.resume()', path.join(drive, 'partial')],
    {windowsHide: true, stdio: ['pipe', 'ignore', 'ignore']});
const closed = once(busy, 'close');
try {
    await once(busy, 'spawn');
    const blocked = attemptCopy();
    assert.match(blocked.stderr, /Guest copy is still in use/);
    assert(fs.existsSync(path.join(drive, 'partial')));
} finally {
    busy.stdin.end();
    await closed;
}
const recovered = freshGuestProbePath('95', windows);
assert.equal(path.dirname(recovered), drive);
assert(!fs.existsSync(drive));
removeGuestProbeCopy(recovered, task, windows);
results.push('Interrupted disk copy, busy takeover refusal and successful retry');

fs.writeFileSync(path.join(source, 'WIN.COM'), 'fixture');
fs.writeFileSync(path.join(source, 'SYSTEM.INI'), '[386Enh]\r\n');
const preflight = freshGuestProbePath('31');
await assert.rejects(prepareGuestProbeCopy({ Version: '31', InstallRoot: preflight, InstallSource: source,
    OutputRoot: path.join(task, 'bad-preflight'), DriverImage: path.join(task, 'missing-driver') }), { code: 'ENOENT' });
assert.equal(freshGuestProbePath('31'), preflight);
removeGuestProbeCopy(preflight, task, source);
results.push('Failed preflight released the reservation in this process');
for (const version of ['31', '95']) {
    const destination = version === '31' ? freshGuestProbePath(version) : freshShortGuestPath(6);
    const failed = path.join(task, 'failed-' + version);
    const driver = path.join(task, 'wrong-type');
    fs.mkdirSync(driver, { recursive: true });
    await assert.rejects(prepareGuestProbeCopy({ Version: version, DriverImage: driver,
        InstallSource: source, InstallRoot: destination, OutputRoot: failed }), version === '31' ?
        /Guest preparation failed/ : /Cannot establish a unique installed Windows root/);
    assert(!fs.existsSync(destination));
}
results.push('Failed Win31 preparation cleaned and malformed Win95 source rejected');
writeJson(path.join(task, 'result.json'), { passed: true, results });
console.log('PASS guest-copy cleanup: ' + results.length + ' control groups');
