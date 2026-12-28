import { observerJob } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const { PackageRoot, Observer, BuildRoot } = fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot']);
const out = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);
const observer = fs.realpathSync(Observer);
const runner = fileURLToPath(import.meta.url);
const sourceDir = path.join(repo, 'test/integration/observation');
const native = path.join(repo, 'build/.ninja/fixtures-x86');
const pifPreparation = path.join(repo, 'test/integration/setup/prepare-memory-pif.cmd');
const environmentExe = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
async function prepare(architecture, target) {
    const result = await buildFixture([architecture, target], {
        stdout: path.join(out, target + '.stdout.txt'), stderr: path.join(out, target + '.stderr.txt')
    });
    writeJson(path.join(out, target + '.process.json'), result);
    assert.equal(result.exit, 0, target + ' build failed');
}

function csv(file, headings, rows) {
    const quote = value => '"' + String(value).replaceAll('"', '""') + '"';
    fs.writeFileSync(file, [headings, ...rows].map(row => row.map(quote).join(',')).join('\r\n') + '\r\n', { flag: 'wx' });
}
function snapshot(files) {
    return files.map(file => ['SHA256', hashFile(file), file]);
}
function saveHashes(root, name, rows) {
    csv(path.join(root, name + '.csv'), ['Algorithm', 'Hash', 'Path'], rows);
}
function unchanged(rows, message) {
    for (const [, hash, file] of rows) assert.equal(hashFile(file), hash, message + ': ' + file);
}
async function runTool(root, name, image, args, timeout, env) {
    const result = await runOwned(image, args, { cwd: root, stdout: path.join(root, name + '.stdout.txt'),
        stderr: path.join(root, name + '.stderr.txt'), timeout, env,
        windowsVerbatimArguments: image === (process.env.ComSpec || 'cmd.exe') });
    writeJson(path.join(root, name + '.process.json'), { ...result, image, arguments: args, timeout });
    fs.writeFileSync(path.join(root, name + '.exit.txt'), result.exit + '\n');
    assert.equal(result.exit, 0, name + ' failed');
}
function cmd(root, name, script, args, timeout) {
    return runTool(root, name, process.env.ComSpec || 'cmd.exe',
        ['/d', '/v:off', '/s', '/c', cmdLine(script, args)], timeout);
}

try {
    await runTool(out, 'token-context', path.join(process.env.SystemRoot, 'System32/whoami.exe'), ['/groups', '/fo', 'csv'], 15000);
    const label = fs.readFileSync(path.join(out, 'token-context.stdout.txt'), 'utf8').match(/S-1-16-\d+/)?.[0];
    assert.equal(label, 'S-1-16-8192', 'Expected desktop-capable medium token');
    writeJson(path.join(out, 'runner-context.json'), { parent_pid: process.pid, host_path: process.execPath,
        integrity_sid: label, token_class: 'medium', script_sha256: hashFile(runner), private_desktop: true });
    await prepare('x86', 'wow-ems');
    await prepare('x64', 'logon-environment');
    await withPhysicalRuntimeStage(PackageRoot, observer, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        fs.mkdirSync(tests, { recursive: true });
        await cmd(out, 'pif-profile', pifPreparation, [tests, '--close-on-exit'], 30000);
        const profile = snapshot([path.join(sourceDir, 'fixtures/memory-profile.pif'),
            pifPreparation, ...['E30.PIF', 'E30.NT', 'E30AUTO.NT'].map(name => path.join(tests, name))]);
        const runtimeNames = new Set(['run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe',
            'wow32.dll','vdmredir.dll','nthook32.dll','nthook64.dll','command.com', 'dosx.exe']);
        saveHashes(out, 'runtime-inputs', snapshot(fs.readdirSync(binary).filter(name => runtimeNames.has(name.toLowerCase()))
            .map(name => path.join(binary, name))));
        const env = await logonEnvironmentVariables(environmentExe, path.join(out, 'environment-process.json'));
        Object.assign(env, { TEMP: stage, TMP: stage, TMPDIR: stage, ...observerJob });
        csv(path.join(out, 'environment-shape.csv'), ['name', 'characters'],
            Object.entries(env).map(([name, value]) => [name, name.length + value.length + 2]));

        const program = path.join(out, 'EMSPROBE.COM');
        fs.copyFileSync(path.join(native, 'guest-probes/wow-ems/Mapping.COM'), program);
        const inputs = snapshot([runner, observer, environmentExe, path.join(sourceDir, 'logon-environment.mjs'),
            path.join(sourceDir, 'ems_mapping_probe.asm'), program]);
        saveHashes(out, 'inputs', [...inputs, profile.find(([, , file]) => file === pifPreparation)]);
        const target = path.join(tests, 'E30.COM');
        fs.copyFileSync(program, target, fs.constants.COPYFILE_EXCL);
        const hashes = [...profile, ...snapshot([target])];
        saveHashes(out, 'profile-inputs', hashes);
        const report = path.join(out, 'observer.txt');
        await runTool(out, 'observer', observer, [path.join(binary, 'run16.exe'), tests, report, '--wait',
            path.join(tests, 'E30.PIF'), '--observation-timeout-ms', '45000'], 55000, env);
        const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        assert(status.includes('result=exited') && status.includes('exit=0x00000000'), report);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8').toLowerCase();
        assert.doesNotMatch(screen, /(?:^|[ _])fail\b/);
        assert.equal(screen.split('ems map switch alias unmap move exchange window free pass').length, 2);
        unchanged(hashes, 'Memory profile or guest changed');
        unchanged(inputs, 'Mapping inputs changed');
        fs.unlinkSync(target);
        const message = 'PASS Mapping workload markers and guest exit 0';
        fs.writeFileSync(path.join(out, 'result.txt'), message + '\n');
        console.log(message);
    });
    writeJson(path.join(out, 'suite.json'), { passed: [{ workload: 'Mapping', negative: false }] });
    fs.writeFileSync(path.join(out, 'exit.txt'), '0\n');
} catch (error) {
    fs.writeFileSync(path.join(out, 'failure.txt'), (error.stack ?? String(error)) + '\n');
    fs.writeFileSync(path.join(out, 'exit.txt'), '1\n');
    throw error;
}
