import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { Observer, BuildRoot, PackageRoot, LogRoot, Prefix } =
    fixtureOptions(['Observer', 'BuildRoot', 'PackageRoot', 'LogRoot', 'Prefix']);
assert.match(Prefix, /^[a-z0-9-]+$/i, 'Invalid prefix');
const logs = buildOwnedPath(LogRoot);
const observer = fs.realpathSync(Observer);
const build = fs.realpathSync(BuildRoot);
const client = path.join(build, 'console-client-test.exe');
const service = path.join(build, 'basesrv-service-reservation-test.exe');
const fixtureSource = fs.readFileSync(path.join(repo, 'test/adapter-basesrv/base_service_reservation_test.c'), 'utf8');
const catalogue = /static const char \*modes\[\]\s*=\s*\{([^}]+)\}/.exec(fixtureSource)?.[1];
assert(catalogue, 'Missing service fixture mode catalogue');
const modes = [...catalogue.matchAll(/"(--[a-z-]+)"/g)].map(match => match[1]);
assert(modes.includes('--reservation-child'), 'Missing service child mode');

fs.mkdirSync(logs);
requirePrivateDesktop(observer, path.join(logs, 'environment.txt'));
writeJson(path.join(logs, 'inputs.json'), [observer, client, service].map(image => ({ image, sha256: hashFile(image) })));
const results = [];
await withPhysicalRuntimeStage(PackageRoot, observer, async stage => {
    async function check(image, name, mode, expected) {
        const report = path.join(logs, Prefix + '-' + name + '.txt');
        const result = await runOwned(observer, [
            image, stage, report, '--observation-timeout-ms', '20000', ...(mode ? [mode] : [])
        ], {
            stdout: report + '.observer.txt', timeout: 40000,
            env: { ...process.env, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' }
        });
        assert.equal(result.exit, 0, 'Observer failed: ' + report);
        const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(lines.includes('result=exited') && lines.includes('exit=0x' + expected), 'Unexpected result: ' + report);
        assert.match(fs.readFileSync(report + '.console.txt', 'utf8'), /PASS/i, 'Missing fixture witness: ' + name);
        results.push({ name, expected, observerExit: result.exit, result: 'pass' });
        console.log('PASS ' + name);
    }

    // The close callback is a fixture substitute. Guest closure has a separate check.
    await check(client, 'callback', '', '00000049');
    await check(client, 'hung-callback', '--close-hang', 'c000013a');
    await check(client, 'pipe-error', '--broken-pipe', '00000000');
    await check(service, 'service-default', '', '00000000');
    for (const mode of modes.filter(value => value !== '--reservation-child')) {
        await check(service, 'service-' + mode.slice(2), mode, '00000000');
    }
}, { freshPackageIdentity: true, retireOwnedUsers: true });
writeJson(path.join(logs, 'results.json'), results);
