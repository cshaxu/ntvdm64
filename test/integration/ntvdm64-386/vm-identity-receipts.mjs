import assert from 'node:assert/strict';
import { writeJson } from '../../support/fixture-process.mjs';

export const vmIdentitySignature = 0x4e544d56;

export function readIdentityReceipt(data, name, expectedBytes, directoryPair = false) {
    assert(data.length === expectedBytes && data.toString('ascii', 0, 4) === 'VMID',
        'Invalid VM identity witness: ' + name);
    const u16 = offset => data.readUInt16LE(offset);
    const u32 = offset => data.readUInt32LE(offset);
    const u64 = offset => data.readBigUInt64LE(offset);
    const row = { name, signature: u32(4), vm: u32(8), generation: u64(12), status: u16(20),
        negativeStatus: u16(22), negativeResult: u32(24), start: u32(28), finish: u32(32),
        callback: u32(36), callbackCount: u16(40), callbackErrors: u16(42),
        waitCount: u16(44), waitErrors: u16(46), pairCount: u16(48), pairErrors: u16(50),
        notificationPublished: u64(52), notificationSeen: u64(60), notificationIrq: u16(68), notificationErrors: u16(70) };
    assert(row.signature === vmIdentitySignature && row.vm && row.generation && !(row.status & 1) &&
        (row.negativeStatus & 1) && row.negativeResult === 1, 'Identity or negative API failed: ' + name);
    assert(row.callback && row.callbackCount === 160 && !row.callbackErrors, 'Callback identity, state or count failed: ' + name);
    assert(row.waitCount === 3 && !row.waitErrors && row.pairCount === 1 && !row.pairErrors,
        'Counted completion or cross-VM wait failed: ' + name);
    if (directoryPair) {
        assert(!row.notificationPublished && !row.notificationSeen && row.notificationIrq === 0xffff &&
            !row.notificationErrors, 'Retail directory witness used diagnostic notification: ' + name);
    } else assert(row.notificationPublished > 0n && row.notificationSeen >= row.notificationPublished &&
        row.notificationIrq <= 15 && !row.notificationErrors, 'Actual PIC/VPICD notification failed: ' + name);
    return row;
}

export function readReuseReceipt(data, pair, mapped = false) {
    assert(data.length === (mapped ? 40 : 36) && data.toString('ascii', 0, 4) === 'VRUS', 'Invalid reuse report');
    const row = { vm: data.readUInt32LE(4), generation: data.readBigUInt64LE(8), oldGeneration: data.readBigUInt64LE(16),
        error: data.readUInt32LE(24), rejected: data.readUInt32LE(28), consumed: data.readUInt32LE(32) };
    const previous = pair.filter(item => item.vm === row.vm && item.generation === row.oldGeneration);
    assert(!row.error && previous.length === 1 && row.generation > row.oldGeneration && row.rejected === 2 &&
        row.consumed === 1, 'Actual VMM handle reuse or stale generation rejection not proved');
    if (mapped) assert.equal(data.readUInt32LE(36), 1, 'Reused VM mapped read/write failed');
    return row;
}

export function writeIdentityJson(file, rows) {
    const exact = row => Object.fromEntries(Object.entries(row).map(([name, value]) =>
        [name, typeof value === 'bigint' ? JSON.rawJSON(value.toString()) : value]));
    writeJson(file, Array.isArray(rows) ? rows.map(exact) : exact(rows));
}
