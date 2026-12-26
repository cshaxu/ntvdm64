import assert from 'node:assert/strict';
import fs from 'node:fs';

function bitmap(file, width, height, bits, offset) {
    const b = Buffer.isBuffer(file) ? file : fs.readFileSync(file);
    if (b.length === offset + width * Math.abs(height) * bits / 8 &&
        b.readUInt16LE() === 0x4d42 && b.readUInt32LE(2) === b.length &&
        b.readUInt32LE(10) === offset && b.readUInt32LE(14) === 40 &&
        b.readInt32LE(18) === width && b.readInt32LE(22) === height &&
        b.readUInt16LE(26) === 1 && b.readUInt16LE(28) === bits && b.readUInt32LE(30) === 0)
        return b;
}

// Compare a fresh NTCON surface against the installed source's LOGOS.SYS.
// The caller separately verifies the guest's shutdown request and cleanup.
export function matchesSafePowerOff(logos, frame) {
    const logo = bitmap(logos, 320, 400, 8, 1078);
    assert(logo, 'Invalid Windows 9x LOGOS.SYS');
    const shot = bitmap(frame, 640, -400, 32, 54);
    if (!shot) return false;

    // Bottom-up palette indices, six-bit VGA DAC and doubled horizontal pixels.
    let ink = false, background = false;
    let dst = 54;
    for (let y = 399; y >= 0; --y) {
        for (let x = 0; x < 320; ++x, dst += 8) {
            const index = logo[1078 + y * 320 + x];
            const rgb = logo.readUInt32LE(54 + index * 4) & 0xfcfcfc;
            if (shot.readUIntLE(dst, 3) !== rgb || shot.readUIntLE(dst + 4, 3) !== rgb) return false;
            if (rgb) ink = true;
            else background = true;
        }
    }
    return ink && background;
}
