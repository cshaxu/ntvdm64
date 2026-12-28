import { privateDesktop } from '../support/integration-process.mjs';
import { copyProbeInputs } from './observation/win16-inputs.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { logonEnvironmentVariables } from './observation/logon-environment.mjs';
import { readObservation, readObservationCsv, recordInputs, writeObservationCsv } from './observation/performance-evidence.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from './observation/runtime-package.mjs';

const switches = ['NativeExtension','ThreadClientView','StructuredPayloads','ReplyPayloadLifetime',
    'TimeoutPayloadLifetime','CopyDataProc32','SharedWorkerControl','PendingSend','Construction','ClassicDde',
    'ClassicDdeTaskLoss','SyncDdeDiagnostic'];
const flags = new Set(), argv = process.argv.slice(2), options = [];
for (let i = 0; i < argv.length; i++) {
    const flag = switches.find(name => argv[i].toLowerCase() === '-' + name.toLowerCase() ||
        argv[i].toLowerCase() === '--' + name.replace(/([a-z])([A-Z])/g, '$1-$2').toLowerCase());
    if (!flag) options.push(argv[i], argv[++i]);
    else {
        assert(!flags.has(flag), 'Duplicate option: ' + flag);
        flags.add(flag);
    }
}
const opt = fixtureOptions(['PackageRoot','Observer','BuildRoot'], ['CompilerDriver','Nasm','NetworkDriver','ExternalNativePeer',
    'NativeHost','CrossWorkerCoordinator','TransactionDiagnosticManifest','TransactionPhase'], options);
const { NativeHost, ExternalNativePeer, CrossWorkerCoordinator, TransactionDiagnosticManifest } = opt;
const [ext, view, structures, reply, timed, proc32, shared, pending, construct, dde, ddeLoss, syncDde] = switches.map(flag => flags.has(flag));
const cross = Boolean(CrossWorkerCoordinator);
assert(!construct || (!NativeHost && structures && view && !cross && !ExternalNativePeer && !ext && !proc32 && !reply && !timed && !pending),
    'Construction requires the ordinary structured/client-view group and a newly built peer');
assert(!dde || (structures && view && !cross && !ExternalNativePeer && !ext && !proc32 && !reply && !timed && !pending && !construct),
    'Classic DDE requires the ordinary structured/client-view group');
assert(!syncDde || dde, 'SyncDdeDiagnostic requires ClassicDde');
assert(!ddeLoss || (dde && !syncDde), 'ClassicDdeTaskLoss requires ordinary ClassicDde');
assert(!(pending || cross) || (NativeHost && structures && view && !(pending && cross) &&
    !ExternalNativePeer && !ext && !proc32 && !reply && !timed), 'Cross-worker or pending send requires its prebuilt structured/client-view group');
assert(!shared || cross, 'SharedWorkerControl requires CrossWorkerCoordinator');
assert((!reply || structures) && (!timed || reply), 'Payload lifetime options require the full structured group');
assert(!proc32 || (structures && !reply && !timed), 'Proc32 requires the ordinary structured group');
assert(!NativeHost || (structures && !proc32 && !reply && !timed), 'Prebuilt native host requires the ordinary structured group');
assert(!ExternalNativePeer || NativeHost, 'External native peer requires a prebuilt host');
const network = {package:'Package', empty:'Empty', wfwnet:'WfwNet'}[(opt.NetworkDriver ?? 'Package').toLowerCase()];
const phase = {beforecallback:'BeforeCallback', aftercallback:'AfterCallback'}[(opt.TransactionPhase ?? 'BeforeCallback').toLowerCase()];
assert(typeof network === 'string' && typeof phase === 'string', 'Invalid profile or transaction phase');
const pkg = fs.realpathSync(opt.PackageRoot), observer = fs.realpathSync(opt.Observer);
const hasManifest = fs.existsSync(path.join(pkg,'product-system32-manifest.json'));
const root = freshEvidence('BuildRoot', ['--build-root', opt.BuildRoot]);
const out = name => path.join(root, name);
const fixture = name => path.join(repo, 'test/integration/observation', name);
const write = (name, text) => fs.writeFileSync(out(name), text + '\n');
const json = (name, value) => writeJson(out(name), value);
let transaction, externalBits;
if (TransactionDiagnosticManifest) {
    assert(construct && !NativeHost, 'Transaction witness requires construction and a newly built peer');
    transaction = JSON.parse(readObservation(TransactionDiagnosticManifest));
    assert(transaction.kind === 'diagnostic-only' && transaction.publishable === false && transaction.target === 'MSGSEND' &&
        transaction.fault === 'original message callback BeforeCallback/AfterCallback' &&
        hashFile(path.join(pkg, 'system32/WOW32.DLL')) === transaction.diagnosticProvider.toUpperCase(), 'Exact transaction-only provider required');
}
const mask = [ext,view,structures,reply,timed,proc32,cross,pending,construct,dde,ddeLoss,syncDde,Boolean(transaction)]
    .reduce((bits, flag, i) => bits | (Number(flag) << i), 0);

