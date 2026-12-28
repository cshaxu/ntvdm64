import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { shortScratch, buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { Binder, WindowsTemplate, DosTemplate, OutputRoot } = fixtureOptions(['Binder', 'WindowsTemplate', 'DosTemplate', 'OutputRoot']);
const binder = fs.realpathSync(Binder);
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const at = file => path.join(out, file);
const win = at('W.EXE'), dos = at('D.COM');
const originalWin = fs.readFileSync(WindowsTemplate), originalDos = fs.readFileSync(DosTemplate);
const directory = path.join(shortScratch, 'W31TEST', 'PATCH');
const guestPath = name => directory + '\\' + name;
const sourceFiles = [binder, path.resolve(WindowsTemplate), path.resolve(DosTemplate)];
const inputHashes = sourceFiles.map(hashFile);
const evidence = [];

async function invoke(name, args, expected = true, unchanged = []) {
    const before = unchanged.map(hashFile);
    const result = await runOwned(binder, args, { stdout: at(name + '.stdout'), stderr: at(name + '.stderr'), timeout: 20000 });
    assert.equal(result.exit === 0, expected, 'Unexpected binder status: ' + name);
    assert.deepEqual(unchanged.map(hashFile), before, 'Invalid binding modified an image: ' + name);
    evidence.push({ name, exit: result.exit });
}

async function build(name, script, args) {
    const result = await runOwned(process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(path.join(repo, 'test/integration/setup', script), args)],
        { stdout: at(name + '-build.log'), windowsVerbatimArguments: true, timeout: 120000 });
    assert.equal(result.exit, 0, 'Fixture compile failed: ' + name);
}

function reset() {
    fs.writeFileSync(win, originalWin);
    fs.writeFileSync(dos, originalDos);
}

function compare(file, original, fields) {
    const expected = Buffer.from(original);
    const filled = new Set();
    for (const [marker, value, capacity = 128] of fields) {
        const offset = original.indexOf(marker, 0, 'ascii');
        const bytes = Buffer.from(value, 'ascii');
        assert(offset >= 0 && offset + capacity <= original.length && bytes.length <= capacity, 'Bad field boundary: ' + marker);
        assert(!filled.has(offset), 'Repeated marker: ' + marker);
        filled.add(offset);
        expected.fill(0, offset, offset + capacity);
        bytes.copy(expected, offset);
    }
    assert(fs.readFileSync(file).equals(expected), 'Bound image differs outside expected slot bytes: ' + file);
}

reset();
await invoke('pair', [win, dos, directory]);
compare(win, originalWin, [['@W31_BOOT_PATH@', guestPath('W31BOOT.BIN')], ['@W31_READY_PATH@', guestPath('W31READY.BIN')]]);
compare(dos, originalDos, [['@W31_DOS_PATH@', guestPath('W31DOS.BIN')]]);
for (const [name, badDos, target] of [
    ['missing', Buffer.alloc(256), directory], ['duplicate', Buffer.concat([originalDos, originalDos]), directory],
    ['truncated', Buffer.from('@W31_DOS_PATH@', 'ascii'), directory], ['long-path', originalDos, 'O:\\' + 'X'.repeat(128)]
]) {
    reset();
    fs.writeFileSync(dos, badDos);
    await invoke(name, [win, dos, target], false, [win, dos]);
}

reset();
const winFields = [['@W31_BOOT_PATH@', guestPath('BOOT.BIN')], ['@W31_READY_PATH@', guestPath('READY.BIN')]];
await invoke('controller', ['--fields', win, ...winFields.flat()]);
compare(win, originalWin, winFields);
for (const [name, args] of [
    ['missing-later', ['@VM_MISSING@', 'X']], ['duplicate-argument', ['@W31_BOOT_PATH@', 'X']],
    ['too-long', ['@W31_READY_PATH@', 'X'.repeat(128)]], ['foreign-marker', ['not-a-witness-field', 'X']],
    ['odd-arguments', ['@W31_READY_PATH@']]
]) {
    reset();
    await invoke('controller-' + name, ['--fields', win, ...winFields[0], ...args], false, [win]);
}

const variants = ['', '-DREUSE=1', '-DSHUTDOWN_WITNESS=1', '-DPRODUCTION_GUEST_INPUT=1',
    '-DREUSE=1;-DSHUTDOWN_WITNESS=1;-DPRODUCTION_GUEST_INPUT=1'];
for (const [index, defines] of [...variants, null].entries()) {
    const name = defines === null ? 'editor' : 'controller-' + index;
    const file = at(name + '.exe');
    if (defines === null) await build(name, 'build-win95-editor.cmd', [file, path.dirname(directory), '', '']);
    else await build(name, 'build-vm-identity.cmd', [file, 'controller', defines]);
    const original = fs.readFileSync(file);
    const fields = Array.from(original.toString('latin1').matchAll(/@(VM|W31)_[A-Z_]+@/g),
        (row, slot) => [row[0], guestPath('FIELD' + slot + '.BIN')]);
    assert(fields.length, 'Missing controller fields: ' + name);
    await invoke('real-' + name, ['--fields', file, ...fields.flat()]);
    compare(file, original, fields);
}

