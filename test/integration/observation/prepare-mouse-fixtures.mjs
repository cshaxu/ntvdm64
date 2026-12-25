import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';

const [variant, ...args] = process.argv.slice(2);
assert.equal(variant, 'win31-ini');
const options = fixtureOptions(['BuildRoot', 'InstallRoot', 'Driver'], [], args);
const root = buildOwnedPath(path.resolve(repo, options.BuildRoot));
assert(!fs.existsSync(root), 'Require fresh output');
const input = name => fs.realpathSync(path.resolve(repo, options[name]));
const copy = (from, to) => fs.copyFileSync(from, to);
function buildInput(name) {
    const value = input(name);
    const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), value);
    assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Build-owned input required: ' + name);
    return value;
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

stageWin31Ini();
console.log('PASS prepared win31-ini fixture');
