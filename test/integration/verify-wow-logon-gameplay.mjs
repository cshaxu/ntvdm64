import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { prepareTestMedia, testMedia } from '../support/test-media.mjs';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, freshEvidence, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { recordInputs, readObservation, writeObservationCsv } from './observation/performance-evidence.mjs';
import { assertNoConflictingPackageBroker, packageBinaryRoot, runtimePackageUsers, saveRuntimeManifest,
    withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { withMineObserver } from './observation/wow-mine-session.mjs';

const argv = process.argv.slice(2);
const flags = argv.filter(arg => /^--?installed$/i.test(arg));
assert(flags.length <= 1, 'Duplicate Installed switch');
const installed = flags.length === 1;
const { PackageRoot, Observer, GameProbe, BuildRoot, PrerequisiteRoot } = fixtureOptions(
    ['PackageRoot', 'Observer', 'GameProbe', 'BuildRoot'], ['PrerequisiteRoot'],
    argv.filter(arg => !/^--?installed$/i.test(arg)));
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
prepareTestMedia(['WIN31'], root);
const mine = path.join(testMedia('WIN31'), 'WINMINE.EXE');
const out = file => path.join(root, file);
const packageRoot = fs.realpathSync(PackageRoot);
assert(!installed || packageRoot.toLowerCase() === 'o:\\winnt', 'Installed observation is confined to O:\\WINNT');
const observer = fs.realpathSync(Observer);
const game = fs.realpathSync(GameProbe);

async function requirePrerequisite() {
    if (!PrerequisiteRoot) return;
    const receipt = path.resolve(PrerequisiteRoot, 'exit.txt');
    if (!fs.existsSync(receipt)) {
        const { pid, start } = JSON.parse(readObservation(path.resolve(PrerequisiteRoot) + '.process.json'));
        const millis = Date.parse(start);
        assert(Number.isInteger(pid) && pid > 0 && Number.isFinite(millis) && millis > 0,
            'Invalid prerequisite process identity');
        const created = (BigInt(millis) * 10000n + 116444736000000000n).toString(16).padStart(16, '0');
        writeJson(out('prerequisite.json'), { pid, start, timeoutSeconds: 6600 });
        const wait = await runOwned(observer, ['--wait-exact-process-exit', String(pid), '-', created], {
            stdout: out('prerequisite-process.txt'), stderr: out('prerequisite-process.err'), timeout: 6610000
        });
        assert.equal(wait.exit, 0, 'Prerequisite identity changed or process did not finish');
    }
    assert.equal(readObservation(receipt).trim(), '0', 'Prerequisite failed');
}

async function observe(stage, binary, logon) {
    const normal = file => path.join(out('Normal'), file);
    fs.mkdirSync(out('Normal'));
    saveRuntimeManifest(stage, normal('manifest.json'));
    recordInputs(normal('images.csv'), ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe', 'ntvwm.exe', 'ntmon.exe',
        'WOW32.DLL', 'VDMREDIR.DLL', 'nthook32.dll', 'nthook64.dll'].map(name => path.join(binary, name)));
    await withMineObserver(observer, stage, binary, normal('observer.txt'), {
        env: logon, target: mine, inheritedDesktop: true, timeout: 30000,
        ownedJob: installed, onSpawn: (pid, args) => writeJson(normal('owner.json'), {
            pid, start: new Date().toISOString(), command: args, desktop: 'inherited ordinary desktop', installed
        })
    }, async ({ worker, desktop }) => {
        const args = [String(worker), desktop, normal('mine'), '0'];
        const result = await runOwned(game, args, {
            cwd: root, env: { ...process.env, TEMP: root, TMP: root },
            timeout: 40000, stdout: normal('game.txt'), stderr: normal('game.err'),
            onSpawn: pid => writeJson(normal('game-owner.json'), {
                pid, start: new Date().toISOString(), command: args, timeoutSeconds: 40
            })
        });
        fs.writeFileSync(normal('game.exit.txt'), result.exit + '\n');
        assert.equal(result.exit, 0, 'Logon environment gameplay failed');
    });
    fs.writeFileSync(normal('exit.txt'), '0\n');
}

try {
    await requirePrerequisite();
    const build = await buildFixture(['x64', 'logon-environment'], { stdout: out('environment-build.log') });
    assert.equal(build.exit, 0, 'Native environment reader build failed');
    const logon = await logonEnvironmentVariables(path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe'),
        out('environment-process.json'));
    const shape = Object.entries(logon).map(([name, value]) => ({ name, characters: name.length + value.length + 2 }));
    writeObservationCsv(out('environment-shape.csv'), shape);
    writeJson(out('environment-contract.json'), { source: 'CreateEnvironmentBlock current token inherit=false',
        entries: shape.length, characters: 1 + shape.reduce((sum, row) => sum + row.characters, 0), filtering: false });
    recordInputs(out('probe-inputs.csv'), [mine, observer, game, fileURLToPath(import.meta.url)]);
    if (installed) {
        const binary = packageBinaryRoot(packageRoot);
        assertNoConflictingPackageBroker(observer, path.join(binary, 'ntsrv.exe'));
        assert.equal(runtimePackageUsers(observer, packageRoot), '', 'Preserve existing installed session');
        await observe(packageRoot, binary, logon);
        assert.equal(runtimePackageUsers(observer, packageRoot), '', 'Installed observation did not retire');
    } else {
        await withPhysicalRuntimeStage(packageRoot, observer, (stage, binary) => observe(stage, binary, logon),
            { retireOwnedUsers: true });
    }
    fs.writeFileSync(out('exit.txt'), '0\n');
    console.log('PASS WinMine gameplay and launcher completion with full logon environment');
} catch (error) {
    fs.writeFileSync(out('failure.txt'), error.stack + '\n');
    throw error;
}
