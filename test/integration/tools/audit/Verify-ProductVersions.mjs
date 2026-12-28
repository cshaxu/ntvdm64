import { checkedPath } from '../../../support/output-path.mjs';
// Verify the prepared version-compatibility cases against the test package.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {capturedTool, spawn, spawnSync} from '../../../support/integration-process.mjs';
import { parseArgs } from 'node:util';
const { values } = parseArgs({ options: {
    'build-root': { type: 'string' }, 'log-root': { type: 'string' }, runtime: { type: 'string' }
} });
const build = path.resolve(values['build-root'] ?? (process.env.NTVDM_VERSION_TEST_BUILD || path.join(process.env.NTVDM_TEMP,'current/version-negative')));
const logs = path.resolve(values['log-root'] ?? (process.env.NTVDM_VERSION_TEST_LOGS || path.join(build, 'logs')));
const configuredRuntime = values.runtime ?? process.env.NTVDM_VERSION_TEST_RUNTIME;
assert(configuredRuntime, 'Specify --runtime for the deployed test package');
const runtime = path.resolve(configuredRuntime);
const excluded = new Set(['NTVDM_VERSION_TEST_BUILD', 'NTVDM_VERSION_TEST_LOGS', 'NTVDM_VERSION_TEST_RUNTIME']);
const childEnv = Object.fromEntries(Object.entries(process.env).filter(([name]) => !excluded.has(name.toUpperCase())));
const runtimeBinary=fs.existsSync(path.join(runtime,'system32','run16.exe'))?path.join(runtime,'system32'):runtime;
checkedPath(build, { buildOnly: true, mkdir: true });
checkedPath(logs, { buildOnly: true, mkdir: true });
const source=fs.readFileSync('src/ntsrv-exe/main.c','utf8');
const header=fs.readFileSync('src/common/protocol/version_interface.h','utf8');
const version=header.match(/#define APP_VERSION "(0\.0\.[0-9]+)"/)[1];
const protocol=Number(header.match(/#define APP_PROTOCOL_VERSION ([0-9]+)u/)[1]);
const idl=fs.readFileSync('src/common/protocol/service.idl','utf8');
assert(idl.includes(`version(${protocol}.0)`),'RPC major and protocol must agree');
assert.match(idl,/application_version\[32\]/);
assert.match(header,/#define APP_VERSION_BYTES 32u/);
const instance='--id='+process.pid;
const variants=['old-app','wrong-protocol','reply-app','reply-protocol','legacy-interface'];
for (const name of variants) {
    const serverFixture=path.join(runtimeBinary,`version-negative-${name}.exe`);
    assert(fs.existsSync(serverFixture),`Missing prepared version fixture: ${serverFixture}`);
    const server=spawn(serverFixture,[instance],{cwd:build,
        env:childEnv,...capturedTool});
    let output='',timer;
    const done=new Promise(resolve=>server.once('close',resolve));
    server.stdout.on('data',d=>output+=d);server.stderr.on('data',d=>output+=d);
    try {
        await new Promise((resolve,reject)=>{
            timer=setTimeout(()=>reject(Error('Owned server readiness timeout')),10000);
            server.once('error',reject);
            server.once('exit',code=>reject(Error(`Owned server exited ${code}; do not use an existing broker`)));
            server.stdout.on('data',()=>{if(output.includes('basesrv: listening'))resolve();});
        });
        clearTimeout(timer);
        for(const [exe,args] of [['run16.exe',['MEM.EXE']],['ntvdm.exe',[]]]) {
            const start=Date.now();
            const r=spawnSync(path.join(runtimeBinary,exe),[instance,...args],{...capturedTool,cwd:runtime,encoding:'utf8',timeout:4000,env:childEnv});
            fs.writeFileSync(path.join(logs,`${name}-${exe}.json`),JSON.stringify({status:r.status,error:r.error?.message,ms:Date.now()-start,stdout:r.stdout,stderr:r.stderr},null,2));
            assert.equal(r.status,1306,`${name} ${exe}: expected ERROR_REVISION_MISMATCH, not retry/timeout`);
            assert.match(r.stderr,/version mismatch/);
        }
    } finally {
        clearTimeout(timer);if(server.exitCode===null)server.kill();await done;
        fs.writeFileSync(path.join(logs,`${name}-server.log`),output);
    }
    console.log(`PASS ${name}: launcher and worker reject before task delivery, no launcher retry`);
}
assert.equal(fs.readFileSync('src/ntsrv-exe/main.c','utf8'),source,'Production source must be unchanged');
