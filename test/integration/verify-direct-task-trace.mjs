import assert from 'node:assert/strict';
import { capturedTool, spawnSync, privateDesktop } from '../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { withTestInputEvent } from './observation/test-input-event.mjs';

const { PackageRoot, ProcessPackageRoot, Observer, MonitorRpc, LogRoot, Case = 'DOS' } =
    fixtureOptions(['PackageRoot', 'Observer', 'MonitorRpc', 'LogRoot'], ['ProcessPackageRoot', 'Case']);
const definitions = { DOS: 0, NestedDOS: 0, Native: 3, Native32: 2 };
const selected = Case === 'All' ? Object.keys(definitions) : Case.split(',');
assert(selected.every(name => Object.hasOwn(definitions, name)), 'Unknown DIRECT trace case');
const out = freshEvidence('LogRoot', ['--log-root', path.resolve(repo, LogRoot)]);
const observer = fs.realpathSync(Observer);
const monitor = fs.realpathSync(MonitorRpc);
requirePrivateDesktop(observer, path.join(out, 'environment.txt'));
const results = [];
const errors = [];
for (const name of selected) {
    const log = path.join(out, name);
    fs.mkdirSync(log);
    try {
        results.push(await verify(name, log));
        console.log('PASS DIRECT trace: ' + name);
    } catch (error) {
        errors.push(error);
        const evidence = path.join(log, 'case-result.json');
        results.push({ name, ...(fs.existsSync(evidence) ? JSON.parse(fs.readFileSync(evidence, 'utf8')) : {}),
            passed: false, error: error.message });
    }
}
writeJson(path.join(out, 'result.json'), results);
if (errors.length) throw new AggregateError(errors, 'DIRECT trace verification failed');

async function verify(name, log) {
    return withPhysicalRuntimeStage(ProcessPackageRoot ?? PackageRoot, observer, async (root, bin) => {
        saveRuntimeManifest(root, path.join(log, 'runtime-manifest.json'));
        return withTestInputEvent(observer, gate => observe(name, root, bin, log, gate));
    }, { testFiles: [monitor], testBesideBinary: true, replaceTestFiles: true, retireOwnedUsers: true });
}

function query(probe, args, log) {
    const result = spawnSync(probe, [...args, '--id=' + process.pid], { ...capturedTool, encoding: 'utf8', timeout: 8000 });
    if (result.error) throw result.error;
    fs.writeFileSync(path.join(log, 'snapshot.err'), result.stderr);
    return result.status === 0 ? JSON.parse(result.stdout) : null;
}

async function observe(name, root, bin, log, gate) {
    const kind = definitions[name];
    const native = kind !== 0;
    const probe = path.join(bin, path.basename(monitor));
    const host32 = path.join(process.env.SystemRoot, 'SysWOW64', 'cmd.exe');
    const host64 = path.join(process.env.SystemRoot, 'System32', 'cmd.exe');
    const command = native ? 'echo DIRECT-TRACE-WITNESS\rexit /b 37\r' : 'echo DIRECT-TRACE-WITNESS\rver\rexit\r';
    const target = native ? [kind === 2 ? host32 : host64, '/d', '/k'] : [path.join(bin, 'COMMAND.COM')];
    if (name === 'NestedDOS') target.push('/c', 'system32\\COMMAND.COM');
    const report = path.join(log, 'observer.txt');
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !/^(?:MVDM_OBSERVER_|PATH$)/i.test(key)));
    Object.assign(env, { PATH: bin + ';' + path.dirname(host64), ...privateDesktop,
        MVDM_OBSERVER_SHORT_HISTORY: '1', MVDM_OBSERVER_INPUT_GATE: gate.name });
    env.MVDM_OBSERVER_MILESTONE_INPUT = '1';
    const control = new AbortController();
    let stopped = false;
    const running = runOwned(observer, [path.join(bin, 'run16.exe'), root, report, ...target,
        '--observation-timeout-ms', '20000', '--observe-console-input-text', command,
        ...(native ? ['--observe-console-line-delay-ms', '1500'] : [])], {
        cwd: root, env, signal: control.signal, timeout: 45000,
        stdout: path.join(log, 'observer.stdout'), stderr: path.join(log, 'observer.stderr')
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { stopped = true; });
    try {
        const deadline = Date.now() + 12000;
        let worker, tree, targetRow;
        const snapshot = report + '.pre-input-console.txt.console.txt';
        do {
            if (!fs.existsSync(snapshot) && !stopped) {
                await delay(50);
                continue;
            }
            tree = query(probe, ['--tree-json'], log);
            const candidates = tree?.filter(row => row.category === 2 && row.kind === kind && row.stack === 1);
            // A native request contributes to stack depth before its process
            // is bound. The native task row and DIRECT trace share that binding.
            if (native && candidates?.length === 1)
                targetRow = tree.find(row => row.category === 5 && row.kind === kind &&
                    row.pid > 0 && row.image === candidates[0].image);
            if (candidates?.length === 1 && (!native || targetRow)) {
                worker = candidates[0];
                break;
            }
            if (stopped) break;
            await delay(50);
        } while (Date.now() < deadline);
        if (!worker) {
            writeJson(path.join(log, 'unmet-tree.json'), tree ?? []);
            for (const row of (tree ?? []).filter(row => row.category === 2)) {
                writeJson(path.join(log, 'unmet-trace-' + row.pid + '.json'), query(probe, ['--trace-json', String(row.pid)], log));
            }
            await gate.release();
            await running;
            throw new Error('Expected DIRECT stack was never reached');
        }
        const trace = query(probe, ['--trace-json', String(worker.pid)], log);
        writeJson(path.join(log, 'trace.json'), trace);
        const nodes = trace?.nodes.filter(row => row.relation === 1) ?? [];
        assert.equal(nodes.length, 1, 'DIRECT trace length differs from its authority stack');
        const [node] = nodes;
        assert(node.node && node.source === 1 && node.kind === kind && node.image,
            'Missing or misclassified DIRECT source');
        assert(!node.parent, 'The only DIRECT node must be a root');
        if (native) assert.equal(node.pid, targetRow.pid, 'DIRECT trace refers to a different process');
        else assert.match(node.image, /(?:^|\\)command\.com$/i);
        const after = query(probe, ['--tree-json'], log);
        const same = after?.filter(row => row.key === worker.key);
        assert(same?.length === 1 && same[0].stack === 1 && same[0].state === worker.state, 'Read-only query changed stack/state');

        await gate.release();
        const { receipt, error } = await running;
        if (error) throw error;
        const record = fs.readFileSync(report, 'utf8').split(/\r?\n/);
        const screen = fs.readFileSync(report + '.console.txt', 'utf8');
        const summary = { name, kind, records: nodes.length, queryReadOnly: true,
            inputDelivered: record.includes('scripted-console-input=delivered'), exited: record.includes('result=exited'),
            expectedExit: native ? '0x00000025' : '0x00000000', actualExit: record.find(line => line.startsWith('exit='))?.slice(5),
            witness: /^\[\d+\] DIRECT-TRACE-WITNESS\s*$/m.test(screen), monitorSha256: hashFile(probe) };
        writeJson(path.join(log, 'case-result.json'), summary);
        assert(receipt.exit === 0 && summary.exited && summary.inputDelivered, 'Missing actual target completion or injected input');
        assert(summary.witness && summary.actualExit === summary.expectedExit, 'Missing witness or wrong target exit');
        return { ...summary, passed: true };
    } finally {
        if (!stopped) control.abort();
        await running;
    }
}
