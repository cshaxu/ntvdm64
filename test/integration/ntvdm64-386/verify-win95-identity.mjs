import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { buildFixture, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../observation/fixture-process.mjs';
import { requirePrivateDesktop, saveRuntimeManifest, withPhysicalRuntimeStage } from '../../observation/runtime-package.mjs';
import { prepareGuestProbeCopy, removeGuestProbeCopy } from '../prepare-guest-probe-copy.mjs';
import { runGuestCommand } from '../run-prepared-windows-desktop.mjs';

const switches=['Reuse','InitializationFailure','NativeCommand','GuestInput','ReverseInputOrder','InstallViaLaunch','ShutdownWitness'];
const flags=new Set(), argv=process.argv.slice(2), options=[];
for(let i=0;i<argv.length;i++){
    const arg=argv[i].toLowerCase();
    const flag=switches.find(name=>arg==='-'+name.toLowerCase()||arg==='--'+name.replace(/([a-z])([A-Z])/g,'$1-$2').toLowerCase());
    if(flag){assert(!flags.has(flag),'Duplicate option: '+flag);flags.add(flag);}
    else options.push(arg,argv[++i]);
}
const {DriverImage,InstanceDriver,PackageRoot,InstallSource,InstallRoot,Observer,OutputRoot,ProductionComspecImage}=
    fixtureOptions(['DriverImage','PackageRoot','InstallSource','InstallRoot','Observer','OutputRoot'],['InstanceDriver','ProductionComspecImage'],options);
const [reuse,initializationFailure,nativeFlag,guestInput,reverseInput,installViaLaunch,shutdown]=switches.map(flag=>flags.has(flag));
const comspec=ProductionComspecImage&&fs.realpathSync(ProductionComspecImage);
const native=nativeFlag||Boolean(comspec);
assert(!guestInput||comspec,'GuestInput requires the input-reading COMSPEC witness');
assert(!reverseInput||guestInput,'ReverseInputOrder requires GuestInput');
assert(!comspec||!nativeFlag,'COMSPEC witness selects its native mode');
assert(!(reuse&&initializationFailure)&&!(native&&(reuse||initializationFailure)),
    'Native command, reuse and initialization failure are separate witnesses');

const pkg=fs.realpathSync(PackageRoot), observer=fs.realpathSync(Observer);
const original=await prepareGuestProbeCopy({Version:'95',DriverImage,InstanceDriver,InstallSource,InstallRoot,OutputRoot});
const {Destination:dest,Task:task,Source:source,Original:inventory}=original;
const here=path.dirname(fileURLToPath(import.meta.url)), out=file=>path.join(task,file);
const patch=file=>path.join(dest,'PATCH',file), runtime=file=>out('runtime/'+file);
const bind=path.join(repo,'build/.ninja/fixtures-x64/win31-probe-paths.exe');
const pif=path.join(repo,'assets/release/PIF.EXE');
const roles=['A','B'], signature=0x4e544d56;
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
    return own(pif,['create',patch(file),'--title',title,'--program',patch(target),'--directory',patch(''),
        '--arguments','','--config','','--autoexec','','--close-on-exit','--w386-flags','0x21002','--min-memory','128','--max-memory','640'],
        'pif-'+file,10000);
}
async function prepare(){
    if(installViaLaunch){
        await runGuestCommand('reapply-win95-test-launch',[dest,task,pkg,'0','1'],task,'select-launch.log');
        for(const driver of ['INSIGNIA.386','NTVDM64.386'])
            assert.equal(hashFile(patch(driver)),hashFile(path.join(repo,'assets/release',driver)),'Installed driver mismatch: '+driver);
    }
    await producer('x64','win31-probe-paths','controller-paths-build');
    const build=(file,kind,defines=[])=>own(process.execPath,[path.join(here,'build-vm-identity.mjs'),out(file),kind,...defines],
        'identity-build-'+kind);
    if(!initializationFailure){
        const defines=['-DWIN95_ORDERED_PROOF=1'];
        if(native)defines.push('-DCONTINUATION=1','-DREAL_COMMAND=1','-DPRODUCTION_NATIVE_ONLY=1');
        if(comspec)defines.push('-DPRODUCTION_COMSPEC_ONLY=1');
        await build('identity.com','dos',defines);
        for(const role of roles){
            const args=['--identity',out('identity.com'),patch(role+'.COM'),
                '@VM_IDENTITY_RESULT@',patch(role+'.BIN'),'@VM_PAIR_READY@',patch('PAIR.KEY'),
                '@VM_ROLE@',role,'@VM_A_RESULT@',patch('A.BIN')];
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
        await build('reuse.com','reuse');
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
    await build('controller.exe','controller',defines);
    await own(bind,['--fields',out('controller.exe'),...fields],'controller-bind',10000);
    await runGuestCommand('prepare-guest-witness',[dest,task,out('controller.exe'),'controller'],task,'prepare-controller.log');
}
async function observe(stage,binary){
    saveRuntimeManifest(stage,runtime('manifest.json'));
    const keep=new Set(['SYSTEMROOT','WINDIR','COMSPEC','PATHEXT','SYSTEMDRIVE','NUMBER_OF_PROCESSORS','PROCESSOR_ARCHITECTURE',
        'PROCESSOR_IDENTIFIER','OS','PSEXECUTIONPOLICYPREFERENCE']);
    const env=Object.fromEntries(Object.entries(process.env).filter(([key])=>keep.has(key.toUpperCase())));
    const host=process.env.SystemRoot, report=runtime('observer.txt');
    Object.assign(env,{PATH:binary+';'+path.join(host,'System32')+';'+host,TEMP:'O:\\tmp',TMP:'O:\\tmp',
        MVDM_OBSERVER_PRIVATE_DESKTOP:'1',MVDM_OBSERVER_OWN_JOB:'1',
        MVDM_OBSERVER_SERIAL_NTVDM:path.join(binary,'ntvdm.exe')});
    if(comspec){
        for(const key of Object.keys(env))if(key.toUpperCase()==='COMSPEC')delete env[key];
        env.COMSPEC=comspec;
    }
    if(initializationFailure)env.MVDM_INIT_FAILURE_REPORT=out('initialization-rollback.bin');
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
function wide(row){
    return Object.fromEntries(Object.entries(row).map(([name,value])=>
        [name,typeof value==='bigint'?JSON.rawJSON(value.toString()):value]));
}
function verifyIdentity(role){
    const b=guestFile(role+'.BIN');
    const u16=offset=>b.readUInt16LE(offset),u32=offset=>b.readUInt32LE(offset),u64=offset=>b.readBigUInt64LE(offset);
    assert(b.length===(native?76:72)&&b.toString('ascii',0,4)==='VMID','Invalid witness '+role);
    if(native)assert(u16(72)===(comspec?1:2)&&u16(74)===0,'Real native continuation failed: '+role);
    const row={name:role,signature:u32(4),vm:u32(8),generation:u64(12),status:u16(20),negativeStatus:u16(22),
        negativeResult:u32(24),start:u32(28),finish:u32(32),callback:u32(36),callbackCount:u16(40),callbackErrors:u16(42)};
    assert(row.signature===signature&&row.vm&&row.generation&&!(row.status&1)&&(row.negativeStatus&1)&&row.negativeResult===1,
        'Identity or negative API failed: '+role);
    assert(row.callback&&row.callbackCount===160&&row.callbackErrors===0,'Callback state or identity failed: '+role);
    assert(u16(44)===3&&u16(46)===0&&u16(48)===1&&u16(50)===0,'Counted or cross-VM wait failed: '+role);
    assert(u64(52)>0n&&u64(60)>=u64(52)&&u16(68)<=15&&u16(70)===0,'PIC notification failed: '+role);
    return row;
}
function verifyReuse(pair){
    const b=guestFile('REUSE.BIN');
    assert(b.length===36&&b.toString('ascii',0,4)==='VRUS','Invalid reuse report');
    const row={vm:b.readUInt32LE(4),generation:b.readBigUInt64LE(8),oldGeneration:b.readBigUInt64LE(16),
        error:b.readUInt32LE(24),rejected:b.readUInt32LE(28),consumed:b.readUInt32LE(32)};
    const matches=pair.filter(item=>item.vm===row.vm&&item.generation===row.oldGeneration);
    assert(row.error===0&&matches.length===1&&row.generation>row.oldGeneration&&row.rejected===2&&row.consumed===1,
        'Handle reuse or stale generation rejection not proved');
    writeJson(runtime('vm-reuse.json'),wide(row));
}
function verify(){
    const b=guestFile('VMLOAD.BIN');
    assert(b.length>=12,'Truncated guest API result');
    const result={api:b.readUInt32LE(0),signature:b.readUInt32LE(4),vm:b.readUInt32LE(8),driver:hashFile(patch('NTVDM64.386'))};
    writeJson(runtime('vxd-result.json'),result);
    const observation=read(runtime('observer.txt')).toString('utf8');
    const exited=/^result=exited\r?$/m.test(observation);
    if(initializationFailure){
        const rollback=read(out('initialization-rollback.bin'));
        assert(rollback.length===4&&rollback.readUInt32LE()===1&&result.signature!==signature&&exited,
            'Initialization failure, IRQ rollback or Windows exit not proved');
        console.log('PASS injected initialization failure, guest rollback and host IRQ recovery');
        return;
    }
    assert(result.signature===signature&&result.vm,'VxD API identity did not pass');
    const pair=roles.map(verifyIdentity);
    writeJson(runtime('vm-pair.json'),pair.map(wide));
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
    await withPhysicalRuntimeStage(pkg,observer,observe,{freshPackageIdentity:true,retireOwnedUsers:true});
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
