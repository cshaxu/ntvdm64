import assert from 'node:assert/strict';

export function shellLinkFields(bytes) {
    return Object.fromEntries(bytes.toString('utf8').replace(/\r?\n$/, '').split(/\r?\n/).map(line => {
        const split = line.indexOf('=');
        assert(split >= 0, 'Invalid LNK output: ' + line);
        return [line.slice(0, split), line.slice(split + 1)];
    }));
}

export function shellLinkPrefix(bytes) {
    const flags = bytes.readUInt32LE(20);
    let offset = 76;
    if (flags & 1) offset += 2 + bytes.readUInt16LE(offset);
    if (flags & 2) offset += bytes.readUInt32LE(offset);
    return bytes.subarray(76, offset);
}

export function systemRoot(rows) {
    const row = rows.find(row => Buffer.from(row[3], 'hex').toString('latin1').toLowerCase() ===
        'software\\microsoft\\windows\\currentversion' && Buffer.from(row[4], 'hex').toString('latin1').toLowerCase() === 'systemroot');
    assert(row, 'Missing Win95 SystemRoot');
    return Buffer.from(row[5], 'hex').toString('latin1').replace(/\0+$/, '');
}
