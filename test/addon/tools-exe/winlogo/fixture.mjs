// Authored test artwork and DS streams; no Microsoft image data.
export function bitmap(padding = 0) {
    const b = Buffer.alloc(129078 + padding);
    b.write('BM'); b.writeUInt32LE(b.length, 2); b.writeUInt32LE(1078, 10);
    b.writeUInt32LE(40, 14); b.writeUInt32LE(320, 18); b.writeUInt32LE(400, 22);
    b.writeUInt16LE(1, 26); b.writeUInt16LE(8, 28); b.writeUInt32LE(236, 50);
    for (let i = 0; i < 256; ++i) b.fill(i, 54 + 4 * i, 57 + 4 * i);
    b.fill(0x92, 1078, 129078);
    return b;
}
export function stream(image, distance = 1, marker = false, cm = false) {
    const chunks = [Buffer.from(cm ? 'CM' : 'authored IO container\0')];
    const block = cm ? 49152 : 8192;
    for (let offset = 0; offset < image.length; offset += block) {
        const plain = image.subarray(offset, offset + block), bytes = [];
        let bit = 0;
        function put(value, count) {
            for (let i = 0; i < count; ++i, ++bit) {
                const index = bit >>> 3;
                bytes[index] = (bytes[index] ?? 0) | (((value >>> i) & 1) << (bit & 7));
            }
        }
        if (marker) { put(3, 2); put(1, 1); put(4095, 12); }
        for (let i = 0; i < plain.length;) {
            let count = 0;
            if (distance && i >= distance)
                while (count < 512 && i + count < plain.length && plain[i + count] === plain[i + count - distance]) ++count;
            if (count >= 3) {
                if (distance < 64) { put(0, 2); put(distance, 6); }
                else if (distance < 320) { put(3, 2); put(0, 1); put(distance - 64, 8); }
                else { put(3, 2); put(1, 1); put(distance - 320, 12); }
                const zeros = Math.floor(Math.log2(count - 1));
                put(0, zeros); put(1, 1); put(count - 1 - 2 ** zeros, zeros);
                i += count;
            } else {
                put(plain[i] & 128 ? 1 : 2, 2); put(plain[i++] & 127, 7);
            }
        }
        const header = Buffer.alloc(8);
        header.writeUInt16LE((cm ? 0 : 0x8000) | (bytes.length + 4)); header.writeUInt16LE(plain.length, 2);
        header.write('DS', 4);
        if (cm) {
            chunks.push(Buffer.from([1]));
            header[7] = 1;
        }
        chunks.push(header, Buffer.from(bytes));
    }
    if (cm) chunks.push(Buffer.alloc(3));
    return Buffer.concat(chunks);
}
