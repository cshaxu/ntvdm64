import { ownedDesktop } from '../../support/integration-process.mjs';
import { shortPattern, current } from '../../support/output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { guestWindowsPath, mapGuestDrive, prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand } from '../run-prepared-windows-desktop.mjs';
import { buildVmIdentity } from './build-vm-identity.mjs';
import { readIdentityReceipt, readReuseReceipt, vmIdentitySignature, writeIdentityJson } from './vm-identity-receipts.mjs';

const switches=['Reuse','InitializationFailure','NativeCommand','GuestInput','ReverseInputOrder','InstallViaLaunch','ShutdownWitness','LfnPair'];
const flags=new Set(), argv=process.argv.slice(2), options=[];
for(let i=0;i<argv.length;i++){
    const arg=argv[i].toLowerCase();
    const flag=switches.find(name=>arg==='-'+name.toLowerCase()||arg==='--'+name.replace(/([a-z])([A-Z])/g,'$1-$2').toLowerCase());
    if(flag){assert(!flags.has(flag),'Duplicate option: '+flag);flags.add(flag);}
    else options.push(arg,argv[++i]);
}
const {DriverImage,InstanceDriver,PackageRoot,InstallSource,InstallRoot,Observer,OutputRoot,ProductionComspecImage,LfnDriver,CoreDriver}=
    fixtureOptions(['DriverImage','PackageRoot','InstallSource','Observer','OutputRoot'],
        ['InstallRoot','InstanceDriver','ProductionComspecImage','LfnDriver','CoreDriver'],options);
const [reuse,initializationFailure,nativeFlag,guestInput,reverseInput,installViaLaunch,shutdown,lfnPair]=switches.map(flag=>flags.has(flag));
const comspec=ProductionComspecImage&&fs.realpathSync(ProductionComspecImage);
const native=nativeFlag||Boolean(comspec);
assert(lfnPair||!(LfnDriver||CoreDriver),'Driver overrides require --lfn-pair');
assert(!lfnPair||!(native||reuse||initializationFailure),'LFN requires a standalone VM pair');
assert(!guestInput||comspec,'GuestInput requires the input-reading COMSPEC witness');
assert(!reverseInput||guestInput,'ReverseInputOrder requires GuestInput');
assert(!comspec||!nativeFlag,'COMSPEC witness selects its native mode');
assert(!(reuse&&initializationFailure)&&!(native&&(reuse||initializationFailure)),
    'Native command, reuse and initialization failure are separate witnesses');

