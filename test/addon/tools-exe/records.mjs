export function checksum(data) {
    let sum = 0;
    for (let offset = 0; offset + 1 < data.length; offset += 2) sum += data.readUInt16LE(offset);
    return sum & 65535;
}

export function groupFixture(command = 'C:\\OLD\\EDIT.EXE', count = 2) {
    const name = Buffer.from('Editor\0');
    const program = Buffer.from(command + '\0');
    const first = 0x22 + 2 * count;
    const header = Buffer.alloc(first + count * 24);
    header.write('PMCC');
    header.writeUInt16LE(count, 0x20);
    for (let i = 0; i < count; i++) {
        const item = first + i * 24;
        header.writeUInt16LE(item, 0x22 + i * 2);
        header.writeUInt16LE(header.length, item + 18);
        header.writeUInt16LE(header.length + name.length, item + 20);
    }
    const image = Buffer.concat([header, name, program]);
    image.writeUInt16LE(image.length, 6);
    image.writeUInt16LE((-checksum(image)) & 65535, 4);
    return image;
}

export function updateChecksum(data, start, size, sumOffset) {
    data.writeUInt32LE(0, sumOffset);
    let sum = 0;
    for (let offset = start; offset < start + size; offset += 4) sum += data.readUInt32LE(offset);
    data.writeUInt32LE(-sum >>> 0, sumOffset);
}

export function cregFixture() {
    const block = 120, blockSize = 256, entry = block + 32;
    const data = Buffer.alloc(block + blockSize);
    data.write('CREG');
    data.writeUInt16LE(1, 6);
    data.writeUInt32LE(block, 8);
    data.writeUInt16LE(1, 16);
    data.write('RGKN', 32);
    data.writeUInt32LE(block - 32, 36);
    data.writeUInt32LE(32, 40);
    // Root navigation node and its one child, the Demo key in block zero.
    data.writeUInt32LE(0xffffffff, 76);
    data.writeUInt32LE(60, 80);
    data.writeUInt32LE(0xffffffff, 84);
    data.writeUInt32LE(0xffffffff, 88);
    data.writeUInt32LE(32, 104);
    data.writeUInt32LE(0xffffffff, 108);
    data.writeUInt32LE(0xffffffff, 112);
    data.write('RGDB', block);
    data.writeUInt32LE(blockSize, block + 4);
    data.writeUInt32LE(4, block + 12);
    data.writeUInt16LE(4, entry + 12);
    data.writeUInt16LE(2, entry + 14);
    data.write('Demo', entry + 20);
    let pos = entry + 24;
    for (const [name, type, bytes] of [['Text', 1, Buffer.from('old\0')], ['Raw', 3, Buffer.from([0, 255])]]) {
        data.writeUInt32LE(type, pos);
        data.writeUInt16LE(name.length, pos + 8);
        data.writeUInt16LE(bytes.length, pos + 10);
        data.write(name, pos + 12);
        bytes.copy(data, pos + 12 + name.length);
        pos += 12 + name.length + bytes.length;
    }
    data.writeUInt32LE(pos - entry, entry);
    data.writeUInt32LE(pos - entry, entry + 8);
    const free = data.length - pos;
    data.writeUInt32LE(free, pos);
    data.writeUInt16LE(0xffff, pos + 4);
    data.writeUInt32LE(free, block + 8);
    data.writeUInt32LE(blockSize - free, block + 16);
    updateChecksum(data, block, blockSize, block + 28);
    return data;
}

export function shccFixture(table, heap, buckets = 1) {
    const data = Buffer.alloc(32 + table.length * 8 + heap.length);
    data.write('SHCC3.10', 'ascii');
    [32, 32, table.length, 32 + table.length * 8, heap.length].forEach((word, i) => data.writeUInt32LE(word, 8 + i * 4));
    data.writeUInt16LE(buckets, 28);
    table.forEach((node, i) => node.forEach((word, j) => data.writeUInt16LE(word, 32 + i * 8 + j * 2)));
    heap.copy(data, 32 + table.length * 8);
    return data;
}