async function own(label, file, args, timeout, env, verbatim = false) {
    const result = await runOwned(file, args, { stdout: out(label + '.txt'), stderr: out(label + '.stderr.txt'), timeout,
        env, windowsVerbatimArguments: verbatim,
        onSpawn: pid => json((label === 'launcher' ? 'observer' : label) + '-process.json', { pid, start: new Date().toISOString(), arguments: args, timeoutSeconds: timeout / 1000 })
    });
    return result.exit;
}
async function command(label, script, args) {
    const result = await own(label, process.env.ComSpec || 'cmd.exe', ['/d','/v:off','/s','/c',cmdLine(path.join(repo, script), args)],
        300000, process.env, true);
    assert.equal(result, 0, label + ' failed');
}
async function compile(name, ...args) {
    const result = await buildFixture(args, { stdout: out(name + '.txt'), stderr: out(name + '.stderr.txt') });
    json(name + '-process.json', result);
    assert.equal(result.exit, 0, name + ' failed');
}
function stableImage(file) {
    const resolved = fs.realpathSync(file);
    assert(resolved.toLowerCase().startsWith(path.join(repo, 'build/.ninja').toLowerCase() + path.sep),
        'External peer/host must come from stable Ninja fixture targets');
    return resolved;
}

async function run() {
    requirePrivateDesktop(observer, out('environment.txt'));
    await compile('build', 'x86', NativeHost ? 'win16-message-guest' : 'win16-message', String(mask));
    await compile('environment-build', 'x64', 'logon-environment');
    const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes/message', String(mask));
    const copy = ['MSGSEND.EXE','MSGRECV.EXE','SEND.lst','RECV.lst'].flatMap(name => [path.join(cache,name),name]);
    const names = ['MSGSEND.EXE','MSGRECV.EXE','MSGHOST.DLL'];
    if (NativeHost) {
        copy.push(stableImage(NativeHost), 'MSGHOST.DLL');
        if (cross) {
            copy.push(stableImage(CrossWorkerCoordinator), 'MSGXHOST.EXE');
            names.push('MSGXHOST.EXE');
            recordInputs(out('cross-worker-inputs.csv'), [CrossWorkerCoordinator, fixture('wow_cross_worker_probe.c')]);
        }
        if (ExternalNativePeer) {
            const image = stableImage(ExternalNativePeer);
            copy.push(image, 'MSGPEER.EXE');
            names.push('MSGPEER.EXE');
            const bytes = fs.readFileSync(image);
            const machine = bytes.readUInt16LE(bytes.readUInt32LE(0x3c) + 4);
            assert([0x14c, 0x8664].includes(machine), 'Wrong external peer PE machine');
            externalBits = machine === 0x14c ? 32 : 64;
        }
    } else copy.push(path.join(cache, 'MSGHOST.DLL'), 'MSGHOST.DLL', path.join(cache, 'MSGHOST.lib'), 'MSGHOST.lib');
    copyProbeInputs(root, copy);
    recordInputs(out('probe-inputs.csv'), [fixture('win16_message_probe.asm'), fixture('wow_message_peer.c'),
        fileURLToPath(import.meta.url), ...names.slice(0,3).map(out)]);
    if (reply) recordInputs(out('reply-source-inputs.csv'), [fixture('wow_reply_payload_lifetime.h'), fixture('verify-wow-reply-payload.mjs')]);
    if (ExternalNativePeer) recordInputs(out('external-peer-input.csv'), [out('MSGPEER.EXE')]);
    if (network !== 'Package') await command('network-build', 'tools/build-addon.cmd', ['ini']);
    const environment = path.join(repo, 'build/.ninja/fixtures-x64/logon-environment.exe');
    recordInputs(out('environment-inputs.csv'), [environment, fixture('logon-environment.mjs')]);
    const logon = await logonEnvironmentVariables(environment, out('environment-process.json'));
    await withPhysicalRuntimeStage(pkg, observer, async (stage,binary) => {
        if (hasManifest) saveRuntimeManifest(stage, out('manifest.json'));
        if (network !== 'Package') {
            await command('network-prepare', 'test/integration/setup/prepare-guest-ini.cmd', [stage, network]);
            json('network-profile.json', { selection: network, profileHash: hashFile(path.join(stage, 'system.ini')) });
        }
        recordInputs(out('runtime-inputs.csv'), ['run16.exe','ntsrv.exe','ntcon.exe','ntvdm.exe','ntvwm.exe','ntmon.exe','WOW32.DLL',
            'VDMREDIR.DLL','nthook32.dll','nthook64.dll','KRNL386.EXE','USER.EXE','GDI.EXE'].map(name => path.join(binary,name)));
        json('profile.json', { machine:'x86', cpu:'original SoftPC CCPU40', guest:'original package with independent NE probes' });
        const env = { ...logon, TEMP:stage, TMP:stage, ...privateDesktop,
            MVDM_WOW_WINDOW_TRACE_PATH:out('lifetime.txt') };
        if (transaction) {
            env.MVDM_TEST_MESSAGE_TRANSACTION = out('transaction');
            env.MVDM_TEST_MESSAGE_PHASE = phase;
            recordInputs(out('transaction-provider-input.csv'), [TransactionDiagnosticManifest]);
        }
        writeObservationCsv(out('environment-shape.csv'), Object.entries(env).map(([name,value]) => ({name,characters:name.length+value.length+2})));
        const tests = path.join(stage, 'tests'), input = name => path.join(tests,name);
        const report = out('observer.txt');
        const args = [path.join(binary,'run16.exe'),tests,report,'--wait'];
        if (cross) args.push(input('MSGXHOST.EXE'),input('MSGSEND.EXE'),input('MSGRECV.EXE'),input('MSGXHOST.TXT'),path.join(binary,'ntvdm.exe'),shared?'1':'0');
        else args.push(input('MSGSEND.EXE'));
        args.push('--observation-timeout-ms','60000','--observer-own-job');
        let code;
        try {
            code = await own('launcher', observer, args, 70000, env);
        } finally {
            const evidence = ['MSGSEND','MSGRECV','MSGHOST','MSGEXT','MSGWAIT','MSGREPLY','MSGTIME']
                .map(name => [name + '.BIN', name + '.bin']);
            evidence.push(['MSGPEER-FAIL.txt','native-failures.txt'], ['MSGXHOST.TXT','cross-worker.txt']);
            for (const [source,destination] of evidence)
                if (fs.existsSync(input(source))) fs.copyFileSync(input(source),out(destination),fs.constants.COPYFILE_EXCL);
        }
        write('observer-exit.txt',code);
        const witness = readObservation(report);
        assert(code === 0 && /^result=exited\r?$/m.test(witness) && /^exit=0x00000000\r?$/mi.test(witness), 'Guest launcher failed normal completion');
        await verify(binary);
    }, { testFiles:names.map(out), retireOwnedUsers:true });
    write('exit.txt','0');
    console.log(readObservation(out('result.txt')).trim());
}

