import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { freshGuestProbePath, prepareGuestProbeCopy, removeGuestProbeCopy } from './prepare-guest-probe-copy.mjs';
import { runGuestCommand, runPreparedWindowsDesktop } from './run-prepared-windows-desktop.mjs';

const allVariants = ['standard-installed', 'standard-mini-vga', 'enhanced-installed'];
const { PackageRoot, InstallSource, InstallRoot, VgaDriver, Observer, OutputRoot, Variants = allVariants.join(',') } =
    fixtureOptions(['PackageRoot', 'InstallSource', 'VgaDriver', 'Observer', 'OutputRoot'], ['InstallRoot', 'Variants']);
const variants = Variants.split(',');
assert(new Set(variants).size === variants.length && variants.every(variant => allVariants.includes(variant)), 'Unknown or repeated variant');
const vgaHash = '53312ED013BDA513C74E33659F4EE7D1B4F2B1CF1A06AED672432A8FBC4A820A';
assert.equal(hashFile(VgaDriver), vgaHash, 'Unexpected Mini-Windows VGA driver identity');
const release = path.join(repo, 'assets/release');
const install = path.resolve(InstallRoot ?? freshGuestProbePath('31', InstallSource));
const out = path.resolve(OutputRoot);
const guest = name => path.join(install, name);
const log = name => path.join(out, name);
const system = guest('SYSTEM.INI');
const andCheck = async (file, args, receipt) => {
    assert.equal((await runOwned(file, args, { stdout: log(receipt), timeout: 30000 })).exit, 0, receipt);
};
assert(!fs.existsSync(install) && !fs.existsSync(out), 'Use fresh guest and evidence paths');

function checkPixels(bytes, variant) {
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
}

let copy;
const results = [];
try {
    copy = await prepareGuestProbeCopy({ Version: '31', InstallSource, InstallRoot: install, OutputRoot: out,
        DriverImage: path.join(release, 'mltitask.386'), InstanceDriver: path.join(release, 'insignia.386') });
    assert.equal((await buildFixture(['x64', 'win31-matrix'], { stdout: log('witness-build.log') })).exit, 0, 'Guest probe build failed');
    assert.equal((await buildFixture(['x64', 'win31-probe-paths'], { stdout: log('paths-build.log') })).exit, 0, 'Path binder build failed');
    const cache = path.join(repo, 'build/.ninja/fixtures-x64');
    const probe = log('PATINV.EXE');
    const pixels = guest('PATCH/PIXELS.BIN');
    assert(!fs.existsSync(pixels), 'Existing pixel witness');
    fs.copyFileSync(path.join(cache, 'guest-probes/win31-matrix/PATINV.EXE'), probe, fs.constants.COPYFILE_EXCL);
    await andCheck(path.join(cache, 'win31-probe-paths.exe'), ['--fields', probe, '@W31_PIXEL_PATH@', pixels], 'pixel-path.log');
    const originalSystem = log('original-system.ini');
    fs.copyFileSync(system, originalSystem);
    await runGuestCommand('prepare-win31-matrix', ['launch', install, out, '0', '0', 'none', '0'], out, 'launch.log');
    for (const variant of variants) {
        const enhanced = variant === 'enhanced-installed';
        fs.copyFileSync(originalSystem, system);
        await andCheck(path.join(release, 'PIF.EXE'), ['update', guest('PATCH/WIN.PIF'), '--arguments', enhanced ? '/3' : '/S'],
            variant + '-pif.log');
        if (variant === 'standard-mini-vga') {
            fs.copyFileSync(VgaDriver, guest('SYSTEM/VGAMINI.DRV'), fs.constants.COPYFILE_EXCL);
            const updated = log('mini-system.ini');
            await andCheck(path.join(release, 'INI.EXE'), [system, updated, 'set', 'boot', 'display.drv', 'VGAMINI.DRV'],
                'mini-vga.log');
            fs.copyFileSync(updated, system);
        }
        const matrix = await runPreparedWindowsDesktop({ PackageRoot, InstallRoot: install, Observer, OutputRoot: log(variant),
            Case: (enhanced ? '386' : 'std') + '-dosonly0', WindowsProbeImage: probe, TimeoutMs: 60000 });
        const archive = log(variant + '-pixels.bin');
        fs.renameSync(pixels, archive);
        checkPixels(fs.readFileSync(archive), variant);
        results.push({ variant, rectangles: 32, pixels: 1024, passed: true, sha256: hashFile(archive), flags: matrix.flags });
        writeJson(log('result.json'), results);
    }
} finally {
    try {
        for (const row of copy?.Original ?? []) assert.equal(hashFile(copy.Source + row.path), row.sha256, 'Source changed: ' + row.path);
    } finally {
        removeGuestProbeCopy(install, out, InstallSource);
    }
}
console.log('PASS Win31 PATINVERT ' + variants.join(', '));
