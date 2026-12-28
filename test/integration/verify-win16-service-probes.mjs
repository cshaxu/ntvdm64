import { ownedDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { packageBinaryRoot, requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const asyncCases = ['Completion', 'Cancel', 'TaskLoss', 'AsyncSelect', 'AsyncSelectTaskLoss'];
const { PackageRoot, Observer, BuildRoot, Case = 'Fixed', ToolHelpImage } =
    fixtureOptions(['PackageRoot', 'Observer', 'BuildRoot'], ['Case', 'ToolHelpImage']);
const toolHelp = ['ToolHelp', 'ToolHelpOriginal'].includes(Case);
const synchronous = ['Fixed', 'Original'].includes(Case);
assert(toolHelp || synchronous || asyncCases.includes(Case), 'Unknown Win16 probe case');
assert(toolHelp || !ToolHelpImage, 'ToolHelpImage only applies to the ToolHelp cases');

function decodeRecords(bytes, signature, names, single = false) {
    const size = 4 + 2 * names.length;
    assert(bytes.length >= size && bytes.length % size === 0 && (!single || bytes.length === size), 'Invalid guest report length');
    const record = bytes.subarray(bytes.length - size);
    for (let offset = 0; offset < bytes.length; offset += size) {
        assert.equal(bytes.toString('ascii', offset, offset + 4), signature, 'Invalid guest report signature');
    }
    return Object.fromEntries(names.map((name, index) => [name, record.readUInt16LE(4 + 2 * index)]));
}

function checkSynchronous(bytes) {
    const names = ['phase', 'errors', 'startup', 'calls', 'cancelled', 'cancel_error', 'selected',
        'restored', 'closed', 'freed', 'cleaned', 'task'];
    const row = decodeRecords(bytes, 'WSK1', names);
    assert(row.startup === 0 && row.calls && row.cancelled === 1 && row.cancel_error === 10004 &&
        row.selected === 0 && row.task, 'Common Winsock blocking-hook witness failed');
    if (Case === 'Original') {
        assert(row.phase === 1 && row.errors === 1 && !row.restored && !row.closed && !row.freed && !row.cleaned,
            'Original Winsock unhook rejection baseline changed');
    } else {
        assert(row.phase === 2 && !row.errors && row.restored && row.closed && row.freed && row.cleaned,
            'Winsock unhook and teardown witness failed');
    }
    return row;
}

function checkAsync(bytes) {
    const names = ['phase', 'errors', 'startup', 'task', 'completion', 'freed', 'cancel', 'select', 'disabled', 'closed'];
    const row = decodeRecords(bytes, 'WSA1', names);
    assert(!row.errors && row.startup === 0 && (Case.startsWith('AsyncSelect') || row.task),
        'Common async Winsock witness failed');
    const { phase, completion, freed, cancel, select, disabled, closed } = row;
    const valid = {
        Completion: phase === 2 && completion === 1 && freed && !cancel,
        Cancel: phase === 2 && !completion && freed && cancel === 1,
        TaskLoss: phase === 3 && !completion && !freed && !cancel,
        AsyncSelect: phase === 2 && completion === 1 && select && disabled && closed,
        AsyncSelectTaskLoss: phase === 3 && !completion && select && !disabled && !closed,
    };
    assert(valid[Case], 'Async Winsock case failed: ' + Case);
    return row;
}

function checkToolHelp(bytes) {
    const row = decodeRecords(bytes, 'THP1', ['version', 'winFlags', 'task', 'moduleBad', 'module', 'class', 'exit'], true);
    assert(!row.moduleBad && !row.class, 'ToolHelp size failure or ClassFirst disposition changed');
    if (Case === 'ToolHelpOriginal') {
        assert(row.version === 0x0a03 && (row.winFlags & 1) && !row.task && !row.module && row.exit === 1,
            'Original ToolHelp unavailable disposition changed');
    } else {
        assert(row.task === 1 && row.module === 1 && row.exit === 0, 'ToolHelp query contract mismatch');
    }
    return row;
}

const evidence = freshEvidence('BuildRoot', ['--build-root', path.resolve(BuildRoot)]);
const observer = fs.realpathSync(Observer);
const packageRoot = fs.realpathSync(PackageRoot);
const stem = toolHelp ? 'THPROBE' : synchronous ? 'WSKPROBE' : 'WSKASYNC';
const source = path.join(repo, 'test/integration/observation',
    toolHelp ? 'win16_toolhelp_probe.asm' : synchronous ? 'win16_winsock_probe.asm' : 'win16_winsock_async_probe.asm');
const probe = path.join(evidence, stem + '.EXE');
const exitFile = path.join(evidence, 'result.exit');
fs.writeFileSync(exitFile, '1\n', { flag: 'wx' });
try {
    requirePrivateDesktop(observer, path.join(evidence, 'environment.txt'));
    const assembled = await buildFixture(['x86', toolHelp ? 'win16-probes' : 'win16-controls'],
        { stdout: path.join(evidence, 'assemble.txt') });
    assert.equal(assembled.exit, 0, 'Win16 probe assembly failed');
    const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/win16', toolHelp || synchronous ? stem : Case);
    fs.copyFileSync(cache + '.EXE', probe, fs.constants.COPYFILE_EXCL);
    fs.copyFileSync(cache + '.lst', path.join(evidence, 'probe.lst'), fs.constants.COPYFILE_EXCL);
    const testFiles = [probe];
    let environment = process.env;
    if (toolHelp) {
        const dll = path.join(evidence, 'TOOLHELP.DLL');
        fs.copyFileSync(fs.realpathSync(ToolHelpImage ?? path.join(packageBinaryRoot(packageRoot), 'TOOLHELP.DLL')),
            dll, fs.constants.COPYFILE_EXCL);
        testFiles.push(dll);
        const built = await buildFixture(['x64', 'logon-environment'], { stdout: path.join(evidence, 'environment-build.log') });
        assert.equal(built.exit, 0, 'Environment reader build failed');
        environment = await logonEnvironmentVariables(path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe'),
            path.join(evidence, 'environment-process.json'));
    }
    await withPhysicalRuntimeStage(packageRoot, observer, async (stage, binary) => {
        const tests = path.join(stage, 'tests');
        const report = path.join(evidence, 'observer.txt');
        const witness = path.join(tests, toolHelp ? 'RESULT.BIN' : stem + '.BIN');
        const evidenceWitness = path.join(evidence, 'guest-report.bin');
        saveRuntimeManifest(stage, path.join(evidence, 'stage-manifest.json'));
        const runtimeNames = ['run16.exe', 'ntvdm.exe', 'WOW32.DLL', 'KRNL386.EXE', 'USER.EXE'];
        if (!toolHelp) runtimeNames.push('WINSOCK.DLL');
        writeJson(path.join(evidence, 'inputs.json'), [source, observer, ...testFiles,
            ...runtimeNames.map(name => path.join(binary, name))].map(file => ({ file, sha256: hashFile(file) })));
        const env = Object.fromEntries(Object.entries(environment).filter(([key]) => !/^(MVDM_OBSERVER_|PATH$|TEMP$|TMP$)/i.test(key)));
        Object.assign(env, { PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
            TEMP: stage, TMP: stage, ...ownedDesktop });
        const args = [path.join(binary, 'run16.exe'), tests, report, '--wait', path.join(tests, stem + '.EXE'),
            '--observation-timeout-ms', '40000'];
        try {
            const result = await runOwned(observer, args, { cwd: tests, env, timeout: 45000,
                stdout: path.join(evidence, 'observer.stdout'), stderr: path.join(evidence, 'observer.stderr') });
            writeJson(path.join(evidence, 'observer-process.json'), { ...result, args, case: Case });
            const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
            assert(result.exit === 0 && lines.includes('result=exited') && (!toolHelp || lines.includes('exit=0x00000000')),
                'Guest observer did not report normal completion');
            const bytes = fs.readFileSync(witness);
            const row = toolHelp ? checkToolHelp(bytes) : synchronous ? checkSynchronous(bytes) : checkAsync(bytes);
            writeJson(path.join(evidence, 'guest-report.json'), row);
        } finally {
            if (fs.existsSync(witness)) fs.copyFileSync(witness, evidenceWitness);
        }
    }, { testFiles, retireOwnedUsers: true });
    const witness = 'PASS real Win16 ' + Case + ' guest witness and isolated cleanup';
    fs.writeFileSync(path.join(evidence, 'result.txt'), witness + '\n');
    fs.writeFileSync(exitFile, '0\n');
    console.log(witness);
} catch (error) {
    fs.writeFileSync(path.join(evidence, 'failure.txt'), String(error.stack ?? error) + '\n');
    throw error;
}