function fields(bytes, names, size, offset = 0) {
    return Object.fromEntries(names.split(' ').map((name, i) =>
        [name, size === 2 ? bytes.readUInt16LE(offset + 2*i) : bytes.readUInt32LE(offset + 4*i)]));
}
function guest(file,name) {
    const bytes = fs.readFileSync(out(file));
    let signature = structures ? (view?'MSG6':'MSG5') : (view?'MSG2':'MSG1');
    if (cross) signature='MSG7';
    if (pending) signature='MSG8';
    if (construct) signature='MSG9';
    const names = ['role phase errors task peerTask basic nested early posted same filtered threadpost text native destroyed',
        view && 'clientVersion clientExpected clientChecks', structures && 'structures copyNested',
        cross && 'remoteTask foreignExpected launchReady', pending && 'waitBlocked waitDeath',
        construct && 'mdiCreated mdiDestroyed mdiTitleMutation mdiParamMutation mdiTextChecks helpCalls helpFreed',
        dde && 'ddeReceived ddeReleaseAttempt ddeRetired ddeStage ddeReverseAck ddePacketCount ddeInitiateAck',
        ddeLoss && 'ddeTaskLossArmed ddeTaskLossRequested ddeTaskLossReleased'].filter(Boolean).join(' ');
    const stride = 4 + 2 * names.split(' ').length;
    assert(bytes.length && !(bytes.length % stride), 'Incomplete ' + name + ' message records');
    const rows=[];
    for(let offset=0;offset<bytes.length;offset+=stride) {
        assert.equal(bytes.toString('ascii',offset,offset+4),signature,'Invalid '+name+' signature');
        rows.push(fields(bytes,names,2,offset+4));
    }
    json(name+'.json',rows);
    return rows;
}
function native(file,signature,names,output) {
    const bytes=fs.readFileSync(out(file));
    assert(bytes.toString('ascii',0,4)===signature && bytes.length===4*names.split(' ').length,'Missing '+signature+' report');
    const row=fields(bytes,names,4);
    json(output,row);
    return row;
}
const matchFields = (row, expected, name) => {
    for(const [key,value] of Object.entries(expected)) assert.equal(row[key],value,name+' '+key);
};
async function verify(binary) {
    const send=guest('MSGSEND.bin','sender'), receive=guest('MSGRECV.bin','receiver');
    if(view) {
        const summary = rows => rows.map(({phase,errors,task,clientVersion,clientExpected,clientChecks}) =>
            ({phase,errors,task,clientVersion,clientExpected,clientChecks}));
        json('thread-client.json',{sender:summary(send),receiver:summary(receive),source:'Original USER16 FLATFS 003B, client version at 50h'});
    }
    assert.deepEqual(send.map(row=>row.phase),ddeLoss?[0,1,2,3]:[0,1,2,3,4,6],'Sender phase mismatch');
    assert.deepEqual(receive.map(row=>row.phase),[0,5,6],'Receiver phase mismatch');
    assert(send.concat(receive).every(row=>row.errors===0),'Guest message assertions failed');
    const s=send.at(-1), r=receive.at(-1);
    if(view) assert(s.clientChecks>=12 && r.clientChecks>=12 &&
        send.every(row=>row.clientVersion===0x030a && row.clientExpected===0x030a) &&
        receive.every(row=>row.clientVersion===0x0300 && row.clientExpected===0x0300),'Distinct guest client views lost');
    assert(s.task && r.task && send.every(row=>row.task===s.task) && receive.every(row=>row.task===r.task),'Guest task identity changed');
    if(cross) {
        assert(s.foreignExpected && r.foreignExpected,'Missing foreign window task fallback');
        matchFields(s,{remoteTask:r.task,peerTask:s.foreignExpected,launchReady:1},'Sender');
        matchFields(r,{remoteTask:s.task,peerTask:r.foreignExpected,launchReady:0},'Receiver');
    } else assert(s.task!==r.task && s.peerTask===r.task,'Same-worker task mismatch');
    matchFields(s,{role:0,nested:2,same:2,early:1,posted:1,filtered:1,threadpost:1,text:1,destroyed:ddeLoss?0:1},'Sender');
    matchFields(r,{role:1,basic:1,nested:1,early:1,posted:1},'Receiver');
    if(ddeLoss) assert.equal(s.ddeTaskLossArmed,1,'DDE task loss not armed');
    else assert.equal(s.native,(ext?5:4)+3*Number(structures)+Number(dde),'Native callback count');
    if(structures) {
        matchFields(s,{structures:4,copyNested:timed?3:reply?2:1},'Sender structured payloads');
        matchFields(r,{structures:4,copyNested:1},'Receiver structured payloads');
    }
    const n=native('MSGHOST.bin','NMSG',['signature errors pid senderThread receiverThread nativeThread received nested replied text exit windowAlive',
        structures&&'structures',dde&&'ddeAck ddeReleased ddeRetired ddeInitiateAck',ddeLoss&&'ddeTaskLossFree',
        proc32&&'proc32Fresh proc32Borrowed',externalBits&&'externalPid externalBits',cross&&'receiverPid'].filter(Boolean).join(' '),'native.json');
    matchFields(n,{errors:0,exit:0,windowAlive:0,received:4,nested:1,replied:1,text:1},'Native peer');
    assert(n.pid && new Set([n.senderThread,n.receiverThread,n.nativeThread].filter(Boolean)).size===3,'Native peer threads not distinct');
    if(structures) assert.equal(n.structures,6,'Native directions missed structures');
    if(externalBits) assert(n.externalPid && n.externalPid!==n.pid && n.externalBits===externalBits,'External native peer identity/bitness mismatch');
    if(construct) {
        matchFields(s,{mdiCreated:3,mdiDestroyed:3,mdiTitleMutation:1,mdiParamMutation:1,mdiTextChecks:3,helpCalls:1,helpFreed:1},'Construction');
        assert.equal(r.mdiCreated,0);
        json('construction.json',{created:s.mdiCreated,destroyed:s.mdiDestroyed,titleMutation:s.mdiTitleMutation,
            paramsMutation:s.mdiParamMutation,textChecks:s.mdiTextChecks,helpCalls:s.helpCalls,helpFreed:s.helpFreed});
    }
    if(pending) {
        matchFields(s,{waitBlocked:1,waitDeath:0},'Sender');
        matchFields(r,{waitBlocked:0,waitDeath:1},'Receiver');
        const w=native('MSGWAIT.bin','WAIT','signature errors pid senderThread receiverThread nativeThread blockedStatus blockedError nestedAfterTimeout deathStatus deathError deathWindowAlive deathOwnerBefore guestStaleResult deathResult','pending-send.json');
        matchFields(w,{errors:0,pid:n.pid,senderThread:n.senderThread,receiverThread:n.receiverThread,nativeThread:n.nativeThread,
            blockedStatus:0,nestedAfterTimeout:1,deathError:0,deathResult:0x447a007c,deathWindowAlive:0,deathOwnerBefore:n.pid,guestStaleResult:0x447a007e},'Pending send');
        assert(w.deathStatus,'Missing native destruction result');
    }
    if(dde) {
        matchFields(s,{ddeReceived:1,ddeReleaseAttempt:1,ddeRetired:1,ddeInitiateAck:1,ddeReverseAck:syncDde?2:1,ddePacketCount:3},'DDE sender');
        matchFields(r,{ddeReceived:0,ddeReverseAck:0,ddePacketCount:0},'DDE receiver');
        matchFields(n,{ddeAck:1,ddeReleased:1,ddeRetired:1,ddeInitiateAck:1},'DDE native');
        if(ddeLoss) {
            assert.equal(r.ddeTaskLossReleased,1);
            assert.equal(n.ddeTaskLossFree,0);
        }
        json('classic-dde-result.json',{guest:{received:s.ddeReceived,releaseAttempt:s.ddeReleaseAttempt,retired:s.ddeRetired,reverseAck:s.ddeReverseAck},
            native:{ack:n.ddeAck,released:n.ddeReleased,retired:n.ddeRetired,initiateAck:n.ddeInitiateAck},taskLoss:ddeLoss,
            scope:'INITIATE and EXECUTE/ACK, DATA/POKE/ADVISE CF_TEXT, rejected DATA PostMessage rollback and the selected task lifetime'});
        write('classic-dde-result.txt','PASS classic DDE and isolated DATA post-failure rollback');
    }
    if(transaction) verifyTransaction(n,s);
    if(proc32) {
        matchFields(n,{proc32Fresh:1,proc32Borrowed:1},'COPYDATA Proc32');
        json('copydata-proc32-result.json',{fresh:n.proc32Fresh,activeBorrow:n.proc32Borrowed,nativeCallerThread:n.senderThread,
            ordinaryStructures:n.structures,guestNormalRetirement:true});
    }
    if(reply) {
        await payload('reply','MSGREPLY.bin',n,false);
        if(timed) await payload('timeout','MSGTIME.bin',n,true);
        for(const input of readObservationCsv(out('reply-source-inputs.csv')))
            assert.equal(hashFile(input.Path),input.Hash,'Reply payload test source changed');
    }
    if(ext) {
        const e=native('MSGEXT.bin','GEXT','signature errors pid thread receiverTask extendedCallback simpleCallback yield directedYield invalidSizeRejected','extension.json');
        matchFields(e,{errors:0,pid:n.pid,thread:n.senderThread,receiverTask:r.task,extendedCallback:0x447a0079,simpleCallback:0x447a0079,
            yield:1,directedYield:1,invalidSizeRejected:1},'Native extension');
        write('extension-result.txt','PASS original generic thunk, WOWCallback16/Ex, both yield APIs and invalid arguments');
    }
    if(cross) verifyCrossWorker(n,s,r,binary);
    else {
        const trace=readObservation(out('lifetime.txt'));
        for(const task of [s.task,r.task]) {
            const id=task.toString(16).toUpperCase().padStart(8,'0');
            assert.equal([...trace.matchAll(new RegExp('^'+n.pid+' TaskRetirement .*task='+id+' stage=complete status=0\\r?$','gm'))].length,1,
                'Each task must retire exactly once in the verified worker');
        }
    }
    if(structures) json('structures-result.json',{families:['MINMAXINFO','WINDOWPOS','COPYDATA'],
        directions:['Win16-to-Win16','Win16-to-native','native-to-Win16'],guestCallbacks:[s.structures,r.structures],nativeChecks:n.structures,
        nestedMinmaxStackCopyback:true,nestedCopydataFarIdentity:[s.copyNested,r.copyNested],originalGuestChanged:false});
    json('limits.json',{crossWorker:cross,externalProcess:externalBits?n.externalPid:'not exercised',
        unproved:'Implicit focus receive, full structure family, SMTO_BLOCK and pending-send receiver-death scope are separate.',
        largeEnvironment:'Original guest large-environment limit applies'});
    write('result.txt',cross?'PASS actual USER16 cross-worker messages, local shell fallback and separate-process retirement':
        'PASS actual USER16 same-worker messages, native peer, and normal task retirement');
}
async function payload(name,file,peer,timeout) {
    const args=[fixture('verify-wow-reply-payload.mjs'),'read','--report',out(file)];
    if(timeout) args.push('--timeout');
    const code=await own(name+'-payload-check',process.execPath,args,10000,process.env);
    assert.equal(code,0,'Payload witness rejected');
    const result=JSON.parse(readObservation(out(name+'-payload-check.txt')));
    matchFields(result,{senderThread:peer.nativeThread,receiverThread:peer.senderThread},'Native sender/Win16 receiver');
    json(name+'-payload.json',result);
    write(name+'-payload-result.txt','PASS copied payload lifetime and matching native sender and Win16 receiver');
}
function verifyTransaction(n,s) {
    const rows=readObservation(out('transaction.trace')).trimEnd().split(/\r?\n/);
    const m=/^pid=(\d+) tid=(\d+) task=([0-9A-F]{4}) phase=(BeforeCallback|AfterCallback) key=([0-9A-F]{8}) slot=(\d+) before=(\d+) after=(\d+) cursor=([0-9A-F]{8})\/([0-9A-F]{8}) init=(\d+)\/(\d+) injected=(\d+) escaped=(\d+)$/.exec(rows[0]);
    const after=Number(Boolean(transaction.control));
    assert(rows.length===1 && m && Number(m[1])===n.pid && Number(m[2])===n.senderThread && parseInt(m[3],16)===s.task &&
        m[4]===phase && Number(m[6])<32 && m[7]==='1' && Number(m[8])===after && m[13]==='1' && m[14]==='1',
        'Original heap/callback/identity outcome mismatch');
    assert(transaction.control || (m[9]===m[10] && m[11]===m[12]),'Failed-call callback stack was not restored');
    json('transaction-result.json',{passed:true,control:Boolean(transaction.control),originalHeapBitBefore:1,originalHeapBitAfter:after,
        repaired:!transaction.control,phase,task:s.task,normalGuestRetirement:true});
}
function verifyCrossWorker(n,s,r,binary) {
    const trace=readObservation(out('cross-worker.txt'));
    for(const [role,pid,tid] of [['sender',n.pid,n.senderThread],['receiver',n.receiverPid,n.receiverThread]]) {
        const rows=[...trace.matchAll(new RegExp('^worker role='+role+' pid=(\\d+) tid=(\\d+) hwnd=([0-9A-F]+) created=([0-9A-F]{16}) image=(.+)\\r?$','gim'))];
        const suffix=new RegExp('^worker-exited role='+role+' pid='+pid+' exit=0 windowAlive=0\\r?$','gm');
        assert(rows.length===1 && Number(rows[0][1])===pid && Number(rows[0][2])===tid &&
            rows[0][5].trimEnd().toLowerCase()===path.join(binary,'ntvdm.exe').toLowerCase() &&
            [...trace.matchAll(suffix)].length===1,'Cross-worker window/process/thread/exit mismatch');
    }
    assert(n.receiverPid && n.receiverPid!==n.pid && trace.includes('PASS cross-worker normal process retirement') &&
        [...trace.matchAll(/^launch role=(?:sender|receiver) returned_pid=\d+ flags=00000800\r?$/gm)].length===2,
        'Two genuine separate WOW launches not verified');
    json('worker-task-pairs.json',[[n.pid,s],[n.receiverPid,r]].map(([worker,row])=>({worker,task:row.task,
        foreignGetWindowTask:row.peerTask,expectedShell:row.foreignExpected,remoteTask:row.remoteTask})));
}

try { await run(); }
catch(error) {
    write('failure.txt',error.stack);
    write('exit.txt','1');
    throw error;
}
