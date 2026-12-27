import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { hashFile, repo, writeJson } from '../support/fixture-process.mjs';

// Only the isolated DOS disk gets the Mini-Windows VGA variant.
export function prepareMiniVga(windows, logs, ini) {
    const input = path.join(process.env.NTVDM_TEMP, 'fixtures/media/pwin32/VGA.DRV');
    assert.equal(hashFile(input), '53312ED013BDA513C74E33659F4EE7D1B4F2B1CF1A06AED672432A8FBC4A820A');
    fs.copyFileSync(input, path.join(windows, 'SYSTEM/VGAMINI.DRV'), fs.constants.COPYFILE_EXCL);
    const before = path.join(windows, 'SYSTEM.INI'), after = path.join(logs, 'mini-system.ini');
    execFileSync(ini, [before, after, 'set', 'boot', 'display.drv', 'VGAMINI.DRV'], {windowsHide:true, timeout:30000});
    fs.copyFileSync(after, before);
}

export function verifyPixels(source, logs, variant, flags) {
    const archive = path.join(logs, variant + '-pixels.bin');
    fs.copyFileSync(source, archive, fs.constants.COPYFILE_EXCL);
    const bytes = fs.readFileSync(archive);
    assert.equal(bytes.length, 4096, 'Incomplete pixel witness');
    let offset = 0;
    for (const width of [1, 2, 3, 8]) {
        for (let x = 8; x <= 15; ++x) {
            for (let pixel = 0; pixel < 32; ++pixel, offset += 4) {
                assert.equal(bytes.readUInt32LE(offset), pixel >= x && pixel < x + width ? 0 : 0x00ffffff,
                    variant + ' width=' + width + ' x=' + x + ' pixel=' + pixel);
            }
        }
    }
    writeJson(path.join(logs, 'patinvert.json'), {
        variant, rectangles: 32, pixels: 1024, passed: true, sha256: hashFile(archive), flags
    });
}
