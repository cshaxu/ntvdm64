import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { readObservation, recordInputs } from './observation/performance-evidence.mjs';

const {BuildRoot,PackageRoot,Observer,ManifestPath}=fixtureOptions(['BuildRoot','PackageRoot','Observer','ManifestPath']);
const root=freshEvidence('BuildRoot',['--build-root',BuildRoot]), out=name=>path.join(root,name);
const steps=[], start=new Date();
const release=path.join(repo,'assets/release'), assets=path.dirname(release);
const cache=(arch,file)=>path.join(repo,'build/.ninja/msvc-'+arch+'-release/message-probes',file);

async function owned(name,file,args,limit,expected=0) {
    const stdout=out(name+'.stdout.log'),stderr=out(name+'.stderr.log');
    const row={name,file,arguments:args,deadlineSeconds:limit,stdout,stderr,exit:null};
    const controller=new AbortController();
    let lastChange=Date.now(),size=0;
    const check=setInterval(()=>{
        const bytes=fs.statSync(stdout,{throwIfNoEntry:false})?.size??0;
        const errors=fs.statSync(stderr,{throwIfNoEntry:false})?.size??0;
        if(bytes+errors!==size) { lastChange=Date.now();size=bytes+errors; }
        if(size>64*1024*1024 || Date.now()-lastChange>900000)
            controller.abort(new Error('Owned deadline/log budget: '+name));
    },1000);
    try {
        const result=await runOwned(file,args,{stdout,stderr,signal:controller.signal,
            timeout:Math.min(limit*1000,3600000-(Date.now()-start.getTime())),
            onSpawn:pid=>{
                Object.assign(row,{pid,start:new Date().toISOString()});
                steps.push(row);
                writeJson(out('steps.json'),steps);
            }});
        Object.assign(row,{exit:result.exit,end:new Date().toISOString()});
        writeJson(out('steps.json'),steps);
        assert.equal(result.exit,expected,name+' failed; see '+stdout+' and '+stderr);
        console.log('PASS '+name);
    } finally { clearInterval(check); }
}
function checkedRows(rows,expected) {
    assert(Array.isArray(rows),'Expected component manifest array');
    const names=rows.map(row=>row.Name??row.name);
    assert.deepEqual(names.map(name=>name.toLowerCase()).sort(),expected,'Incomplete or duplicate component manifest');
    return rows;
}
async function packageForRun() {
    const media=JSON.parse(readObservation(path.join(assets,'winnt-guest-manifest.json')));
    assert.equal(hashFile(path.join(assets,'winnt.zip')),media.archive_sha256.toUpperCase(),'Guest ZIP differs from manifest');
    const releaseRows=JSON.parse(readObservation(path.join(release,'release-manifest.json')));
    const expected=releaseRows.map(row=>(row.Name??row.name).toLowerCase()).sort();
    assert(expected.length && expected.length===new Set(expected).size,'Invalid release component census');
    const pkg=fs.realpathSync(buildOwnedPath(PackageRoot));
    const manifest=fs.realpathSync(ManifestPath);
    for(const row of checkedRows(JSON.parse(readObservation(manifest)),expected)) {
        const name=row.Name??row.name;
        assert.equal(hashFile(path.join(pkg,'system32',name)),(row.Sha256??row.sha256).toUpperCase(),'Candidate image mismatch: '+name);
    }
    recordInputs(out('candidate-manifest.csv'),[manifest]);
    return pkg;
}
async function run() {
    for(const [arch,bits] of [['x86',32],['x64',64]]) {
        const label='native-death-'+arch;
        await owned(label,cache(arch,'MSGDEATH.exe'),[],30);
        const log=readObservation(out(label+'.stdout.log'));
        for(const locality of ['same','cross']) assert.match(log,new RegExp(
            '^case='+locality+' bits='+bits+' status=1 error=0 result=447A007C destroyed=1\\r?$','m'));
    }
    const pkg=await packageForRun(), observer=Observer;
    const base=[path.join(repo,'test/integration/verify-win16-message-probe.mjs'),'--package-root',pkg,'--observer',observer,
        '--structured-payloads','--thread-client-view'];
    async function group(name,host,extra=[],expect=0) {
        return owned(name,process.execPath,[...base,'--build-root',out(name),'--native-host',cache('x86',host),...extra],120,expect);
    }
    await group('local','MSGHOSTLOCAL.dll');
    assert.equal(hashFile(out('local/MSGSEND.EXE')),'B0692BB2A0948B2AAE4C4E98E703CEF39200C8FFEEABFFF8AA9038DC9CDF86BB','Default sender image changed');
    assert.equal(hashFile(out('local/MSGRECV.EXE')),'356AB86E785A1DF9F137B77D60B0D606CC450010F24F95729F44C99F9534DEF8','Default receiver image changed');
    const groups=['local','x86','x64','cross','pending'];
    for(const arch of ['x86','x64'])
        await group(arch,'MSGHOST.dll',['--external-native-peer',cache(arch,'MSGPEER.exe')]);
    await group('cross','MSGHOSTCROSS.dll',['--cross-worker-coordinator',cache('x64','MSGXHOST.exe')]);
    await group('pending','MSGHOST_pending.dll',['--pending-send']);
    await group('nonblock-negative','MSGHOST_nonblock.dll',['--pending-send'],1);
    assert.match(readObservation(out('nonblock-negative/native-failures.txt')),/FAIL reverse callback before blocked send returned/);
    const payload=path.join(repo,'test/integration/observation/verify-wow-reply-payload.mjs');
    await owned('native-payload',process.execPath,[payload,'native-controls','--output-root',out('native-payload')],420);
    // Extension, early reply and timeout share one receiver. Proc32 and
    // construction each require a different native peer and guest image.
    for(const [name,...flags] of [
        ['lifetime','--native-extension','--reply-payload-lifetime','--timeout-payload-lifetime'],
        ['proc32','--copy-data-proc32'],
        ['construction','--construction']
    ]) {
        await owned(name,process.execPath,[...base,'--build-root',out(name),...flags],120);
        groups.push(name);
    }
    await owned('timeout-controls',process.execPath,[payload,'report-controls','--output-root',out('timeout-controls'),
        '--report',out('lifetime/MSGTIME.bin')],30);
    for(const name of groups) assert.equal(readObservation(out(name+'/exit.txt')).trim(),'0','Missing actual result: '+name);
}
try {
    await run();
    writeJson(out('result.json'),{passed:true,start:start.toISOString(),end:new Date().toISOString()});
} catch(error) {
    writeJson(out('result.json'),{passed:false,error:error.message,start:start.toISOString(),end:new Date().toISOString()});
    throw error;
}
