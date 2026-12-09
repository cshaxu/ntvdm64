import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { parseArgs } from 'node:util';
import { fileURLToPath } from 'node:url';
import { buildFixture, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const fields = ['signature', 'errors', 'senderThread', 'receiverThread', 'accepted', 'replyFlags',
    'senderReturned', 'replyResult', 'protected', 'unreadable', 'continued', 'fullReturn',
    'inputHeader', 'inputPayload', 'receiverAlias', 'oldProtection', 'pageBytes', 'senderWindow',
    'receiverWindow', 'receiverHeader', 'receiverPayload'];
const timeoutFields = ['mode', 'sendStatus', 'sendError', 'afterFlags', 'receiverAlive'];

function decode(bytes) {
    const signature = bytes.toString('ascii', 0, 4);
    assert((signature === 'RPLY' && bytes.length === 84) || (signature === 'TMOP' && bytes.length === 104),
        'Invalid early-reply payload report');
    const names = signature === 'TMOP' ? [...fields, ...timeoutFields] : fields;
    return Object.fromEntries(names.map((name, index) => [name, bytes.readUInt32LE(index * 4)]));
}

function verify(report, native, timeout) {
    const invalid = 'Early-reply payload assertions failed';
    assert(!report.errors && report.senderThread && report.receiverThread && report.senderThread !== report.receiverThread &&
        report.accepted === 1 && report.senderReturned === 1 && report.protected === 1 && report.unreadable === 1 &&
        report.continued === 1 && report.fullReturn === 1 && report.inputHeader && report.inputPayload === report.inputHeader + 64 &&
        report.oldProtection === 4 && report.pageBytes >= 4096 && report.inputHeader % report.pageBytes === 0 &&
        report.senderWindow && report.receiverWindow, invalid);
    if (timeout) {
        assert(report.mode === 1 && report.sendStatus === 0 && report.sendError === 1460 && report.receiverAlive === 1,
            'Actual entered/live receiver timeout not proved');
    } else {
        assert(!Object.hasOwn(report, 'mode') && (report.replyFlags & 8) && report.replyResult === 0x447a0051, invalid);
    }
    if (native) {
        assert([0, 1].includes(report.receiverAlias) && report.receiverHeader && report.receiverPayload &&
            (report.receiverHeader === report.inputHeader) === Boolean(report.receiverAlias),
        'Native receiver input observation inconsistent');
    } else {
        assert(report.receiverAlias === 0xffffffff && !report.receiverHeader && !report.receiverPayload,
            'Unexpected private WOW capture data');
    }
}

const script = fileURLToPath(import.meta.url);
const snapshot = group => Object.fromEntries(group.map(file => [file, hashFile(file)]));
function verifyInputs(frozen) {
    for (const [file, hash] of Object.entries(frozen)) assert.equal(hashFile(file), hash, 'Input changed: ' + file);
}

async function nativeControls(root) {
    const source = ['wow_reply_payload_control.c', 'wow_reply_payload_lifetime.h'].map(file => path.join(path.dirname(script), file));
    const frozen = snapshot([script, ...source]);
    writeJson(path.join(root, 'inputs.json'), frozen);
    const build = await buildFixture(['x86', 'wow-reply-payload'], { stdout: path.join(root, 'build.log') });
    assert.equal(build.exit, 0, 'Native reply payload build failed');
    const exe = path.join(root, 'native-control.exe');
    fs.copyFileSync(path.join(repo, 'build/.ninja/fixtures-x86/wow-reply-payload.exe'), exe, fs.constants.COPYFILE_EXCL);
    writeJson(path.join(root, 'artifacts.json'), snapshot([exe]));
    const cases = [];
    for (const [name, flag, expected] of [['normal', '', 0], ['wrong-reply', '--bad-reply', 1], ['timeout', '--timeout', 0]]) {
        const file = path.join(root, name + '.bin');
        const args = flag ? [file, flag] : [file];
        const result = await runOwned(exe, args, { cwd: root, timeout: 30000,
            stdout: path.join(root, name + '.stdout.txt'), stderr: path.join(root, name + '.stderr.txt') });
        writeJson(path.join(root, name + '.process.json'), { image: exe, args, ...result });
        assert.equal(result.exit, expected, 'Unexpected fixture exit: ' + name);
        const report = decode(fs.readFileSync(file));
        writeJson(path.join(root, name + '.json'), report);
        if (name === 'wrong-reply') {
            assert(report.errors && report.replyResult === 0x447a0052 && report.protected === 0 && report.continued === 1,
                'Wrong reply must reject before protecting input');
            assert.throws(() => verify(report, true, false), /Early-reply payload assertions failed/);
        } else {
            verify(report, true, name === 'timeout');
        }
        cases.push({ case: name, exit: result.exit, report, expectedFailure: expected !== 0 });
    }
    verifyInputs(frozen);
    writeJson(path.join(root, 'result.json'), { result: 'pass', cases, productLoaded: false });
}

function reportControls(root, file, native) {
    const frozen = snapshot([script, file]);
    const bytes = fs.readFileSync(file);
    const good = decode(bytes);
    verify(good, native, true);
    const negatives = [['native-success', 'sendStatus', 1], ['generic-error', 'sendError', 0],
        ['wrong-error', 'sendError', 1400], ['dead-receiver', 'receiverAlive', 0], ['not-entered', 'accepted', 0],
        ['no-full-return', 'fullReturn', 0], ['wrong-mode', 'mode', 0], ['unprotected', 'protected', 0], ['readable', 'unreadable', 0]];
    for (const [name, field, value] of negatives)
        assert.throws(() => verify({ ...good, [field]: value }, native, true), 'Invalid timeout accepted: ' + name);
    verify({ ...good, replyResult: 0xffffffff }, native, true);
    verify({ ...good, afterFlags: 0 }, native, true);
    assert.throws(() => verify(good, native, false), /Early-reply payload assertions failed/);
    const badSignature = Buffer.from(bytes);
    badSignature[0] = 0;
    for (const [name, bad] of [['short', bytes.subarray(0, 100)], ['wrong-signature', badSignature]]) {
        fs.writeFileSync(path.join(root, name + '.bin'), bad);
        assert.throws(() => decode(bad), /Invalid early-reply payload report/);
    }
    verifyInputs(frozen);
    writeJson(path.join(root, 'inputs.json'), frozen);
    writeJson(path.join(root, 'rejections.json'), negatives.map(([name]) => ({ case: name, rejected: true, synthetic: true })));
    writeJson(path.join(root, 'result.json'), { result: 'pass', nativeInput: native, fieldNegatives: 9,
        modeNegative: 1, byteNegatives: 2, unconstrainedFailureOutputControls: 2 });
}

const { positionals, values } = parseArgs({ allowPositionals: true, options: {
    'output-root': { type: 'string' }, report: { type: 'string' },
    timeout: { type: 'boolean' }, native: { type: 'boolean' }
} });
const [mode] = positionals;
assert(positionals.length === 1 && ['read', 'native-controls', 'report-controls'].includes(mode), 'Choose a payload verification mode');
assert.equal(Boolean(values.report), mode !== 'native-controls', 'Expected --report for this mode');
assert.equal(Boolean(values['output-root']), mode !== 'read', 'Expected --output-root for test output');
assert(!values.timeout || mode === 'read', '--timeout is for report reading');
assert(!values.native || mode !== 'native-controls', 'The native-controls input is always native');
if (mode === 'read') {
    const report = decode(fs.readFileSync(values.report));
    verify(report, values.native, values.timeout);
    console.log(JSON.stringify(report));
} else {
    const root = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, values['output-root'])]);
    try {
        if (mode === 'native-controls') await nativeControls(root);
        else reportControls(root, path.resolve(values.report), values.native);
        console.log('PASS WOW reply payload ' + mode);
    } catch (error) {
        writeJson(path.join(root, 'result.json'), { result: 'failed', error: error.message });
        throw error;
    }
}
