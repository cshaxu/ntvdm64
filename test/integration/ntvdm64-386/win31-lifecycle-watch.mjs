import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, runOwned, writeJson } from '../../observation/fixture-process.mjs';
import { findPackageProcess, pinTestProcess, stopTestPackageProcess } from '../../observation/pinned-test-process.mjs';
import { runtimePackageUsers } from '../../observation/runtime-package.mjs';

export function watchWin31Lifecycle({ observer, install, application, bindPair, action }) {
    assert(['serviceLoss', 'workerClose', 'consoleClose'].includes(action), 'Invalid lifecycle case');
    const markers = ['A', 'B'].map(role => path.join(install, 'PATCH', 'HOLD-' + role + '.txt'));
    let scope, witness, passed = false;
    const pins = [];

    return {
        consoleClose: action === 'consoleClose',
        get interruption() { return passed ? action : undefined; },
        async beforeLaunch(context) {
            scope = context;
            for (const marker of markers) assert(!fs.existsSync(marker), 'Stale lifecycle marker: ' + marker);
            // Keep the held children within the independently owned package scope.
            // The observations below require natural exits before that scope is retired.
            const directory = path.join(scope.stage, 'tests', 'OBS');
            assert(!fs.existsSync(directory), 'Lifecycle fixture directory already exists');
            fs.mkdirSync(directory, { recursive: true });
            witness = path.join(directory, 'P.EXE');
            fs.copyFileSync(application, witness, fs.constants.COPYFILE_EXCL);
            assert.equal(hashFile(witness), hashFile(application), 'Staged lifecycle fixture differs');
            await bindPair(witness);
        },
        async sample() {
            if (passed || !markers.every(marker => fs.existsSync(marker))) return;
            const { stage, binary, out, monitor, timeout, caseName } = scope;
            const log = name => path.join(out, name);
            const targets = markers.map(marker => fs.readFileSync(marker, 'utf8').trim());
            assert(targets.every(id => /^[1-9][0-9]*$/.test(id)) && new Set(targets).size === 2,
                'Invalid native command readiness markers');
            const owned = runtimePackageUsers(observer, stage).split(/\r?\n/).filter(Boolean).map(line => {
                const [pid, image] = line.split('\t');
                return { pid: Number(pid), image };
            });
            const staged = owned.filter(row => path.dirname(row.image).toLowerCase() === binary.toLowerCase());
            const service = findPackageProcess(staged, binary, 'ntsrv.exe');
            const worker = findPackageProcess(staged, binary, 'ntvdm.exe');
            assert(staged.some(row => path.basename(row.image).toLowerCase() === 'ntvwm.exe'),
                'Missing isolated native VDM worker');
            for (const target of targets) {
                const row = owned.find(item => item.pid === Number(target));
                assert(row && row.image.toLowerCase() === witness.toLowerCase(), 'Native readiness identity mismatch');
            }
            const identities = [...staged, ...targets.map(pid => ({ pid: Number(pid), image: witness }))];
            for (const row of identities) {
                pins.push(await pinTestProcess(observer, row.pid, row.image, log('lifecycle-pin-' + row.pid + '.txt'),
                    { watchMs: timeout + 15000 }));
            }
            assert(pins.every(pin => pin.alive()), 'A lifecycle participant exited before the requested action');
            const broker = pins.find(pin => pin.pid === service.pid);
            if (action === 'serviceLoss') {
                const result = await stopTestPackageProcess(observer, stage, 'broker', broker, log('service-stop.txt'));
                assert.equal(result.exit, 0, 'Owned service interruption failed');
            } else {
                const target = action === 'consoleClose' ? findPackageProcess(staged, binary, 'ntcon.exe') : worker;
                const args = action === 'consoleClose' ? ['--close-node', '1', String(target.pid)] : ['--terminate', String(target.pid)];
                const result = await runOwned(monitor, args, { stdout: log('worker-close.stdout'),
                    stderr: log('worker-close.stderr'), timeout: 18000 });
                assert.equal(result.exit, 0, 'Worker close RPC failed');
                assert(broker.alive(), 'Service died before management acknowledgement');
            }
            const exited = await Promise.all(pins.map(async pin => ({ pid: pin.pid, exit: await pin.exit() })));
            writeJson(log(caseName + '.service-loss.json'), {
                beforeScopeCleanup: true, service: service.pid, managedWorkerClose: action === 'workerClose',
                consoleClose: action === 'consoleClose', exited
            });
            passed = true;
        },
        verify() { assert(passed, 'The requested lifecycle interruption was not observed'); },
        async close() {
            try {
                if (!scope || !witness || passed) return;
                for (const line of runtimePackageUsers(observer, scope.stage).split(/\r?\n/).filter(Boolean)) {
                    const [pid, image] = line.split('\t');
                    if (image.toLowerCase() !== witness.toLowerCase()) continue;
                    const pin = pins.find(item => item.pid === Number(pid)) ??
                        await pinTestProcess(observer, pid, witness, path.join(scope.out, 'cleanup-pin-' + pid + '.txt'));
                    if (!pins.includes(pin)) pins.push(pin);
                    const result = await stopTestPackageProcess(observer, scope.stage, 'observation-child', pin,
                        path.join(scope.out, 'cleanup-stop-' + pid + '.txt'));
                    assert(result.exit === 0 || !pin.alive(), 'Held native test fixture survived failure cleanup');
                }
            } finally {
                await Promise.all(pins.map(pin => pin.close()));
            }
        }
    };
}
