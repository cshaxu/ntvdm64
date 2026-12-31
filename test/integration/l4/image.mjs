import { moduleInputs, treeDigest as diskHash } from '../../support/proof.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { current, checkedPath, identity } from '../../support/output-path.mjs';
import { win3Archive } from '../boot-media/verify-media.mjs';
import { drivers } from './setup.mjs';
import { testMedia } from '../../support/test-media.mjs';

const digest = data=>hashBytes(Buffer.from(JSON.stringify(data)));

function fingerprint({release,sourceRuntime,observer},v,runtime,inputs=new Map()) {
    // Only immutable inputs share the initial batch snapshot. Recheck each real install independently.
    function readInput(file, hash=hashFile) {
        if (!inputs.has(file)) inputs.set(file,hash(file));
        return inputs.get(file);
    }
    const sources=new Set([win3Archive(v),win3Archive('32'),observer]);
    const add=(base,...leaves)=>leaves.forEach(leaf=>sources.add(path.resolve(base,leaf)));
    if (v === '31') add(repo,'assets/setups/MIDIMAP.CFG');
    const kernel = ['IO.SYS','MSDOS.SYS','COMMAND.COM'].map(file=>readInput(path.join(testMedia('msdos622'),file)));
    add(import.meta.dirname,'register.mjs');
    add(repo,'assets/test/dos/END.COM','tools/win3x-setup/APPLY.CMD','tools/win3x-setup/UNAPPLY.CMD');
    add(repo,'assets/test/host/console-live-snapshot.exe');
    add(path.dirname(observer),'mouse-tools/surface.exe','mouse-tools/probe.exe',
        'mouse-tools/mouse-hook.dll');
    add(release,...drivers,'VDMBOOT.COM','VDMFAT.DLL');
    // APPLY resolves its tools beside the repository, irrespective of the boot candidate.
    add(path.join(repo,'assets/release'),...drivers,'HASH.EXE','INI.EXE','SZDD.EXE');
    add(path.join(process.env.SystemRoot,'System32'),'xcopy.exe','expand.exe','WindowsPowerShell/v1.0/powershell.exe');
    sources.add(process.env.ComSpec);
    for(const file of moduleInputs(import.meta.filename,path.join(import.meta.dirname,'guest.mjs'))) sources.add(file);
    const product=readInput(sourceRuntime,root=>diskHash(root,runtime));
    return digest([process.version,process.arch,product,kernel,...Array.from(sources,f=>[f,readInput(f)])]);
}

// The suite already owns the root. Publish only a complete and verified installation.
// Every consumer boots a private copy. Failure in one mode cannot poison another.
export function prepareImage(context,v,guest,relocate,{runtime,initial}) {
    // Snapshot the product at registration, before any guest can create temporary profiles.
    const inputs=fingerprint(context,v,runtime,initial);
    const dir=checkedPath(path.join(current,'win3-proofs',v),{mkdir:true});
    const disk=checkedPath(path.join(dir,'installed'));
    const proof=checkedPath(path.join(dir,'proof.json'));
    let contents,owner,fresh;
    // Installation migration reads a verified, immutable tree. A tool-only
    // change must rerun migration without invalidating the retail installation.
    async function migrate(kind) {
        const stamp=checkedPath(path.join(dir,'relocation.json'));
        const inputs=()=>digest([kind,contents,owner,process.version,process.arch,dir,
            ...['WINPATH','REG','LNK','GRP','PIF','INI'].map(tool=>hashFile(path.join(context.release,tool+'.EXE'))),
            ...['register.mjs','../boot-media/register-shared.mjs','../tools/win-path/verify-relocation.mjs',
                '../../support/fixture-process.mjs','../../support/output-path.mjs','../../support/addon-format-evidence.mjs',
                '../../support/integration-process.mjs'].map(file=>hashFile(path.resolve(import.meta.dirname,file)))]);
        const key=inputs();
        const reuse=!fresh && fs.existsSync(stamp) && fs.readFileSync(stamp,'utf8')===JSON.stringify({key},null,2)+'\n';
        if(!reuse) {
            if(fs.existsSync(stamp)) fs.unlinkSync(stamp);
            await relocate(kind,'--source',path.join(disk,'WINDOWS'));
            assert.equal(inputs(),key,'Changed relocation inputs');
            check();
            writeJson(stamp,{key});
        }
        console.log('L4 migration',v,reuse?'verified':'executed');
    }
    const check=()=>{
        assert.equal(identity(checkedPath(disk)),owner);
        assert.equal(diskHash(disk),contents,'Installation was modified by a reader');
    };
    async function ensure() {
        const started=performance.now();
        const id='setup-'+v;
        fresh=true;
        if(fs.existsSync(disk)) {
            owner=identity(disk);
            contents=diskHash(disk);
            const match=JSON.stringify({inputs,owner,contents},null,2)+'\n';
            fresh=!fs.existsSync(proof)||fs.readFileSync(proof,'utf8')!==match;
            if(fresh) fs.renameSync(disk,checkedPath(context.report(id+'-stale')));
        }
        if(fresh) {
            context.markCold('L4');
            await guest(id,'--dos-root',testMedia('msdos622'));
            const candidate=checkedPath(path.join(context.report(id),'disk'));
            assert.equal(fingerprint(context,v,runtime),inputs,'Changed SETUP inputs');
            contents=diskHash(candidate);
            owner=identity(candidate);
            fs.renameSync(candidate,disk);
            writeJson(proof,{inputs,owner,contents});
        }
        const elapsed=Math.round(performance.now()-started);
        console.log('L4 setup',v,fresh?'installed':'verified',elapsed);
    }
    return {disk,ensure,check,migrate};
}
