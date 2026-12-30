import { privateDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { buildOwnedPath, fixtureOptions, runOwned } from '../../support/fixture-process.mjs';

export async function captureNtmonLiveView({ Probe, Observer, WorkerId, OutputRoot }) {
    const root = fs.realpathSync(OutputRoot);
    assert.equal(buildOwnedPath(OutputRoot).toLowerCase(), root.toLowerCase(), 'Capture output must be build-owned');
    assert(Number.isInteger(WorkerId) && WorkerId > 0 && WorkerId <= 0xffffffff, 'Expected valid worker PID');
    const probe = fs.realpathSync(Probe);
    const observer = fs.realpathSync(Observer);
    const report = path.join(root, 'ntmon-render.txt');
    assert(!fs.existsSync(report), 'Capture report already exists: ' + report);
    const result = await runOwned(observer, [probe, path.dirname(probe), report, String(WorkerId),
        '--observation-timeout-ms', '10000'], { cwd: path.dirname(probe), timeout: 15000,
        env: { ...process.env, ...privateDesktop } });
    const status = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    const output = fs.readFileSync(report + '.console.txt', 'utf8');
    assert(result.exit === 0 && status.includes('result=exited') && status.includes('exit=0x00000000') &&
        output.includes('PASS live NTSRV'), 'Live NTMON rendering failed');
    for (const view of ['main', 'modal']) assert(output.includes('view=' + view + ' pixels=800x500'));
    console.log('PASS actual NTMON Console cell and color captures');
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    const options = fixtureOptions(['Probe', 'Observer', 'WorkerId', 'OutputRoot']);
    await captureNtmonLiveView({ ...options, WorkerId: Number(options.WorkerId) });
}