const dosVariants = ['', '-DCONTINUATION=1;-DREAL_COMMAND=1',
    '-DCONTINUATION=1;-DREAL_COMMAND=1;-DNESTED_COMMAND=1', '-DCONTINUATION=1;-DREAL_COMMAND=1;-DCUSTOM_COMMAND=1',
    '-DWIN95_ORDERED_PROOF=1', '-DWIN95_ORDERED_PROOF=1;-DCONTINUATION=1;-DREAL_COMMAND=1;-DPRODUCTION_NATIVE_ONLY=1'];
const nativeCommand = 'C:\\Windows\\System32\\cmd.exe /c "echo READY>' + guestPath('NATIVE.OK') + ' & pause"\r';
const orderCommand = guestPath('ORDER.EXE') + ' T479-test A\r';
for (const [index, defines] of [...dosVariants, '-DRETIRE_COMMAND=1'].entries()) {
    const name = 'identity-' + index, file = at(name + '.com');
    await build(name, 'build-vm-identity.cmd', [file, index === dosVariants.length ? 'retirement' : 'dos', defines]);
    const original = fs.readFileSync(file);
    const markers = Array.from(original.toString('latin1').matchAll(/@VM_[A-Z_]+@/g), row => row[0]);
    assert(markers.length, 'Missing COM template fields: ' + name);
    for (const role of ['A', 'B']) {
        const output = at(name + '-' + role + '.com'), args = ['--identity', file, output];
        const fields = [];
        for (const marker of markers) {
            if (marker === '@VM_ENVIRONMENT@') {
                const env = ['ROLE=' + role, 'ROUND=0', 'VM_READY_DIR=' + directory,
                    'PATH=O:\\winnt\\system32;C:\\Windows\\System32;C:\\Windows'];
                for (const entry of env) args.push('--env', entry);
                fields.push([marker, env.join('\0') + '\0\0', 512]);
            } else {
                const [value, capacity] = {
                    '@VM_ROLE@': [role, 1], '@VM_NATIVE_COMMAND@': [nativeCommand, 256], '@VM_ORDER_COMMAND@': [orderCommand, 256]
                }[marker] ?? [guestPath('FIELD.BIN'), 128];
                args.push(marker, value);
                fields.push([marker, value, capacity]);
            }
        }
        await invoke(name + '-' + role, args);
        compare(output, original, fields);
    }
}

for (const [name, args] of [
    ['role', ['@VM_ROLE@', 'C']], ['unknown', ['@VM_UNKNOWN@', 'X']],
    ['duplicate', ['@VM_IDENTITY_RESULT@', 'X']], ['path-size', ['@VM_PAIR_READY@', 'X'.repeat(128)]],
    ['command-size', ['@VM_NATIVE_COMMAND@', 'X'.repeat(256)]], ['command-embedded-cr', ['@VM_NATIVE_COMMAND@', 'cmd\r /c exit']],
    ['command-lf', ['@VM_NATIVE_COMMAND@', 'cmd /c exit\n']], ['environment-size', ['--env', 'PATH=' + 'X'.repeat(512)]],
    ['environment-entry', ['--env', 'NO_EQUALS']], ['control-character', ['@VM_PAIR_READY@', '\n']], ['odd', ['@VM_ROLE@']]
]) {
    const output = at('rejected.com');
    fs.writeFileSync(output, Buffer.from([1, 2, 3]));
    await invoke('identity-' + name, ['--identity', at('identity-6.com'), output, '@VM_IDENTITY_RESULT@',
        guestPath('A.BIN'), ...args], false, [output]);
}

const produced = await buildFixture(['x86', 'win95-guest-only'], { stdout: at('win95-build.log') });
assert.equal(produced.exit, 0, 'Win95 guest fixtures failed to build');
for (const name of ['ONLY', 'REJECT']) {
    const template = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win95-guest-only', name + '.COM');
    const file = at('win95-' + name + '.COM'), original = fs.readFileSync(template);
    const fields = [['@OUTPUT@', guestPath('ONLY.BIN')]];
    if (name === 'REJECT') fields.push(['@NATIVE@', guestPath('NATIVE.EXE')]);
    fs.writeFileSync(file, original);
    await invoke('win95-' + name, ['--fields', file, ...fields.flat()]);
    compare(file, original, fields);
    fs.writeFileSync(file, original);
    await invoke('win95-' + name + '-reject', ['--fields', file, ...fields[0], '@NATIVE@', 'X'.repeat(128)], false, [file]);
}
assert.deepEqual(sourceFiles.map(hashFile), inputHashes, 'Original fixture inputs changed');
writeJson(at('result.json'), { result: 'pass', cases: evidence });
console.log('PASS bounded probe bindings in Win31, Win95 and identity fixtures');
