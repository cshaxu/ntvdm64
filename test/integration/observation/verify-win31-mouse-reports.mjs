import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

function records(file, magic, size, count) {
    const raw = fs.readFileSync(file);
    assert.equal(raw.length, count * size, 'Unexpected record count: ' + file);
    return Array.from({ length: count }, (_, index) => {
        const at = index * size;
        assert.equal(raw.toString('ascii', at, at + 4), magic, 'Wrong witness signature: ' + file);
        return Array.from({ length: (size - 4) / 2 }, (_, field) => raw.readUInt16LE(at + 4 + 2 * field));
    });
}

function owner(directory) {
    const [first, second] = records(path.join(directory, 'M31OWNR.BIN'), 'M31O', 10, 2);
    assert.deepEqual(first, [1, 0, 0], 'Invalid initial checkpoint');
    assert.deepEqual(second.slice(0, 2), [2, 0], 'Invalid final checkpoint');
    const input = fs.readFileSync(path.join(directory, 'mouse-corner.txt'), 'utf8');
    assert.match(input, /\bsink-accepted=1\b[^\r\n]*\bdx=1000\s+dy=1000\s+buttons=0\b/,
        'Expected movement was not acknowledged');
    return second[2];
}

function compareOwners(control, candidate) {
    let before, after;
    try {
        assert.notEqual(fs.realpathSync(control).toLowerCase(), fs.realpathSync(candidate).toLowerCase(),
            'Control and candidate must be independent runs');
        before = owner(control);
        after = owner(candidate);
        assert(before, 'Prior-owner positive control did not receive input');
    } catch (error) {
        console.error('INVALID: ' + error.message);
        return 2;
    }
    (after ? console.log : console.error)((after ? 'PASS' : 'FAIL') + ': control=' + before +
        ', after driver cycle=' + after);
    return after ? 0 : 1;
}

function verifyAllocation(parent, child) {
    const rows = records(parent, 'M31A', 18, 6);
    assert.deepEqual(rows.map(row => row[0]), [1, 2, 3, 4, 5, 6], 'Wrong checkpoint order');
    const [handle, segment] = rows[1].slice(1, 3);
    assert(handle && segment && segment !== 0xffff, 'Parent did not allocate ordinary DOS memory');
    assert(rows.slice(1).every(row => row[1] === handle && row[2] === segment),
        'Allocation identity changed across checkpoints');
    assert(rows[2][4] === 0x5aa5 && rows[3][5] >= 32 && rows[4][6] === 1,
        'Parent write, child launch or child completion failed');
    assert.equal(rows[5][3], 0, 'Parent allocation was not freed');
    assert.deepEqual(records(child, 'M31V', 8, 1), [[segment, 0x5aa5]],
        'Child did not observe parent marker at the requested segment');
    console.log('PASS: parent allocation, DOS child visibility and release');
}

function verifyCallbacks(report, mode) {
    const mask = { standard: 0x10, enhanced: 0x20 }[mode];
    assert(mask, 'Expected standard or enhanced');
    const rows = records(report, 'M31W', 36, 7);
    assert.deepEqual(rows.map(row => row.slice(0, 2)), Array.from({ length: 7 }, (_, index) => [index + 1, 0]),
        'Guest error or missing callback phase');
    const [, , version, flags, dataSelector, , callbackSegment, events,
        x1, y1, x2, y2, leftDown, leftUp, rightDown, rightUp] = rows.at(-1);
    assert.equal(version, 0x0a03, 'Expected Windows 3.10');
    assert(flags & mask, 'Windows is running a different mode');
    assert(dataSelector && callbackSegment, 'Missing data selector or protected callback segment');
    assert.equal(events, 6, 'Not all callbacks returned');
    assert(x1 >= 99 && x1 <= 100 && y1 >= 79 && y1 <= 80 &&
        x2 >= 519 && x2 <= 520 && y2 >= 399 && y2 <= 400, 'Wrong cursor coordinates');
    assert((leftDown & 0x8000) && !(leftUp & 0x8000), 'Left button down/up failed');
    assert((rightDown & 0x8000) && !(rightUp & 0x8000), 'Right button down/up failed');
    const hex = value => '0x' + value.toString(16);
    console.log(JSON.stringify({ passed: true, mode, version: hex(version), winflags: hex(flags), events,
        first: [x1, y1], second: [x2, y2], left: [leftDown, leftUp], right: [rightDown, rightUp],
        scope: 'Win31 loaded driver callback and USER cursor/button state' }, null, 2));
}

const [check, first, second, ...extra] = process.argv.slice(2);
assert(first && second && extra.length === 0,
    'Expected owner <control> <candidate>, allocation <parent> <child>, or callback <report> <mode>');
switch (check) {
    case 'owner': process.exitCode = compareOwners(first, second); break;
    case 'allocation': verifyAllocation(first, second); break;
    case 'callback': verifyCallbacks(first, second); break;
    default: throw Error('Unknown Win31 mouse report check: ' + check);
}
