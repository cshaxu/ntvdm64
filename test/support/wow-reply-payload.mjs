import assert from 'node:assert/strict';

// DWORD layout written by the WOW message observer. The caller selects the
// expected operation so an early reply cannot pass for a live timeout.
const fields = ['signature', 'errors', 'senderThread', 'receiverThread', 'accepted', 'replyFlags',
    'senderReturned', 'replyResult', 'protected', 'unreadable', 'continued', 'fullReturn',
    'inputHeader', 'inputPayload', 'receiverAlias', 'oldProtection', 'pageBytes', 'senderWindow',
    'receiverWindow', 'receiverHeader', 'receiverPayload'];
const timeoutFields = [...fields, 'mode', 'sendStatus', 'sendError', 'afterFlags', 'receiverAlive'];

export function assertWowReplyPayload(bytes, { timeout = false, native = false } = {}) {
    const names = timeout ? timeoutFields : fields;
    assert(bytes.length === names.length * 4 && bytes.toString('latin1', 0, 4) === (timeout ? 'TMOP' : 'RPLY'),
        'Unexpected WOW reply payload format');
    const r = Object.fromEntries(names.map((name, i) => [name, bytes.readUInt32LE(i * 4)]));
    assert(!r.errors && r.senderThread && r.receiverThread && r.senderThread !== r.receiverThread &&
        r.accepted === 1 && r.senderReturned === 1 && r.protected === 1 && r.unreadable === 1 &&
        r.continued === 1 && r.fullReturn === 1 && r.inputHeader && r.inputPayload === r.inputHeader + 64 &&
        r.oldProtection === 4 && r.pageBytes >= 4096 && r.inputHeader % r.pageBytes === 0 &&
        r.senderWindow && r.receiverWindow, 'Incomplete WOW payload lifetime');
    if (timeout) {
        assert(r.mode === 1 && r.sendStatus === 0 && r.sendError === 1460 && r.receiverAlive === 1,
            'Expected an entered, still-live receiver and ERROR_TIMEOUT');
    } else {
        assert((r.replyFlags & 8) && r.replyResult === 0x447a0051, 'Missing early reply');
    }
    if (native) {
        assert([0, 1].includes(r.receiverAlias) && r.receiverHeader && r.receiverPayload &&
            (r.receiverHeader === r.inputHeader) === Boolean(r.receiverAlias), 'Inconsistent native alias');
    } else {
        assert(r.receiverAlias === 0xffffffff && !r.receiverHeader && !r.receiverPayload, 'Unexpected private WOW capture');
    }
    return r;
}
