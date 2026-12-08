import fs from 'node:fs';

function requireCondition(condition, message) {
    if (!condition) throw Error(message);
}

function tibStorage(data) {
    function span(at, count) {
        requireCondition(at <= data.length && count <= data.length - at, 'Truncated COFF');
    }
    span(0, 20);
    requireCondition(data.readUInt16LE(0) === 0x14c, 'Requires x86 COFF');
    const sectionCount = data.readUInt16LE(2);
    const table = data.readUInt32LE(8);
    const count = data.readUInt32LE(12);
    span(table, count * 18);
    const strings = table + count * 18;
    span(strings, 4);
    const stringSize = data.readUInt32LE(strings);
    requireCondition(stringSize >= 4, 'Invalid COFF string table');
    span(strings, stringSize);

    function symbolName(at) {
        let start = at;
        let end = at + 8;
        if (data.readUInt32LE(at) === 0) {
            const offset = data.readUInt32LE(at + 4);
            requireCondition(offset >= 4 && offset < stringSize, 'Invalid COFF name offset');
            start = strings + offset;
            end = strings + stringSize;
        }
        let stop = start;
        while (stop < end && data[stop]) ++stop;
        requireCondition(end === at + 8 || stop < end, 'Unterminated COFF name');
        return data.toString('latin1', start, stop);
    }

    const externals = [];
    let tib;
    for (let index = 0; index < count;) {
        const at = table + index * 18;
        const name = symbolName(at);
        const section = data.readUInt16LE(at + 12);
        const value = data.readUInt32LE(at + 8);
        if (section > 0 && section < 0x8000 && data[at + 16] === 2) externals.push({ section, value });
        if (name === '_VdmTib') {
            requireCondition(section > 0 && section <= sectionCount, 'VdmTib must be a real section definition');
            requireCondition(!tib, 'Expected one VdmTib definition');
            const header = 20 + data.readUInt16LE(16) + (section - 1) * 40;
            span(header, 40);
            tib = { section, start: value, end: data.readUInt32LE(header + 16) };
        }
        const advance = 1 + data[at + 17];
        requireCondition(advance <= count - index, 'Invalid COFF auxiliary count');
        index += advance;
    }
    requireCondition(tib, 'Expected one VdmTib definition');
    for (const { section, value } of externals) {
        if (section === tib.section && value > tib.start && value < tib.end) tib.end = value;
    }
    const storage = tib.end - tib.start;
    requireCondition(storage >= 0x674, 'Full XP VDM_TIB storage is required');
    return storage;
}

function linkedAddress(map, storage) {
    let address;
    let binding = false;
    const linked = [];
    for (const line of map.split('\n')) {
        const row = /^\s+[0-9a-f]+:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s/i.exec(line);
        if (!row) continue;
        const [, name, location] = row;
        const value = Number.parseInt(location, 16);
        if (name === '_VdmTib') {
            requireCondition(line.includes('dpmiint.obj') && !line.includes('<common>'),
                'Product must select dpmiint.obj, never COMMON storage');
            requireCondition(address === undefined, 'Expected one linked VdmTib owner');
            address = value;
        } else linked.push(value);
        if (name === '_mvdm_monitor_bind_current_thread') binding = true;
    }
    requireCondition(address !== undefined, 'Expected one linked VdmTib owner');
    requireCondition(linked.every(value => value < address || value >= address + storage),
        'Linked symbol overlaps VdmTib storage');
    requireCondition(binding, 'Startup binding must be linked');
    return address;
}

const [map, object, ...extra] = process.argv.slice(2);
if (!map || !object || extra.length) {
    console.error('Usage: verify-vdm-tib.mjs product.map dpmiint.obj');
    process.exit(64);
}
try {
    const storage = tibStorage(fs.readFileSync(object));
    const address = linkedAddress(fs.readFileSync(map, 'latin1'), storage);
    console.log('PASS: VdmTib owner=dpmiint.obj bytes=' + storage +
        ' address=0x' + address.toString(16) + '; no overlapping symbol');
} catch (error) {
    console.error('VDM_TIB verification failed: ' + error.message);
    process.exitCode = 1;
}
