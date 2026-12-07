import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions } from '../observation/fixture-process.mjs';

const { Off, On, Output } = fixtureOptions(['Off', 'On', 'Output']);
const output = buildOwnedPath(Output);
assert(!fs.existsSync(output), 'Expected fresh paging evidence');

function blocks(lines, key) {
    const result = new Map();
    let current;
    for (const line of lines) {
        const separator = line.indexOf('=');
        if (separator === -1) continue;
        const name = line.slice(0, separator), value = line.slice(separator + 1);
        if (name === key) {
            assert(!result.has(value), 'Duplicate ' + key + ': ' + value);
            current = new Map();
            result.set(value, current);
        } else if (current) current.set(name, value);
    }
    return result;
}

function hex(value) {
    assert(/^[0-9a-f]+$/i.test(value ?? ''), 'Missing or invalid hexadecimal receipt field');
    return Number.parseInt(value, 16);
}

function readRun(root, paging) {
    const record = JSON.parse(fs.readFileSync(path.join(root, 'result.json'), 'utf8').replace(/^\uFEFF/, ''));
    assert(record.diagnosticComplete && record.childEntry, 'Incomplete guest or self-child witness: ' + root);
    assert.equal(record.paging, paging);
    const lines = new TextDecoder('gbk', { fatal: true }).decode(fs.readFileSync(path.join(root, 'MENU95.LOG'))).split(/\r?\n/);
    for (const marker of ['VERSION=C0000004', 'LOADER_DIAGNOSTIC_COMPLETE=1']) assert(lines.includes(marker), marker);
    return { record, lines };
}
const runs = [readRun(Off, 'Off'), readRun(On, 'On')];
for (const field of ['probeSha256', 'workerSha256']) {
    assert(/^[0-9a-f]{64}$/i.test(runs[0].record[field] ?? ''), 'Missing valid ' + field);
    assert.equal(runs[0].record[field], runs[1].record[field], field);
}
for (const [enabled, { record, lines }] of runs.entries()) {
    const matrix = blocks(lines, 'MATRIX_SIZE');
    assert.equal(matrix.size, 6);
    for (const [size, values] of matrix) {
        assert(hex(values.get('RESERVE')));
        assert.equal(values.get('COMMIT_FIRST_PAGE'), '00000001');
        const expected = Boolean(enabled || hex(size) <= 524288);
        assert.equal(Boolean(hex(values.get('COMMIT_FULL'))), expected);
        assert.equal(hex(values.get('FULL_ERROR')), expected ? 0 : 8);
    }
    const ole = blocks(lines, 'DLL').get('OLE32.DLL');
    assert(ole, 'Missing OLE32 case');
    assert.equal(Boolean(hex(ole.get('LOAD'))), Boolean(enabled));
    assert.equal(hex(ole.get('LOAD_ERROR')), enabled ? 0 : 8);
    const processes = blocks(lines, 'PROCESS');
    const notepadPath = (record.install.replace(/\\+$/, '') + '\\NOTEPAD.EXE').toLowerCase();
    const notepad = [...processes].find(([name]) => name.toLowerCase() === notepadPath)?.[1];
    assert(notepad, 'Missing Notepad case for ' + notepadPath);
    assert.equal(hex(notepad.get('CREATE_PROCESS')), enabled);
    assert.equal(hex(notepad.get('PROCESS_ERROR')), enabled ? 0 : 8);
    const child = [...processes].find(([name]) => name.endsWith(' child'))?.[1];
    assert(child, 'Missing self-child process case');
    assert.equal(child.get('CREATE_PROCESS'), '00000001');
    assert.equal(child.get('PROCESS_EXIT'), '00000000');
}
const result = { passed: true, cause: 'Paging=off prevents larger pageable commitments in this guest',
    sameProbe: runs[0].record.probeSha256, sameWorker: runs[0].record.workerSha256,
    checks: ['six allocation sizes', 'reservation versus commitment', 'OLE32 load', 'Notepad creation', 'self-child control'] };
fs.writeFileSync(output, JSON.stringify(result, null, 2) + '\n', { flag: 'wx' });
console.log('PASS Win95 paging on/off guest evidence');
