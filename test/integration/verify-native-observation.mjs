import { privateDesktop, observerJob } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { prepareTestMedia, testMedia } from '../support/test-media.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { captureNtmonLiveView } from './observation/capture-ntmon-live-view.mjs';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../support/fixture-process.mjs';
import { pinTestProcess, stopTestPackageProcess } from './observation/pinned-test-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';
import { signalTestEvent, waitTestEvent, withTestEventGroup } from './observation/test-input-event.mjs';

let captureWow = false;
const named = [];
const args = process.argv.slice(2);
for (let index = 0; index < args.length; ++index) {
    if (/^--?capture-?wow$/i.test(args[index])) {
        assert(!captureWow, 'Duplicate CaptureWow switch');
        captureWow = true;
    } else named.push(args[index], args[++index]);
}
const input = fixtureOptions(['RuntimeRoot', 'Observer', 'MonitorRpc', 'Probe', 'LogRoot'], ['MonitorUi', 'Case'], named);
const cases = ['ChildFirst', 'RootFirst', 'ForcedChild', 'ShortChild', 'SuspendedChild', 'Concurrent', 'CmdNested', 'ReportDenied', 'ReportSlow'];
const selected = cases.find(name => name.toLowerCase() === (input.Case ?? cases[0]).toLowerCase());
assert(selected, 'Unknown native observation case');
const observer = fs.realpathSync(input.Observer);
const client = fs.realpathSync(input.MonitorRpc);
const probe = fs.realpathSync(input.Probe);
const ui = input.MonitorUi && fs.realpathSync(input.MonitorUi);
const evidence = freshEvidence('LogRoot', ['--log-root', input.LogRoot]);
const out = name => path.join(evidence, name);
const read = file => fs.readFileSync(file, 'utf8');
const suffixes = ['ready', 'root', 'child', 'root-host', 'root-done', 'root-resume'];
requirePrivateDesktop(observer, out('environment.txt'));

function until(promise, milliseconds, message) {
    const timer = new AbortController();
    return Promise.race([promise, delay(milliseconds, null, { signal: timer.signal }).then(() => { throw new Error(message); })])
        .finally(() => timer.abort());
}
async function poll(check, milliseconds, message) {
    const deadline = Date.now() + milliseconds;
    do {
        const result = await check();
        if (result) return result;
        await delay(20);
    } while (Date.now() < deadline);
    throw new Error(message);
}
const fixtures = [client, ...(ui ? [ui] : [])];

