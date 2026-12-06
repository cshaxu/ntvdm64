import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, Observer, OutputRoot, Case, Probe } =
    fixtureOptions(['PackageRoot', 'Observer', 'OutputRoot', 'Case'], ['Probe']);
assert(['host-root', 'redirection'].includes(Case), 'Select host-root or redirection');
assert(Case !== 'host-root' || Probe, 'Host-root requires the native witness executable');
const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
const observer = fs.realpathSync(Observer);
const probe = Probe && fs.realpathSync(Probe);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const results = [];
await withPhysicalRuntimeStage(PackageRoot, observer, async (root, bin) => {
    saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const system32 = path.join(process.env.SystemRoot, 'System32');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$|NtvdmSystemRoot$|HOST_ROOT_REPORT$)/i.test(key)));
    Object.assign(env, { PATH: bin + ';' + system32, MVDM_OBSERVER_PRIVATE_DESKTOP: '1', MVDM_OBSERVER_OWN_JOB: '1' });
    const run16 = path.join(bin, 'run16.exe');
    if (Case === 'host-root') {
        await verifyHostRoot({ root, bin, run16, env });
    } else {
        await verifyRedirection({ bin, run16, system32, env });
    }
}, { freshPackageIdentity: true, retireOwnedUsers: true });
writeJson(path.join(out, 'result.json'), results);

async function observe(name, image, cwd, args, env, timeout, exit) {
    const report = path.join(out, name + '.txt');
    const result = await runOwned(observer, [image, cwd, report, ...args], {
        cwd, env, timeout, stdout: path.join(out, name + '.stdout'), stderr: path.join(out, name + '.stderr')
    });
    const fields = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(result.exit === 0 && fields.includes('result=exited') &&
        fields.includes('exit=0x' + exit.toString(16).padStart(8, '0')), 'Wrong exit evidence: ' + name);
    return fs.readFileSync(report + '.console.txt', 'utf8');
}

async function verifyHostRoot({ root, bin, run16, env }) {
    const cwd = path.join(root, 'tests');
    fs.mkdirSync(cwd, { recursive: true });
    const guestProbe = path.join(cwd, 'HROOT.EXE');
    fs.copyFileSync(probe, guestProbe, fs.constants.COPYFILE_EXCL);
    writeJson(path.join(out, 'inputs.json'), [probe, observer].map(file => ({ file, sha256: hashFile(file) })));
    const command = path.join(bin, 'COMMAND.COM');
    for (const [name, args] of [
        ['direct', [guestProbe]],
        ['dos-native', [command, '/c', 'HROOT.EXE']],
        ['nested-dos-native', [command, '/c', 'COMMAND.COM', '/c', 'HROOT.EXE']]
    ]) {
        const host = path.join(out, name + '.host.txt');
        const text = await observe(name, run16, cwd, [...args, '--observation-timeout-ms', '20000'],
            { ...env, MVDM_OBSERVER_SHORT_HISTORY: '1', HOST_ROOT_REPORT: host, NtvdmSystemRoot: 'C:\\wrong-root' }, 30000, 0);
        const rootPath = process.env.SystemRoot;
        const witness = fs.readFileSync(host, 'utf16le').split(/\r?\n/).map(line => line.toLowerCase());
        for (const [key, value] of [['SYSTEMROOT', rootPath], ['Windows', rootPath], ['System', path.join(rootPath, 'System32')]]) {
            assert(witness.includes((key + '=' + value).toLowerCase()), 'Native host root changed: ' + name + ' ' + key);
        }
        assert(text.includes('NATIVE-HOST-ROOT-PASS'), 'Missing actual native output: ' + name);
        results.push({ name, exit: 0, rootPreserved: true });
        console.log('PASS native host root: ' + name);
    }
}

async function verifyRedirection({ bin, run16, system32, env }) {
    const file = path.join(out, 'redirect.txt');
    const pipe = path.join(out, 'pipe.txt');
    const ver = path.join(out, 'ver.txt');
    const launcher = '"' + run16 + '"';
    const commands = [
        launcher + ' cmd /d /c echo REDIRECT-ONE > "' + file + '"',
        launcher + ' cmd /d /c echo APPEND-TWO >> "' + file + '"',
        launcher + ' cmd /d /c echo PIPE-THREE | findstr PIPE-THREE > "' + pipe + '"',
        launcher + ' cmd /c ver > "' + ver + '"',
        'exit /b 23'
    ];
    const text = commands.join('\r') + '\r';
    await observe('redirection', path.join(system32, 'cmd.exe'), bin,
        ['/d', '/k', '--observe-console-input-text', text, '--observe-console-line-delay-ms', '1800', '--observation-timeout-ms', '35000'],
        env, 45000 + 100 * text.length + 1800 * commands.length, 23);
    assert.match(fs.readFileSync(file, 'utf8'), /REDIRECT-ONE\s+APPEND-TWO/);
    assert.equal(fs.readFileSync(pipe, 'utf8').trim(), 'PIPE-THREE');
    assert.match(fs.readFileSync(ver, 'utf8'), /Microsoft Windows \[Version/);
    results.push({ name: 'redirection', exit: 23, witnesses: ['redirect', 'append', 'pipeline', 'ver'] });
    console.log('PASS native Console redirection, append, pipeline and cmd /c ver');
}
