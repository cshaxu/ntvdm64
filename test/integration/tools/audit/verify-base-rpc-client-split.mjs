import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import { graphSources, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

// Audit explicit link inputs, not build prerequisites or optimizer promises.
const [frontend, launcher] = process.argv.slice(2);
if (!frontend || !launcher) throw Error('Pass native frontend and launcher build roots');
const forbidden = /\/nthook-dll\/|\/base_rpc_client_launch\.c$|\/ntvwm-exe\/native_process\.c$/;
function checkFrontend(selected, map) {
  assert(selected.some(s => s.endsWith('/base_rpc_client_core.c')), 'Frontend missing core');
  assert(!selected.some(s => forbidden.test(s)), 'Frontend links execution/style provider');
  assert(!/OpenNtBaseClient(?:SetWindowStyle|WowStyle|DosWindowStyle|SeparateWowStyle)\b|\bNtvdmBaseClientCallServer\b/.test(map),
    'Frontend map contains launch/style symbol');
  assert(!/OpenNtBase(?:WriteCheckStyle|ReadCheckStyle|WriteGetStyle|ReadGetStyle)\b/.test(map),
    'Frontend map contains launch-style codec');
}
const frontendSources = graphSources(readGraph(frontend), 'ntcon.exe');
const frontendMap = fs.readFileSync(path.join(frontend, 'ntcon.exe.map'), 'utf8');
checkFrontend(frontendSources, frontendMap);
for (const leak of ['base_rpc_client_launch.c', '../nthook-dll/installer.cpp', 'ntvwm-exe/native_process.c']) {
  assert.throws(() => checkFrontend([...frontendSources, 'O:/repo/src/' + leak.replace(/^\.\.\//, '')], frontendMap));
}
assert.throws(() => checkFrontend(frontendSources, frontendMap + '\n NtvdmBaseClientCallServer '));
assert.throws(() => checkFrontend(frontendSources, frontendMap + '\n OpenNtBaseReadGetStyle '));
const launcherSources = graphSources(readGraph(launcher), 'run16.exe');
for (const file of ['base_rpc_client_core.c', 'base_rpc_client_launch.c', 'base_dispatch.c'])
  assert(launcherSources.some(s => s.endsWith('/' + file)), `Launcher missing ${file}`);
const launcherMap = fs.readFileSync(path.join(launcher, 'run16.exe.map'), 'utf8');
assert(/\b_?NtvdmBaseClientCallServer(?:@16)?\s+[^\r\n]*\bbase_dispatch\.obj\b/.test(launcherMap),
  'Launcher BASE entry must resolve to the compat dispatcher');
for (const file of ['src/common/base_srv/base_rpc_client_core.c',
  'src/common/base_srv/base_rpc_client_launch.c',
  'tools/build/native-family/frontend.cmake', 'tools/build/native-family/launcher.cmake']) {
  assert(!fs.readFileSync(file, 'utf8').includes('OPENNT_BASE_RPC_FRONTEND_ONLY'), `Conditional remains: ${file}`);
}
console.log(JSON.stringify({result:'PASS', frontendSources:frontendSources.length,
  launcherSources:launcherSources.length, negativeControls:5,
  scope:'Explicit graph and final map ownership; not runtime propagation or security clearance'}, null, 2));