await withPhysicalRuntimeStage(input.RuntimeRoot, observer, (stage, binary) => withTestEventGroup(observer, suffixes, async group => {
    const parent = path.join(stage, 'tests');
    fs.mkdirSync(parent, { recursive: true });
    assert.equal(fs.realpathSync(parent).toLowerCase(), parent.toLowerCase(), 'Linked native fixture directory');
    const fixture = path.join(parent, 'OBS');
    const image = path.join(fixture, 'P.EXE');
    const journal = path.join(fixture, 'J.TXT');
    fs.mkdirSync(fixture);
    fs.copyFileSync(probe, image, fs.constants.COPYFILE_EXCL);
    saveRuntimeManifest(stage, out('stage-manifest.json'));
    const monitor = path.join(binary, path.basename(client));
    const report = out('observer.txt');
    const signals = suffix => signalTestEvent(observer, group, suffix);
    const signaled = (suffix, timeout = 0) => waitTestEvent(observer, group, suffix, timeout);
    const hostModes = { ShortChild: 'host-fast', SuspendedChild: 'host-suspended', Concurrent: 'host-concurrent', CmdNested: 'host-cmd' };
    const env = Object.fromEntries(Object.entries(process.env).filter(([name]) => !/^MVDM_OBSERVER_/i.test(name)));
    Object.assign(env, privateDesktop);
    const control = new AbortController();
    let finished = false;
    const observed = runOwned(observer, [image, stage, report, hostModes[selected] ?? 'host', group + '-ready',
        group + '-root', group + '-child', journal, '--observation-timeout-ms', '20000'], {
        cwd: stage, env: { ...env, ...observerJob }, stdout: out('observer.log'), stderr: out('observer.err'),
        signal: control.signal, timeout: 30000
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { finished = true; });
    let pinnedChild;
    let sequence = 0;
    const lines = () => fs.existsSync(journal) ? read(journal).split(/\r?\n/) : [];
    const identities = () => lines().flatMap(line => {
        const witness = /^(ROOT|CHILD|CREATED) (\d+) width=(32|64) hook=1$/.exec(line);
        return witness ? [{ tag: witness[1], pid: Number(witness[2]) }] : [];
    });
    const nodesFor = (trace, relation) => trace.nodes.filter(node => node.relation === relation);

    async function rpc(arguments_, label) {
        const file = out(label + '-' + (++sequence) + '.json');
        const result = await runOwned(monitor, arguments_, {
            cwd: stage, stdout: file, stderr: file + '.err', timeout: 8000
        });
        assert.equal(result.exit, 0, 'Actual management RPC failed: ' + label);
        return JSON.parse(read(file));
    }
    async function complete() {
        signals('root-host');
        const { receipt, error } = await until(observed, 5000, 'Harness host did not return');
        if (error) throw error;
        assert.equal(receipt.exit, 0);
        const record = read(report);
        assert.match(record, /^result=exited\r?$/m);
        assert.match(record, /^exit=0x00000025\r?$/mi, 'Actual Direct result changed');
    }
    function releaseRoot() {
        signals('root');
        assert(signaled('root-done', 5000), 'Direct root did not return');
    }

    try {
        assert(signaled('ready', 10000), 'Actual controlled child did not enter');
        const { root, child } = await poll(() => {
            const rows = identities();
            const root = rows.find(row => row.tag === 'ROOT');
            const child = rows.find(row => row.tag !== 'ROOT');
            return root && child && { root: root.pid, child: child.pid };
        }, 3000, 'Both native hook installation identities must be observed');
        const tree = await rpc(['--tree-json'], 'tree');
        const workers = tree.filter(row => row.category === 2 && [2, 3].includes(row.kind));
        assert(workers.length === 1 && workers[0].stack === 1, 'Observed children changed the Direct stack');
        const worker = workers[0];
        const trace = label => rpc(['--trace-json', String(worker.pid)], label);

        if (selected === 'Concurrent') {
            const children = await poll(() => {
                const pids = identities().filter(row => row.tag === 'CHILD').map(row => row.pid);
                return pids.length === 16 && pids;
            }, 5000, 'Sixteen actual hooked child entries were not observed');
            assert.equal(new Set(children).size, 16);
            const live = await poll(async () => {
                const view = await trace('concurrent');
                const peers = nodesFor(view, 2);
                return peers.length === 16 && peers.every(node => node.state === 1) && view;
            }, 3000, 'Concurrent CREATE facts missing or duplicated');
            const [rootNode] = nodesFor(live, 1);
            assert(nodesFor(live, 1).length === 1 && rootNode.pid === root);
            const peers = nodesFor(live, 2);
            assert(peers.every(node => children.includes(node.pid) && node.parent === rootNode.node));
            assert.equal(new Set(peers.map(node => node.node)).size, 16);
            assert.equal(new Set(peers.map(node => node.pid)).size, 16);
            assert(!signaled('root-done'), 'Child facts completed the Direct request early');
            signals('child');
            await poll(async () => !nodesFor(await trace('concurrent-ended'), 2).length,
                5000, 'Completed concurrent observations remain visible');
            releaseRoot();
            await complete();
            writeJson(out('result.json'), { passed: true, case: selected, worker: worker.pid, root, children, directExit: 37 });
            console.log('PASS 16 real concurrent native children and Direct37');
            return;
        }

        const created = await trace('created');
        if (captureWow) {
            prepareTestMedia(['WIN31'], evidence);
            const target = path.join(testMedia('WIN31'), 'WINMINE.EXE');
            const wow = out('wow-startup.txt');
            const result = await runOwned(observer, [path.join(binary, 'run16.exe'), stage, wow, target,
                '--observation-timeout-ms', '10000'], { cwd: stage, env, stdout: wow + '.stdout', stderr: wow + '.err', timeout: 15000 });
            assert.equal(result.exit, 0);
            assert.match(read(wow), /^exit=0x00000000\r?$/m, 'Companion Win16 startup failed');
            const rows = await rpc(['--tree-json'], 'wow');
            assert(rows.some(row => row.category === 2 && row.kind === 1) && rows.some(row => row.category === 3 && row.kind === 1),
                'Companion WOW task projection missing');
        }
        if (ui) await captureNtmonLiveView({ Probe: path.join(binary, path.basename(ui)), Observer: observer,
            WorkerId: worker.pid, OutputRoot: evidence });

        if (selected === 'ReportDenied' || selected === 'ReportSlow') {
            const direct = nodesFor(created, 1).filter(node => node.pid === root);
            assert(direct.length === 1 && (created.coverage & 1), 'Expected Direct root and explicit trace coverage');
            const childFacts = created.nodes.filter(node => node.pid === child);
            const timings = lines().flatMap(line => {
                const timing = /^CREATEMS (\d+) /.exec(line);
                return timing ? [Number(timing[1])] : [];
            });
            assert.equal(timings.length, 1, 'Missing actual native creation timing');
            const delayed = selected === 'ReportSlow';
            if (delayed) {
                // T448 S3 P16 removed blanket RPC deadlines. The authored slow
                // package delays publication for 2000 ms, and it still completes.
                assert(timings[0] >= 1900, 'The matching 2000 ms publication delay was not observed');
                assert(childFacts.length === 1 && childFacts[0].relation === 2 && childFacts[0].source === 2 &&
                    childFacts[0].parent === direct[0].node && childFacts[0].state === 1, 'Missing actual child after delayed publication');
            } else assert.equal(childFacts.length, 0, 'Expected a publication gap for this child; use the denial package');
            pinnedChild = await pinTestProcess(observer, child, image, out('child-handle.txt'));
            signals('child');
            assert.equal(await until(pinnedChild.exit(), 5000, 'Child did not return'), 23);
            assert(!signaled('root-done'), 'Report publication fault completed Direct early');
            releaseRoot();
            await complete();
            writeJson(out('result.json'), { passed: true, case: selected, worker: worker.pid, root, child, creationMs: timings[0],
                childExit: 23, directExit: 37, observationGap: !delayed });
            console.log('PASS actual ' + selected + ' preserves child23 and Direct37');
            return;
        }

        const nested = selected === 'CmdNested';
        const roots = nodesFor(created, nested ? 2 : 1).filter(node => node.pid === root);
        const children = nodesFor(created, 2).filter(node => node.pid === child);
        assert.equal(roots.length, 1, 'Missing exact Direct or nested root');
        if (nested) {
            const cmds = relation => nodesFor(created, relation).filter(node => /\\cmd\.exe$/i.test(node.image));
            const outer = cmds(1);
            const inner = cmds(2);
            assert(outer.length === 1 && inner.length === 1 && created.nodes.length === 4 &&
                inner[0].parent === outer[0].node && roots[0].parent === inner[0].node, 'Actual CMD/CMD/probe chain differs');
        }
        if (selected === 'ShortChild') {
            assert(children.length === 0 && /^CHILDRESULT 23 /m.test(read(journal)), 'Short child receipt missing or retained as history');
        } else {
            assert(children.length === 1 && children[0].node && children[0].parent === roots[0].node &&
                children[0].source === 2 && children[0].state === 1, 'Real child CREATE/parent/source missing');
            assert.equal(children[0].image.toLowerCase(), image.toLowerCase(), 'Child image differs');
            pinnedChild = await pinTestProcess(observer, child, image, out('child-handle.txt'));
        }
        if (selected === 'SuspendedChild') {
            assert((children[0].flags & 4) && !lines().some(line => /^CHILD /.test(line)), 'Suspended child entered before caller resume');
            signals('root-resume');
        }
        if (selected === 'RootFirst') {
            releaseRoot();
            assert(/^DIRECTRESULT 37 /m.test(read(journal)) && pinnedChild.alive(), 'Direct37 did not precede child exit');
        }
        if (selected === 'ForcedChild') {
            const stopped = await stopTestPackageProcess(observer, stage, 'observation-child', pinnedChild, out('stop-child.txt'));
            assert.equal(stopped.exit, 0, 'Exact pinned native child did not stop');
        } else signals('child');
        const exit = pinnedChild ? await until(pinnedChild.exit(), 5000, 'Controlled child did not exit') : 23;
        assert.equal(exit, selected === 'ForcedChild' ? 1223 : 23);
        await poll(async () => !(await trace('finished')).nodes.some(node => node.pid === child), 3000, 'Ended child observation retained');
        if (selected !== 'RootFirst') {
            assert(!signaled('root-done'), 'Observed exit completed Direct root');
            releaseRoot();
        }
        await complete();
        writeJson(out('result.json'), { passed: true, case: selected, worker: worker.pid, root, child,
            childExit: exit, directExit: 37, captureWow, captureMonitor: !!ui });
        console.log('PASS actual ' + selected + ' CREATE/EXIT, authenticated parent and Direct37');
    } finally {
        for (const suffix of ['root-resume', 'root', 'child', 'root-host']) signals(suffix);
        if (!finished) {
            try { await until(observed, 3000, 'Owned host still running'); }
            catch { control.abort(); }
        }
        await observed;
        if (pinnedChild) await pinnedChild.close();
        if (fs.existsSync(journal)) fs.copyFileSync(journal, out('native-journal.txt'));
    }
}), { testFiles: fixtures, testBesideBinary: true, replaceTestFiles: true, retireOwnedUsers: true });