const pkg=fs.realpathSync(PackageRoot), observer=fs.realpathSync(Observer);
const original=await prepareGuestProbeCopy({Version:'95',DriverImage,InstanceDriver,InstallSource,InstallRoot,OutputRoot});
const {Destination:dest,Task:task,Source:source,Original:inventory}=original;
const out=file=>path.join(task,file);
const patch=file=>path.join(dest,'PATCH',file), runtime=file=>out('runtime/'+file);
const bind=path.join(repo,'build/.ninja/fixtures-x64/win31-probe-paths.exe');
const pif=path.join(repo,'assets/release/PIF.EXE');
const roles=['A','B'];
const lfnNames=['OWN.TXT','FilenameBeyond83.txt','Directory check.txt','中文 filename.txt'];
const lfnDirectory=role=>path.join(dest,'..','LFN'+role);
const copy=(source,target)=>fs.copyFileSync(source,target,fs.constants.COPYFILE_EXCL);
const read=file=>fs.readFileSync(file);
const inputNames=roles.flatMap(role=>['READY','FOCUS','SENT','KEY'].map(phase=>phase+'-'+role+'.BIN'));
async function own(file,args,label,timeout=300000){
    const result=await runOwned(file,args,{stdout:out(label+'.log'),stderr:out(label+'.err'),timeout});
    assert.equal(result.exit,0,label+' failed: '+out(label+'.log'));
}
async function producer(arch,target,label) {
    const result=await buildFixture([arch,target],{stdout:out(label+'.log'),stderr:out(label+'.err')});
    assert.equal(result.exit,0,label+' failed');
}
function createPif(file,title,target) {
    return own(pif,['create',patch(file),'--title',title,'--program',path.join(guestWindowsPath(dest),'PATCH',target),'--directory',path.join(guestWindowsPath(dest),'PATCH'),
        '--arguments','','--config','','--autoexec','','--close-on-exit','--w386-flags','0x21002','--min-memory','128','--max-memory','640'],
        'pif-'+file,10000);
}
async function prepare(){
    if(installViaLaunch||lfnPair){
        await runGuestCommand('reapply-win95-test-launch',[dest,task,pkg,'0','1'],task,'select-launch.log');
        for(const driver of ['INSIGNIA.386','MLTITASK.386'])
            assert.equal(hashFile(patch(driver)),hashFile(path.join(repo,'assets/release',driver)),'Installed driver mismatch: '+driver);
    }
    if(lfnPair){
        assert.equal(guestWindowsPath(dest),'C:\\WINDOWS');
        const hashes={};
        for(const [name,image] of [['INSIGNIA.386',InstanceDriver],['MLTITASK.386',DriverImage],
            ['W9XLFN.386',LfnDriver],['W9XCORE.SYS',CoreDriver],['W9XLFN.DLL',null]]){
            const target=patch(name);
            assert(fs.lstatSync(target).isFile());
            if(image)fs.copyFileSync(image,target);
            hashes[name]=hashFile(target);
            assert.equal(hashes[name],hashFile(image||path.join(repo,'assets/release',name)));
        }
        writeJson(out('lfn-drivers.json'),hashes);
    }
    await producer('x64','win31-probe-paths','controller-paths-build');
    if(!initializationFailure){
        const defines=['-DWIN95_ORDERED_PROOF=1'];
        if(lfnPair)defines.push('-DWIN95_LFN_PAIR=1');
        if(native)defines.push('-DCONTINUATION=1','-DREAL_COMMAND=1','-DPRODUCTION_NATIVE_ONLY=1');
        if(comspec)defines.push('-DPRODUCTION_COMSPEC_ONLY=1');
        await buildVmIdentity(out('identity.com'),'dos',defines);
        for(const role of roles){
            const args=['--identity',out('identity.com'),patch(role+'.COM'),
                '@VM_IDENTITY_RESULT@',patch(role+'.BIN'),'@VM_PAIR_READY@',patch('PAIR.KEY'),
                '@VM_ROLE@',role,'@VM_A_RESULT@',patch('A.BIN')];
            if(lfnPair){
                const dir=lfnDirectory(role);
                assert.match(dir,new RegExp(String.raw`^${shortPattern}\\w95c[0-9a-z]{0,2}\\LFN[AB]$`, 'i'));
                fs.mkdirSync(dir);
                for(const [index,name] of lfnNames.entries())
                    fs.writeFileSync(path.join(dir,name),Buffer.of(role.charCodeAt(0)+2*index),{flag:'wx'});
                // D6 D0 CE C4 is 中文 in CP936. Reject a successful open using host CP437.
                fs.writeFileSync(path.join(dir,'╓╨╬─ filename.txt'),role==='A'?'X':'Y',{flag:'wx'});
                fs.writeFileSync(path.join(dir,'FILENAME.TXT'),'!',{flag:'wx'});
                args.push('@VM_DIRECTORY@',dir);
            }
            if(native){
                args.push('--env','ROLE='+role,'--env','ROUND=0');
                if(guestInput)args.push('--env','VM_READY_DIR='+patch(''));
                args.push('--env','PATH='+path.join(pkg,'system32')+';'+path.join(process.env.SystemRoot,'System32')+';'+process.env.SystemRoot,
                    '@VM_DIRECTORY@',patch(''));
            }
            await own(bind,args,'identity-bind-'+role,10000);
            await createPif(role+'.PIF','VM identity '+role,role+'.COM');
        }
    }
    await runGuestCommand('prepare-guest-witness',[dest,task,'-','load',initializationFailure?'none':'pair'],task,'prepare-load.log');
    const defines=initializationFailure?['-DINIT_FAILURE=1']:[];
    const fields=['@VM_API_PATH@',patch('VMLOAD.BIN'),'@VM_A_PATH@',patch('A.BIN'),'@VM_B_PATH@',patch('B.BIN'),
        '@W31_BOOT_PATH@',patch('BOOT.BIN'),'@W31_READY_PATH@',patch('READY.BIN')];
    if(reuse){
        await buildVmIdentity(out('reuse.com'),'reuse');
        await runGuestCommand('prepare-test-inputs',['-GuestPatch',dest,task,out('reuse.com'),'REUSE.COM'],task,'prepare-reuse.log');
        await createPif('REUSE.PIF','VM reuse','REUSE.COM');
        defines.push('-DREUSE=1');
        fields.push('@VM_REUSE_PROGRAM@',patch('REUSE.PIF'),'@VM_REUSE_RESULT@',patch('REUSE.BIN'));
    }
    if(shutdown){
        defines.push('-DSHUTDOWN_WITNESS=1');
        fields.push('@VM_SHUTDOWN_PATH@',patch('SHUT.BIN'),'@VM_SHUTDOWN_RETURN_PATH@',patch('RETN.BIN'));
    }
    if(guestInput){
        defines.push('-DPRODUCTION_GUEST_INPUT=1');
        for(const role of roles)for(const phase of ['READY','FOCUS','SENT','KEY']){
            fields.push('@VM_'+(phase==='READY'?'INPUT_READY':phase)+'_'+role+'@',patch(phase+'-'+role+'.BIN'));
        }
    }
    if(reverseInput)defines.push('-DREVERSE_INPUT_ORDER=1');
    await buildVmIdentity(out('controller.exe'),'controller',defines);
    await own(bind,['--fields',out('controller.exe'),...fields],'controller-bind',10000);
    await runGuestCommand('prepare-guest-witness',[dest,task,out('controller.exe'),'controller'],task,'prepare-controller.log');
}
async function observe(stage,binary){
    mapGuestDrive(stage, dest);
    saveRuntimeManifest(stage,runtime('manifest.json'));
    const keep=new Set(['SYSTEMROOT','WINDIR','COMSPEC','PATHEXT','SYSTEMDRIVE','NUMBER_OF_PROCESSORS','PROCESSOR_ARCHITECTURE',
        'PROCESSOR_IDENTIFIER','OS','PSEXECUTIONPOLICYPREFERENCE']);
    const env=Object.fromEntries(Object.entries(process.env).filter(([key])=>keep.has(key.toUpperCase())));
    const host=process.env.SystemRoot, report=runtime('observer.txt');
    Object.assign(env,{PATH:patch('')+';'+binary+';'+path.join(host,'System32')+';'+host,TEMP:current,TMP:current,
        ...ownedDesktop,
        MVDM_OBSERVER_SERIAL_NTVDM:path.join(binary,'ntvdm.exe')});
    if(comspec){
        for(const key of Object.keys(env))if(key.toUpperCase()==='COMSPEC')delete env[key];
        env.COMSPEC=comspec;
    }
    if(initializationFailure)env.MVDM_INIT_FAILURE_REPORT=out('initialization-rollback.bin');
    if(lfnPair){
        const expected=JSON.parse(read(out('lfn-drivers.json')));
        const actual=Object.fromEntries(Object.keys(expected).map(name=>[name,hashFile(patch(name))]));
        writeJson(runtime('lfn-drivers.json'),actual);
        assert.deepEqual(actual,expected,'Guest drivers changed before launch');
    }
    const receipt=await runOwned(observer,[path.join(binary,'run16.exe'),dest,report,patch('WIN.PIF'),'--observation-timeout-ms','90000'],{
        env,stdout:report+'.stdout',stderr:report+'.stderr',timeout:105000,
        onSpawn:pid=>writeJson(runtime('process.json'),{pid,start:new Date().toISOString(),stage})
    });
    fs.writeFileSync(runtime('observer.exit'),receipt.exit+'\n');
}

