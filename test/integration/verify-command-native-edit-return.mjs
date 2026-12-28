import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, buildOwnedPath, fixtureOptions, repo, runOwned } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { saveRuntimeManifest, withReadOnlyRuntime } from './observation/runtime-package.mjs';

const { Observer, PackageRoot, ReportPath, LogonEnvironment = '0' } =
    fixtureOptions(['Observer', 'PackageRoot', 'ReportPath'], ['LogonEnvironment']);
assert(/^[01]$/.test(LogonEnvironment), 'Expected --logon-environment 0 or 1');
assert(!process.env.MVDM_OBSERVER_WINDOW_INPUT, 'The Ctrl+Q fixture requires real Console input records');
const observer = fs.realpathSync(Observer);
const report = buildOwnedPath(ReportPath);
assert(!fs.existsSync(report), 'Use a fresh report');
const edit = path.join(process.env.WINDIR, 'System32/edit.exe');
assert(fs.existsSync(edit), 'Installed modern EDIT is required');

await withReadOnlyRuntime(PackageRoot, observer, async (root, binary) => {
    saveRuntimeManifest(root, report + '.manifest.json');
    let env = { ...process.env };
    if (LogonEnvironment === '1') {
        const built = await buildFixture(['x64', 'logon-environment'], { stdout: report + '.environment-build.log' });
        assert.equal(built.exit, 0, 'Native environment reader build failed');
        env = await logonEnvironmentVariables(path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe'),
            report + '.environment-process.json');
    }
    Object.assign(env, {
        ...ownedDesktop,
        MVDM_OBSERVER_MILESTONE_INPUT: '1',
        MVDM_OBSERVER_INITIAL_GEOMETRY: '80,30',
        PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32')
    });
    const shape = ['"Name","Length"', ...Object.entries(env).map(([name, value]) =>
        '"' + name.replaceAll('"', '""') + '","' + value.length + '"')];
    fs.writeFileSync(report + '.environment-shape.csv', shape.join('\r\n') + '\r\n', { flag: 'wx' });
    const input = ['cmd.exe /d', edit, '\x11', 'echo S40-NATIVE-RETURN-OK', 'exit',
        path.join(binary, 'MEM.EXE'), 'exit', ''].join('\r');
    const result = await runOwned(observer, [path.join(binary, 'run16.exe'), root, report,
        path.join(binary, 'COMMAND.COM'), '--observe-console-input-text', input,
        '--observe-console-line-delay-ms', '1800', '--observation-timeout-ms', '35000'], {
        env, timeout: 60000, stdout: report + '.observer.stdout.txt', stderr: report + '.observer.stderr.txt'
    });
    assert.equal(result.exit, 0, 'EDIT return observer failed');
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    for (const line of ['result=exited', 'exit=0x00000001', 'scripted-console-input=delivered']) {
        assert(status.includes(line), 'Missing EDIT return witness: ' + line);
    }
    const snapshot = line => fs.readFileSync(report + '.line-' + line + '.console.txt', 'utf8');
    const editor = snapshot('02');
    assert.match(editor, /File  Edit  View  Help/i);
    assert.match(editor, /\[CRLF\].*\[UTF-8\].*1:1/i);
    assert.match(snapshot('04'), /^\[\d+\] S40-NATIVE-RETURN-OK\r?$/m);
    const dos = snapshot('06');
    const command = dos.toLowerCase().lastIndexOf('>' + path.join(binary, 'MEM.EXE').toLowerCase());
    assert(command >= 0, 'Missing DOS MEM command after CMD exit');
    assert.match(dos.slice(command), /bytes total conventional memory/i);
});
console.log('PASS modern EDIT screen and Ctrl+Q, CMD echo, DOS MEM and original COMMAND exit 1');
