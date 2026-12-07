import { crc32, deflateSync } from 'node:zlib';

export function encodeRgbPng(width, height, rows) {
    const description = Buffer.alloc(13);
    description.writeUInt32BE(width, 0);
    description.writeUInt32BE(height, 4);
    description[8] = 8;
    description[9] = 2;
    return Buffer.concat([Buffer.from('89504e470d0a1a0a', 'hex'), chunk('IHDR', description),
        chunk('IDAT', deflateSync(rows)), chunk('IEND', Buffer.alloc(0))]);
}

function chunk(type, bytes) {
    const result = Buffer.alloc(bytes.length + 12);
    result.writeUInt32BE(bytes.length, 0);
    result.write(type, 4, 4, 'ascii');
    bytes.copy(result, 8);
    result.writeUInt32BE(crc32(result.subarray(4, -4)), bytes.length + 8);
    return result;
}