function guestFile(name){
    const data=read(patch(name));
    copy(patch(name),runtime(name));
    return data;
}
function verifyIdentity(role,data){
    const row=readIdentityReceipt(data,role,lfnPair?191:native?76:72,lfnPair);
    if(lfnPair){
        row.directory=data.toString('ascii',72,data.indexOf(0,72));
        row.owner=data[136];
        row.drives=[data[137],data[138]];
        const open=at=>({ax:data.readUInt16LE(at),carry:data[at+2],byte:data[at+3]});
        row.opens=Array.from({length:11},(_,i)=>open(139+i*4));
        row.missing=open(183);
        row.update=open(187);
    }
    if(native)assert(data.readUInt16LE(72)===(comspec?1:2)&&data.readUInt16LE(74)===0,'Real native continuation failed: '+role);
    return row;
}
function verifyReuse(pair){
    writeIdentityJson(runtime('vm-reuse.json'),readReuseReceipt(guestFile('REUSE.BIN'),pair));
}
function verify(){
    const b=guestFile('VMLOAD.BIN');
    assert(b.length>=12,'Truncated guest API result');
    const result={api:b.readUInt32LE(0),signature:b.readUInt32LE(4),vm:b.readUInt32LE(8),driver:hashFile(patch('MLTITASK.386'))};
    writeJson(runtime('vxd-result.json'),result);
    const observation=read(runtime('observer.txt')).toString('utf8');
    const exited=/^result=exited\r?$/m.test(observation);
    if(initializationFailure){
        const rollback=read(out('initialization-rollback.bin'));
        assert(rollback.length===4&&rollback.readUInt32LE()===1&&result.signature!==vmIdentitySignature&&exited,
            'Initialization failure, IRQ rollback or Windows exit not proved');
        console.log('PASS injected initialization failure, guest rollback and host IRQ recovery');
        return;
    }
    assert(result.signature===vmIdentitySignature&&result.vm,'VxD API identity did not pass');
    const receipts=roles.map(role=>guestFile(role+'.BIN'));
    const pair=roles.map((role,i)=>verifyIdentity(role,receipts[i]));
    writeIdentityJson(runtime('vm-pair.json'),pair);
    assert(pair[0].vm!==pair[1].vm&&pair[0].generation!==pair[1].generation&&
        Math.max(...pair.map(row=>row.start))<Math.min(...pair.map(row=>row.finish)),'Distinct concurrent VM identity not proved');
    if(guestInput){
        for(const name of inputNames)assert(fs.existsSync(patch(name)),'Missing guest input phase '+name);
        for(const role of roles){
            const key=read(patch('KEY-'+role+'.BIN'));
            assert(key.length===2&&key.readUInt16LE()===role.charCodeAt(0)+32,'Wrong native key receipt for '+role);
        }
    }
    if(reuse)verifyReuse(pair);
    assert(exited,'Win95 observer did not see exit');
    const exit=/^exit=0x([0-9a-f]{8})\r?$/im.exec(observation)?.[1];
    assert(exit,'Win95 launcher exit code was not recorded');
    if(lfnPair){
        assert.equal(exit,'00000000');
        for(const row of pair){
            const dir=lfnDirectory(row.name);
            assert.equal(row.directory.toUpperCase(),dir.slice(3).toUpperCase());
            assert.equal(row.owner,row.name.charCodeAt(0));
            assert.deepEqual(row.drives,[dir.toUpperCase().charCodeAt(0)-65,2]);
            assert.equal(row.missing.carry,1);
            assert.equal(row.missing.ax,2);
            assert.equal(row.update.carry,0);
            assert.equal(row.update.byte,row.owner);
            assert.deepEqual(read(path.join(dir,lfnNames[3])),Buffer.of(row.owner));
            assert.deepEqual(read(path.join(dir,'\u2553\u2568\u256c\u2500 filename.txt')),Buffer.of(row.owner+23));
            const indices=[1,0,1,2,3,0,1,2,3,1,1];
            for(const [i,index] of indices.entries()){
                const {ax,carry,byte}=row.opens[i];
                const label=row.name+' open '+i+' '+lfnNames[index]+' AX='+ax;
                assert.equal(carry,0,label);
                assert.equal(byte,row.owner+2*index,label);
            }
        }
        console.log('PASS two DOS VMs, default and cross-drive LFN reads and original DOS controls');
    }
    if(shutdown){
        guestFile('SHUT.BIN');
        if(fs.existsSync(patch('RETN.BIN')))assert.equal(guestFile('RETN.BIN').length,2,'Invalid ExitWindows return witness');
        console.log('PASS guest controller reached ExitWindows after both VM retirements');
    }
    console.log('PASS two concurrent VM identities, negative API and 320 callback checks; launcher exit 0x'+exit.toUpperCase());
    if(reuse)console.log('PASS actual VMM handle reuse, stale generation rejection and counted completion');
    if(guestInput)console.log('PASS guest USER keys reached both native 54:0A children');
    else if(comspec)console.log('PASS production 54:0A with test COMSPEC');
    else if(native)console.log('PASS four native commands with guest return, registers, flags and stack');
}
try {
    requirePrivateDesktop(observer,out('environment.txt'));
    await prepare();
    fs.mkdirSync(out('runtime'));
    await withPhysicalRuntimeStage(pkg,observer,observe,{retireOwnedUsers:true});
    verify();
} catch(error) {
    fs.writeFileSync(out('failure.txt'),error.stack+'\n');
    throw error;
} finally {
    try {
        const files=fs.readdirSync(source,{recursive:true,withFileTypes:true}).filter(entry=>entry.isFile());
        assert.equal(files.length,inventory.length,'Original installation file inventory changed');
        for(const row of inventory)assert.equal(hashFile(source+row.path),row.sha256,'Original changed: '+row.path);
        fs.writeFileSync(out('original-unchanged.txt'),'Original installation file hashes verified\n');
    } finally {
        try {
            if(guestInput){
                fs.mkdirSync(out('input-witness'));
                for(const name of [...inputNames,'A.BIN','B.BIN'])
                    if(fs.existsSync(patch(name)))copy(patch(name),out('input-witness/'+name));
            }
        } finally {
            removeGuestProbeCopy(dest,task,source);
        }
    }
}
