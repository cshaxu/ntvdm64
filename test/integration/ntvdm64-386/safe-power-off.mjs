import assert from 'node:assert/strict';
import { raster } from '../observation/surface.mjs';

// Compare a fresh NTCON surface against the installed source's LOGOS.SYS.
// The caller separately verifies the guest's shutdown request and cleanup.
export function matchesSafePowerOff(logo, frame) {
    assert(Buffer.isBuffer(logo) && logo.length === 1078 + 320 * 400 &&
        logo.readUInt16LE() === 0x4d42 && logo.readUInt32LE(2) === logo.length &&
        logo.readUInt32LE(10) === 1078 && logo.readUInt32LE(14) === 40 &&
        logo.readInt32LE(18) === 320 && logo.readInt32LE(22) === 400 &&
        logo.readUInt16LE(26) === 1 && logo.readUInt16LE(28) === 8 &&
        logo.readUInt32LE(30) === 0, 'Invalid Windows 9x LOGOS.SYS');
    let shot;
    try { shot = raster(frame); }
    catch (error) {
        if (error instanceof assert.AssertionError) return false;
        throw error;
    }
    if (shot.width !== 640 || shot.height !== 400) return false;

    // Bottom-up palette indices, six-bit VGA DAC and doubled horizontal pixels.
    let ink = false, background = false;
    let dst = 0;
    for (let y = 399; y >= 0; --y) {
        for (let x = 0; x < 320; ++x, dst += 8) {
            const index = logo[1078 + y * 320 + x];
            const rgb = logo.readUInt32LE(54 + index * 4) & 0xfcfcfc;
            if (shot.pixels.readUIntLE(dst, 3) !== rgb || shot.pixels.readUIntLE(dst + 4, 3) !== rgb) return false;
            if (rgb) ink = true;
            else background = true;
        }
    }
    return ink && background;
}
