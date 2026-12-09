import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import fs from 'node:fs';
import path from 'node:path';
import { freshShortGuestPath, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { freshEvidence, writeJson } from '../../support/fixture-process.mjs';
import { invokeRuntimeCmd } from './runtime-package.mjs';

const task = freshEvidence('OutputRoot');
const source = path.join(task, 'source');
fs.mkdirSync(source);
fs.mkdirSync(path.join(source, 'PATCH'));
fs.writeFileSync(path.join(source, 'PATCH/A.TXT'), 'original');
const results = [];

function create(destination, local) {
    const args = [destination, task];
    if (local) args.push('--local');
    const result = invokeRuntimeCmd('test/integration/setup/create-guest-probe.cmd', args);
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

const target = create(freshShortGuestPath(8));
const local = path.join(process.env.LOCALAPPDATA, 'Temp', path.basename(target));
const marker = '.ntvdm64-guest-owner';
let child;
let childExit;
try {
    create(local, true);
    const prior = process.env.TEMP;
    process.env.TEMP = 'O:\\tmp';
    try {
        removeGuestProbeCopy(local, task, source, { local: true });
        assert(!fs.existsSync(local));
    } finally {
        if (prior === undefined) delete process.env.TEMP;
        else process.env.TEMP = prior;
    }
    results.push('Local owned cleanup independent of TEMP');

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
    removeGuestProbeCopy(local, task, source, { local: true });
    removeGuestProbeCopy(target, task, source);
}

fs.writeFileSync(path.join(source, 'WIN.COM'), 'fixture');
fs.writeFileSync(path.join(source, 'SYSTEM.INI'), '[386Enh]\r\n');
for (const version of ['31', '95']) {
    const destination = freshShortGuestPath(6);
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
