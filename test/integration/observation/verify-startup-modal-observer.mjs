import { privateDesktop } from '../../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, runOwned } from '../../support/fixture-process.mjs';

const { Observer, Fixture, Report } = fixtureOptions(['Observer', 'Fixture', 'Report']);
const observer = fs.realpathSync(Observer), fixture = fs.realpathSync(Fixture);
const report = buildOwnedPath(Report);
assert(!fs.existsSync(report) && !fs.existsSync(report + '.timeout-live.txt'), 'Existing modal evidence');
const result = await runOwned(observer, [fixture, path.dirname(fixture), report, '--observation-timeout-ms', '10000'], {
    env: { ...process.env, ...privateDesktop }, timeout: 30000,
    stdout: report + '.stdout.txt', stderr: report + '.stderr.txt'
});
assert.equal(result.exit, 0, 'Observer failed');
const text = fs.readFileSync(report, 'utf8');
assert.match(text, /^result=timeout\r?$/m, 'Expected an intentional modal timeout');
const pid = text.match(/^pid=(\d+)\r?$/m)?.[1];
assert(pid, 'Missing fixture PID');
const live = fs.readFileSync(report + '.timeout-live.txt', 'utf8');
assert.match(live, /^windows-desktop=NTVDMConsoleTest-\d+\r?$/m);
assert.match(live, new RegExp('^window pid=' + pid + ' visible=1 class=#32770 title=NTVDM-STARTUP-MODAL-WITNESS\\r?$', 'm'));
console.log('PASS private-desktop modal caption and PID captured before watchdog termination');
