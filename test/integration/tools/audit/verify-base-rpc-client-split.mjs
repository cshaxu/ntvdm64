import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import { graphSources, readGraph } from '../../../../tools/audit/native-source-graph.mjs';

// Audit explicit link inputs, not build prerequisites or optimizer promises.
const [frontend, launcher] = process.argv.slice(2);
if (!frontend || !launcher) throw Error('Pass native frontend and launcher build roots');
const dispatcher = '/src/compat/base/launch_dispatch.c';
const forbidden = /\/nthook-dll\/|\/base_rpc_client_launch\.c$|\/ntvwm-exe\/native_process\.c$/;
function checkFrontend(selected, map) {
  assert(selected.some(s => s.endsWith('/base_rpc_client_core.c')), 'Frontend missing core');
  assert(!selected.some(s => forbidden.test(s) || s.endsWith(dispatcher)), 'Frontend links execution/style provider');
  assert(!/OpenNtBaseClient(?:SetWindowStyle|WowStyle|DosWindowStyle|SeparateWowStyle)\b|\b(?:ntvdm|compat)_base_client\b/.test(map),
    'Frontend map contains launch/style symbol');
  assert(!/OpenNtBase(?:WriteCheckStyle|ReadCheckStyle|WriteGetStyle|ReadGetStyle)\b/.test(map),
    'Frontend map contains launch-style codec');
}
const frontendSources = graphSources(readGraph(frontend), 'ntcon.exe');
const frontendMap = fs.readFileSync(path.join(frontend, 'ntcon.exe.map'), 'utf8');
checkFrontend(frontendSources, frontendMap);
for (const leak of ['base_rpc_client_launch.c', '../nthook-dll/installer.cpp', 'ntvwm-exe/native_process.c', 'compat/base/launch_dispatch.c']) {
  assert.throws(() => checkFrontend([...frontendSources, 'O:/repo/src/' + leak.replace(/^\.\.\//, '')], frontendMap));
}
assert.throws(() => checkFrontend(frontendSources, frontendMap + '\n compat_base_client '));
assert.throws(() => checkFrontend(frontendSources, frontendMap + '\n OpenNtBaseReadGetStyle '));
const launcherSources = graphSources(readGraph(launcher), 'run16.exe');
for (const file of ['base_rpc_client_core.c', 'base_rpc_client_launch.c'])
  assert(launcherSources.some(s => s.endsWith('/' + file)), `Launcher missing ${file}`);
const launcherMap = fs.readFileSync(path.join(launcher, 'run16.exe.map'), 'utf8');
function checkDispatcher(sources, map) {
  assert(sources.some(s => s.endsWith(dispatcher)), 'Launcher missing compat launch_dispatch.c');
  // The map also lists unwind and chain records for this symbol.
  const entry = map.split(/\r?\n/).find(line =>
    /^\s*[\da-fA-F]+:[\da-fA-F]+\s+_?compat_base_client\s/.test(line));
  assert(entry && /[:\s]base_dispatch\.obj\s*$/.test(entry),
    'Launcher BASE entry must resolve to the compat dispatcher');
}
checkDispatcher(launcherSources, launcherMap);
assert.throws(() => checkDispatcher(launcherSources.filter(s => !s.endsWith(dispatcher)), launcherMap),
  /Launcher missing compat/);
const wrongMap = ' 0001:00000010 compat_base_client 00000010 f wrong.obj\n' +
  ' 0002:00000020 $unwind$compat_base_client 00000020 base_dispatch.obj';
assert.throws(() => checkDispatcher(launcherSources, wrongMap), /Launcher BASE entry/);
for (const file of ['src/common/base-srv/base_rpc_client_core.c',
  'src/common/base-srv/base_rpc_client_launch.c',
  'tools/build/native-family/base-srv.cmake', 'tools/build/native-family/frontend.cmake', 'tools/build/native-family/launcher.cmake']) {
  assert(!fs.readFileSync(file, 'utf8').includes('OPENNT_BASE_RPC_FRONTEND_ONLY'), `Conditional remains: ${file}`);
}
console.log(JSON.stringify({result:'PASS', frontendSources:frontendSources.length,
  launcherSources:launcherSources.length, negativeControls:8,
  scope:'Explicit graph and final map ownership; not runtime propagation or security clearance'}, null, 2));
