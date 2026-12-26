import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { repo } from '../../support/fixture-process.mjs';

export function prepareLfnPair(c, base, prompt) {
    for(const role of ['A','B']) {
        const value=role.charCodeAt(0);
        for(const ext of ['END','RDY','COM'])assert(!fs.existsSync(path.join(c,role+'.'+ext)));
        const local=path.join(c,'V'+role), remote=path.join(base,'V'+role);
        fs.mkdirSync(local);
        fs.mkdirSync(remote);
        fs.mkdirSync(path.join(remote,'Long Subdirectory'));
        fs.writeFileSync(path.join(remote,'FILENAME.TXT'),Buffer.of(33));
        fs.writeFileSync(path.join(remote,'\u2553\u2568\u256c\u2500 filename.txt'),Buffer.of(value+23));
        ['OWN.TXT','FilenameBeyond83.txt','Directory check.txt','中文 filename.txt','Long Subdirectory/Directory check.txt']
            .forEach((file,i)=>fs.writeFileSync(path.join(remote,file),Buffer.of(value+2*i)));
        fs.writeFileSync(path.join(local,'Directory check.txt'),Buffer.of(value+10));
        execFileSync('nasm',['-f','bin',"-DSELF='"+role+"'","-DPEER='"+(role==='A'?'B':'A')+"'",
            "-DBASE='"+base+"'",...(prompt?["-DPROMPT='"+prompt+"'"]:[]),'-o',path.join(c,role+'.COM'),path.join(repo,'test/integration/vdmboot/lfn-pair.asm')]);
    }
}

export function pairDone(c,logs) {
    const done=['A.END','B.END'].map(file=>path.join(c,file));
    if(!done.every(file=>fs.existsSync(file)&&fs.statSync(file).size===32))return false;
    const ids=done.map(file=>{
        const data=fs.readFileSync(file);
        fs.writeFileSync(path.join(logs,path.basename(file)),data);
        console.log(path.basename(file),data.toString('hex'));
        assert.equal(data.readUInt16LE(2),936);
        return data.readUInt16LE();
    });
    assert(ids[0] && ids[1] && ids[0]!==ids[1]);
    for(const file of done) {
        const data=fs.readFileSync(file);
        const role=path.basename(file)[0], dir=path.join(path.dirname(c),'V'+role);
        assert.equal(data.readUInt16LE(28),2,file+' missing file');
        assert.equal(data.readUInt16LE(30),0,file+' update');
        assert.deepEqual(fs.readFileSync(path.join(dir,'\u4e2d\u6587 filename.txt')),Buffer.of(role.charCodeAt(0)));
        assert.deepEqual(fs.readFileSync(path.join(dir,'\u2553\u2568\u256c\u2500 filename.txt')),Buffer.of(role.charCodeAt(0)+23));
        [4,0,2,4,4,6,8,10].forEach((offset,i)=>{
            assert.equal(data.readUInt16LE(5+3*i),0,file+' open '+i+' CP '+data.readUInt16LE(2));
            assert.equal(data[4+3*i],path.basename(file).charCodeAt(0)+offset,file+' data '+i);
        });
    }
    return true;
}
