import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

const variants = {
    'win101-image': ['PatchedImageRoot', 'PackageInput', 'OriginalInstallation', 'Setver'],
    'win101-install': ['DriverBuild', 'GuardBuild', 'PackageInput', 'OriginalInstallation', 'InstallTarget'],
    'win31-ini': ['InstallRoot', 'Driver']
};
const [variant, ...args] = process.argv.slice(2);
assert(Object.hasOwn(variants, variant), 'Use win101-image, win101-install or win31-ini');
const options = fixtureOptions(['BuildRoot', ...variants[variant]], [], args);
const root = buildOwnedPath(path.resolve(repo, options.BuildRoot));
assert(!fs.existsSync(root), 'Require fresh output');
const input = name => fs.realpathSync(path.resolve(repo, options[name]));
const copy = (from, to) => fs.copyFileSync(from, to);
const readJson = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
function buildInput(name) {
    const value = input(name);
    const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), value);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Build-owned input required: ' + name);
    return value;
}
function copyFiles(source, destination) {
    fs.mkdirSync(destination);
    return fs.readdirSync(source, { withFileTypes: true }).filter(entry => entry.isFile()).map(({ name }) => {
        const file = path.join(source, name);
        copy(file, path.join(destination, name));
        return { name, sha256: hashFile(file), length: fs.statSync(file).size };
    });
}
function cloneRuntime(packageRoot) {
    fs.mkdirSync(root);
    const runtime = path.join(root, 'runtime');
    fs.cpSync(packageRoot, runtime, { recursive: true, errorOnExist: true, force: false });
    fs.mkdirSync(path.join(runtime, 'TMP'));
    return runtime;
}

function stageImage() {
    const patch = input('PatchedImageRoot');
    const original = input('OriginalInstallation');
    const setver = input('Setver');
    const proof = readJson(path.join(patch, 'installation.json'));
    const patched = path.join(patch, 'WIN100.BIN');
    assert(proof.allOtherBytesUnchanged && proof.originalSha256.toUpperCase() === hashFile(path.join(original, 'WIN100.BIN')) &&
        proof.outputSha256.toUpperCase() === hashFile(patched), 'Image installation proof mismatch');
    const runtime = cloneRuntime(input('PackageInput'));
    const windows = path.join(runtime, 'WIN101');
    const originalInputs = copyFiles(original, windows);
    copy(patched, path.join(windows, 'WIN100.BIN'));
    copy(setver, path.join(runtime, 'system32/SETVER.EXE'));
    fs.appendFileSync(path.join(runtime, 'system32/config.nt'),
        '\r\nREM Private Win1.01 compatibility device.\r\ndevice=Z:\\system32\\SETVER.EXE\r\n', 'ascii');
    for (const [source, target] of [['win101_return.bat', 'RETWIN.BAT'], ['win101_repeat.bat', 'REPEAT.BAT']]) {
        copy(path.join(repo, 'test/integration/win101-mouse', source), path.join(windows, target));
    }
    writeJson(path.join(root, 'inputs.json'), { role: 'mouse-module-image-test', runtime, windows, originalInputs,
        imageProof: proof, setverSha256: hashFile(setver), workerSha256: hashFile(path.join(runtime, 'system32/ntvdm.exe')) });
}

function stageInstallation() {
    const guard = buildInput('GuardBuild');
    const packageRoot = buildInput('PackageInput');
    const driver = path.join(buildInput('DriverBuild'), 'MOUSE.DRV');
    const guardManifest = readJson(path.join(guard, 'build.json'));
    const executable = path.join(guard, 'ntvdm.exe');
    assert(guardManifest.role === 'test-only-restricted-write-relink-not-product' &&
        guardManifest.baselineSha256.toUpperCase() === hashFile(path.join(packageRoot, 'system32/ntvdm.exe')) &&
        guardManifest.executableSha256.toUpperCase() === hashFile(executable), 'Guard/base identity mismatch');
    const runtime = cloneRuntime(packageRoot);
    const originalRoot = input('OriginalInstallation');
    const media = path.join(runtime, 'MEDIA');
    const originalInputs = copyFiles(originalRoot, media);
    copy(executable, path.join(runtime, 'system32/ntvdm.exe'));
    copy(driver, path.join(media, 'MOUSE.DRV'));
    fs.appendFileSync(path.join(runtime, 'system32/config.nt'),
        '\r\nREM Original Setup child execution stays inside this DOS machine.\r\ndosonly\r\n', 'ascii');
    writeJson(path.join(root, 'inputs.json'), { role: 'private-original-setup-installation-not-product',
        root, runtime, media, expectedDestination: options.InstallTarget, originalRoot, originalInputs,
        addonDriverSha256: hashFile(driver), guardSha256: hashFile(executable), guardMap: path.join(guard, 'ntvdm.exe.map') });
}

function stageWin31Ini() {
    const install = input('InstallRoot');
    const driver = buildInput('Driver');
    const ini = path.join(install, 'SYSTEM.INI');
    const original = fs.readFileSync(ini, 'latin1');
    const boot = /^\[boot\][^\r\n]*\r?\n([\s\S]*?)(?=^\[|(?![\s\S]))/im.exec(original);
    const entry = /^mouse\.drv=[^\r\n]*/gim;
    assert(boot && [...boot[1].matchAll(entry)].length === 1, 'Ambiguous mouse selection');
    const targetDriver = path.join(install, 'PATCH/MOUSE.DRV');
    const body = boot[1].replace(entry, () => 'mouse.drv=' + targetDriver);
    const start = boot.index + boot[0].length - boot[1].length;
    fs.mkdirSync(root);
    copy(ini, path.join(root, 'SYSTEM-before.INI'));
    copy(driver, path.join(root, 'MOUSE.DRV'));
    fs.writeFileSync(path.join(root, 'SYSTEM.INI'), original.slice(0, start) + body + original.slice(start + boot[1].length), 'latin1');
    writeJson(path.join(root, 'preparation.json'), { role: 'staged driver selection', installation: install,
        originalIniSha256: hashFile(ini), driverSha256: hashFile(driver), targetDriver,
        originalRetailMouseSha256: hashFile(path.join(install, 'SYSTEM/MOUSE.DRV')) });
}

({ 'win101-image': stageImage, 'win101-install': stageInstallation, 'win31-ini': stageWin31Ini })[variant]();
console.log('PASS prepared ' + variant + ' fixture');
