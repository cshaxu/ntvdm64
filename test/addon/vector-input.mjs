export function vectorInput(buffers) {
    return Buffer.concat(buffers.flatMap(bytes => {
        const size = Buffer.alloc(4);
        size.writeUInt32LE(bytes.length);
        return [size, bytes];
    }));
}
