import assert from 'node:assert/strict';
import test from 'node:test';
import { assertWowReplyPayload } from './wow-reply-payload.mjs';

function report(timeout, changes = {}) {
    const words = [timeout ? 0x504f4d54 : 0x594c5052, 0, 11, 12, 1, 8, 1, 0x447a0051,
        1, 1, 1, 1, 0x1000, 0x1040, 0xffffffff, 4, 4096, 21, 22, 0, 0];
    if (timeout) words.push(1, 0, 1460, 8, 1);
    const bytes = Buffer.alloc(words.length * 4);
    Object.assign(words, changes).forEach((word, i) => bytes.writeUInt32LE(word, i * 4));
    return bytes;
}

test('WOW timeout requires a live receiver, protected payload and full return', () => {
    const check = bytes => assertWowReplyPayload(bytes, { timeout: true });
    const valid = report(true);
    check(valid);
    for (const [field, index, value] of [
        ['send succeeded', 22, 1], ['missing error', 23, 0], ['wrong error', 23, 1400],
        ['dead receiver', 25, 0], ['not entered', 4, 0], ['partial return', 11, 0],
        ['wrong mode', 21, 0], ['unprotected', 8, 0], ['readable input', 9, 0]
    ]) assert.throws(() => check(report(true, { [index]: value })), assert.AssertionError, field);
    // On failure neither the reply value nor the final message flags are defined.
    check(report(true, { 7: 0xffffffff }));
    check(report(true, { 24: 0 }));
    assert.throws(() => check(valid.subarray(0, 100)), /format/);
    assert.throws(() => check(report(true, { 0: 0 })), /format/);
    assert.throws(() => assertWowReplyPayload(valid), /format/);
});

test('WOW early reply distinguishes receiver aliases from private guest capture', () => {
    assertWowReplyPayload(report(false));
    assert.throws(() => assertWowReplyPayload(report(false, { 7: 0x447a0052 })), /early reply/);
    const alias = report(false, { 14: 1, 19: 0x1000, 20: 0x1040 });
    assertWowReplyPayload(alias, { native: true });
    assert.throws(() => assertWowReplyPayload(alias), /private WOW/);
    assert.throws(() => assertWowReplyPayload(report(false), { native: true }), /native alias/);
});
