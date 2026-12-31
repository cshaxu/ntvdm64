import { moduleClosure, toolIdentity, treeDigest as diskHash } from '../../support/proof.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { current, checkedPath, identity } from '../../support/output-path.mjs';
import { win3Archive } from '../boot-media/verify-media.mjs';
import { drivers } from './setup.mjs';
import { testMedia } from '../../support/test-media.mjs';

const digest = data=>hashBytes(Buffer.from(JSON.stringify(data)));

const local = file=>path.resolve(import.meta.dirname,file);

// Registration and retirement each share their own immutable input view.
function readInput(view,file,hash=hashFile) {
    if (!view.has(file)) view.set(file,{digest:hash(file)});
    return view.get(file).digest.toUpperCase();
}

// Only complete closures may publish proofs. An unresolved dependency
// forces real execution, without bypassing installed-disk checks.
function moduleKey(entries, sources, details, {excluded=[], view=new Map(), tools=[]}={}) {
    try {
        for (const file of moduleClosure(entries.map(local),excluded,view)) sources.add(file);
        sources.add(local('register.mjs'));
        const identities=[process.execPath,...tools].map(toolIdentity);
        return digest([process.version,process.arch,identities,...details,
            ...Array.from(sources,f=>[f,readInput(view,f)])]);
    } catch(error) {
        console.warn('Unresolved L4 proof inputs',error.message);
    }
}

function fingerprint({release,sourceRuntime,observer},v,runtime,view=new Map()) {
    const sources=new Set([win3Archive(v),win3Archive('32'),observer]);
    const add=(base,...leaves)=>leaves.forEach(leaf=>sources.add(path.resolve(base,leaf)));
    if (v === '31') add(repo,'assets/setups/MIDIMAP.CFG');
    const kernel = ['IO.SYS','MSDOS.SYS','COMMAND.COM'].map(file=>readInput(view,path.join(testMedia('msdos622'),file)));
    add(repo,'tools/build/guest-media.json');
    add(repo,'assets/test/dos/END.COM','tools/win3x-setup/APPLY.CMD','tools/win3x-setup/UNAPPLY.CMD');
    add(repo,'assets/test/host/console-live-snapshot.exe');
    add(path.dirname(observer),'mouse-tools/surface.exe','mouse-tools/probe.exe',
        'mouse-tools/mouse-hook.dll');
    add(release,...drivers,'VDMBOOT.COM','VDMFAT.DLL');
    // APPLY resolves its tools beside the repository, irrespective of the boot candidate.
    add(path.join(repo,'assets/release'),...drivers,'HASH.EXE','INI.EXE','SZDD.EXE');
    const tools=['xcopy.exe','fc.exe','expand.exe','WindowsPowerShell/v1.0/powershell.exe']
        .map(file=>path.join(process.env.SystemRoot,'System32',file));
    tools.push(process.env.ComSpec);
    const product=readInput(view,sourceRuntime,root=>diskHash(root,runtime,view));
    // The guest imports modes only with --installed, never during SETUP.
    return moduleKey(['image.mjs','guest.mjs'],sources,[product,kernel],{excluded:[local('modes.mjs')],view,tools});
}

// The suite already owns the root. Publish only a complete and verified installation.
// Every consumer boots a private copy. Failure in one mode cannot poison another.
export function prepareImage(context,v,guest,relocate,{runtime,initial}) {
    // Snapshot the product at registration, before any guest can create temporary profiles.
    const inputs=fingerprint(context,v,runtime,initial);
    const dir=checkedPath(path.join(current,'win3-proofs',v),{mkdir:true});
    const disk=checkedPath(path.join(dir,'installed'));
    const proof=checkedPath(path.join(dir,'proof.json'));
    let contents,owner,fresh,migration;
    function installedDigest(root) {
        const started=performance.now();
        const hash=diskHash(root);
        if(process.env.NTVDM_TRACE_ENTRY) console.log('L4 installed digest', v, Math.round(performance.now()-started));
        return hash;
    }
    // Installation migration reads a verified, immutable tree. A tool-only
    // change must rerun migration without invalidating the retail installation.
    async function migrate(kind) {
        const stamp=checkedPath(path.join(dir,'relocation.json'));
        const inputs=view=>moduleKey(['../boot-media/register-shared.mjs','../tools/win-path/verify-relocation.mjs'],
            new Set(['WINPATH','REG','LNK','GRP','PIF','INI'].map(tool=>path.join(context.release,tool+'.EXE'))),
            [kind,contents,owner,dir],{view});
        const key=inputs(initial);
        const reuse=key && !fresh && fs.existsSync(stamp) && fs.readFileSync(stamp,'utf8')===JSON.stringify({key},null,2)+'\n';
        if(!reuse) {
            if(fs.existsSync(stamp)) fs.unlinkSync(stamp);
            await relocate(kind,'--source',path.join(disk,'WINDOWS'));
            migration={inputs,key,stamp};
        }
        console.log('L4 migration',v,reuse?'verified':'executed');
    }
    const check=()=>{
        assert.equal(identity(checkedPath(disk)),owner);
        assert.equal(installedDigest(disk),contents,'Installation was modified by a reader');
    };
    function verify(view) {
        if (fresh) assert.equal(fingerprint(context,v,runtime,view),inputs,'Changed SETUP inputs');
        if (migration) assert.equal(migration.inputs(view),migration.key,'Changed relocation inputs');
    }
    function publish() {
        if (fresh && inputs) writeJson(proof,{inputs,owner,contents});
        if (migration?.key) writeJson(migration.stamp,{key:migration.key});
    };
    async function ensure() {
        const started=performance.now();
        const id='setup-'+v;
        fresh=true;
        if(fs.existsSync(disk)) {
            owner=identity(disk);
            contents=installedDigest(disk);
            const match=JSON.stringify({inputs,owner,contents},null,2)+'\n';
            fresh=!inputs||!fs.existsSync(proof)||fs.readFileSync(proof,'utf8')!==match;
            if(fresh) fs.renameSync(disk,checkedPath(context.report(id+'-stale')));
        }
        if(fresh) {
            context.markCold('L4');
            await guest(id,'--dos-root',testMedia('msdos622'));
            const candidate=checkedPath(path.join(context.report(id),'disk'));
            fs.rmSync(proof,{force:true});
            contents=installedDigest(candidate);
            owner=identity(candidate);
            fs.renameSync(candidate,disk);
        }
        const elapsed=Math.round(performance.now()-started);
        console.log('L4 setup',v,fresh?'installed':'verified',elapsed);
    }
    const pendingBytes = fs.existsSync(disk) ? 0 : fs.statSync(win3Archive(v)).size;
    return {disk,ensure,check,migrate,verify,publish,pendingBytes};
}
