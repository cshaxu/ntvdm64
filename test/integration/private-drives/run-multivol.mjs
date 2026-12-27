import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { withEvidence, buildOwnedPath, fixtureOptions, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { observeDos, observer, stageDos } from './observe-private-dos.mjs';
import { requirePrivateDesktop, saveRuntimeManifest } from '../observation/runtime-package.mjs';

const flags = new Set();
const options = [];
const switches = { '--missing-dll': 'missing', '-missingdll': 'missing',
    '--duplicate-driver': 'duplicate', '-duplicatedriver': 'duplicate' };
const args = process.argv.slice(2);
for (let index = 0; index < args.length; ++index) {
    const kind = switches[args[index].toLowerCase()];
    if (kind) flags.add(kind);
    else options.push(args[index], args[++index]);
}
const { PackageRoot, OutputRoot, FixtureRoot } = fixtureOptions(['PackageRoot'], ['OutputRoot', 'FixtureRoot'], options);
const fixtureRoot = FixtureRoot ? buildOwnedPath(FixtureRoot) : path.join(process.env.NTVDM_TEMP, 'private-drives');
await withEvidence('multivol', OutputRoot, async out => {
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const missingDll = flags.has('missing');
const duplicateDriver = flags.has('duplicate');
const probeName = missingDll ? 'MULTINOD.COM' : 'MULTIDOS.COM';
const probe = path.join(fixtureRoot, 'setup-addon', probeName);
const driver = path.join(repo, 'assets/release/W9XFAT.SYS');
const provider = path.join(repo, 'assets/release/W9XFAT.DLL');
writeJson(path.join(out, 'inputs.json'), [driver, provider, probe].map(file => ({ path: file, sha256: hashFile(file) })));

await stageDos(PackageRoot, [probe], async (stage, binary) => {
    fs.writeFileSync(path.join(out, 'stage.txt'), stage + '\n');
    saveRuntimeManifest(stage, path.join(out, 'components.json'));
    const c = path.join(stage, 'drivec');
    const instance = path.join(out, 'instance.json');
    const d = path.join(stage, 'drived');
    const empty = path.join(stage, 'empty');
    const mount = path.join(stage, 'driveroot');
    for (const dir of [c, d, empty, mount]) fs.mkdirSync(dir);
    const guestRoot = path.join(mount, stage.slice(3));
    fs.mkdirSync(guestRoot, { recursive: true });
    for (const name of ['system32', 'system', 'softpc', 'SYSTEM.INI', 'tests']) {
        const item = path.join(stage, name);
        if (fs.existsSync(item)) fs.cpSync(item, path.join(guestRoot, name), { recursive: true });
    }
    const mapped = new Map([['C', c], ['D', d], [stage[0].toUpperCase(), mount]]);
    let ini = '[Drives]\r\n';
    for (const letter of 'ABCDEFGHIJKLMNOPQRSTUVWXYZ') ini += letter + '=' + (mapped.get(letter) ?? empty) + '\r\n';
    fs.writeFileSync(path.join(stage, 'ntvdm64.ini'), ini, 'ascii');
    fs.writeFileSync(path.join(out, 'ntvdm64.ini'), ini, 'ascii');
    fs.writeFileSync(path.join(c, 'MARKER.TXT'), 'C', 'ascii');
    fs.writeFileSync(path.join(d, 'MARKER.TXT'), 'D', 'ascii');
    fs.copyFileSync(driver, path.join(c, 'W9XFAT.SYS'));
    const config = path.join(binary, 'CONFIG.NT');
    const device = 'device=C:\\W9XFAT.SYS\r\n';
    for (const file of [config, path.join(guestRoot, 'system32', 'CONFIG.NT')]) {
        fs.appendFileSync(file, '\r\n' + device.repeat(duplicateDriver ? 2 : 1), 'ascii');
    }
    fs.copyFileSync(config, path.join(out, 'CONFIG.NT'));
    const installedProvider = path.join(binary, 'W9XFAT.DLL');
    if (missingDll) {
        if (fs.existsSync(installedProvider)) fs.unlinkSync(installedProvider);
    } else fs.copyFileSync(provider, installedProvider);

    await observeDos(stage, binary, out, probeName, { environment: { NTVDM_FAT_LOG: path.join(out, 'fat.log') } });
    const command = fs.readFileSync(path.join(out, 'observer.txt.command-line.txt'), 'utf8');
    const run16Id = Number(/ --id=(\d+) /.exec(command)?.[1]);
    assert.equal(run16Id, process.pid);
    writeJson(instance, {run16Id});
    const witness = missingDll ? 'NOADDON.TXT' : 'MULTIDOS.TXT';
    fs.copyFileSync(path.join(c, witness), path.join(out, witness));
    assert(!fs.readdirSync(out).some(name => /\.boot$/i.test(name)), 'Unexpected persistent boot state');
    writeJson(path.join(out, 'result.json'), {
        missingDll, duplicateDriver, passed: true, guestChecksPassed: true, normalExit: true, isolated: true, witness
    });
}, true);
writeJson(path.join(out, 'cleanup.json'), { stageRemoved: true, scopeStopped: true });
console.log('PASS ' + out);
});
