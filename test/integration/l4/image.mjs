import { moduleClosure, treeDigest } from '../../support/proof.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashBytes, hashFile, repo, writeJson } from '../../support/fixture-process.mjs';
import { workRoot, testRoot, withScratchDirectory, checkedPath, identity } from '../../support/output-path.mjs';
import { win3Archive } from '../boot-media/verify-media.mjs';
import { drivers } from './setup.mjs';
import { testMedia } from '../../support/test-media.mjs';

const digest = data=>hashBytes(Buffer.from(JSON.stringify(data)));

const local = file=>path.resolve(import.meta.dirname,file);

// Installation inputs are shared across versions at batch admission.
function readInput(view,file,hash=hashFile) {
    if (!view.has(file)) view.set(file,{digest:hash(file)});
    return view.get(file).digest.toUpperCase();
}

function moduleKey(entries, sources, details, view) {
    try {
        for (const file of moduleClosure(entries.map(local),[],view)) sources.add(file);
        sources.add(local('register.mjs'));
        return digest([process.version,process.arch,process.execPath,...details,
            ...Array.from(sources,f=>[f,readInput(view,f)])]);
    } catch(error) {
        console.warn('Unresolved L4 proof inputs',error.message);
    }
}

function fingerprint({release,sourceRuntime,observer},v,view) {
    const sources=new Set([win3Archive(v),win3Archive('32'),observer]);
    const add=(base,...leaves)=>leaves.forEach(leaf=>sources.add(path.resolve(base,leaf)));
    if (v === '31') add(repo,'assets/setups/MIDIMAP.CFG');
    const kernel = ['IO.SYS','MSDOS.SYS','COMMAND.COM'].map(file=>readInput(view,path.join(testMedia('msdos622'),file)));
    add(repo,'tools/build/guest-media.json');
    add(repo,'assets/test/dos/END.COM','tools/windows-setup/APPLY.CMD','tools/windows-setup/UNAPPLY.CMD');
    add(repo,'assets/test/host/console-live-snapshot.exe');
    add(path.dirname(observer),'mouse-tools/surface.exe','mouse-tools/probe.exe',
        'mouse-tools/mouse-hook.dll');
    add(path.join(release,'addon.drivers'),...drivers);
    add(path.join(release,'addon.vdmboot'),'VDMBOOT.COM','VDMFAT.DLL');
    // APPLY resolves its tools beside the repository, irrespective of the boot candidate.
    add(path.join(repo,'assets/release/addon.tools'),'INI.EXE','SZDD.EXE');
    const product=readInput(view,sourceRuntime,root=>treeDigest(root,undefined,view));
    return moduleKey(['guest.mjs'],sources,[product,kernel],view);
}

export function prepareImage(context,v,guest,initial) {
    const inputs=fingerprint(context,v,initial);
    const dir=checkedPath(path.join(testRoot('L4'),'proofs',v),{mkdir:true});
    const disk=checkedPath(path.join(workRoot,'w'+v+'c'));
    const proof=checkedPath(path.join(dir,'proof.json'));
    const id='setup-'+v;
    const existing=fs.existsSync(disk);
    const reuse=existing && inputs && fs.existsSync(proof) &&
        fs.readFileSync(proof,'utf8')===JSON.stringify({inputs,owner:identity(disk)},null,2)+'\n';
    async function ensure() {
        if (reuse) return console.log('L4 reuse',v,disk);
        context.markCold('L4');
        if (existing) fs.renameSync(disk,checkedPath(context.report(id+'-stale')));
        fs.mkdirSync(disk);
        const kit=path.basename(win3Archive(v),'.zip');
        await withScratchDirectory(kit, () => guest(id,'--dos-root',testMedia('msdos622'),
            '--drive-root',disk), workRoot, true);
        if(inputs) writeJson(proof,{inputs,owner:identity(disk)});
        console.log('L4 installed',v,disk);
    }
    return {disk,ensure,pendingBytes:reuse ? 0 : fs.statSync(win3Archive(v)).size};
}
