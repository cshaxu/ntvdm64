import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';

export function prepareLfnPair(c, base, prompt, mouse=false) {
    for(const role of ['A','B']) {
        const value=role.charCodeAt(0);
        // Each VM waits for the other VM's current readiness and publishes by rename.
        for(const ext of ['END','RDY'])fs.rmSync(path.join(c,role+'.'+ext),{force:true});
        const local=path.join(c,'V'+role), remote=path.join(base,'V'+role);
        fs.mkdirSync(local,{recursive:true});
        fs.mkdirSync(remote);
        fs.mkdirSync(path.join(remote,'Long Subdirectory'));
        fs.writeFileSync(path.join(remote,'FILENAME.TXT'),Buffer.of(33));
        fs.writeFileSync(path.join(remote,'\u2553\u2568\u256c\u2500 filename.txt'),Buffer.of(value+23));
        ['OWN.TXT','FilenameBeyond83.txt','Directory check.txt','中文 filename.txt','Long Subdirectory/Directory check.txt']
            .forEach((file,i)=>fs.writeFileSync(path.join(remote,file),Buffer.of(value+2*i)));
        fs.writeFileSync(path.join(local,'Directory check.txt'),Buffer.of(value+10));
        const paths = [remote, path.join(remote, 'Directory check.txt'), prompt ?? '',
            mouse ? path.join(prompt, role + '.VMD') : ''];
        const data = Buffer.alloc(128 * paths.length);
        paths.forEach((value, i) => {
            assert(Buffer.byteLength(value) < 128, 'LFN path too long: ' + value);
            data.write(value, i * 128);
        });
        fs.writeFileSync(path.join(c, role + '.LFN'), data);
        fs.copyFileSync(path.join(repo, 'assets/test/dos/LFN' + role + '.COM'), path.join(c, role + '.COM'));
    }
}

export function pairDone(c, base) {
    // The installation observer can arrive before either VM has closed its receipt.
    const ids=[];
    for(const role of ['A','B']){
        const file=path.join(c,role+'.END'), dir=path.join(base,'V'+role);
        let data;
        try { data=fs.readFileSync(file); }
        catch(error){ if(error.code==='ENOENT')return false; throw error; }
        if(data.length!==32)return false;
        assert.equal(data.readUInt16LE(2),936);
        assert.equal(data.readUInt16LE(28),2,file+' missing file');
        assert.equal(data.readUInt16LE(30),0,file+' update');
        assert.deepEqual(fs.readFileSync(path.join(dir,'\u4e2d\u6587 filename.txt')),Buffer.of(role.charCodeAt(0)));
        assert.deepEqual(fs.readFileSync(path.join(dir,'\u2553\u2568\u256c\u2500 filename.txt')),Buffer.of(role.charCodeAt(0)+23));
        [4,0,2,4,4,6,8,10].forEach((offset,i)=>{
            assert.equal(data.readUInt16LE(5+3*i),0,file+' open '+i+' CP '+data.readUInt16LE(2));
            assert.equal(data[4+3*i],role.charCodeAt(0)+offset,file+' data '+i);
        });
        ids.push(data.readUInt16LE());
    }
    assert(ids[0] && ids[1] && ids[0]!==ids[1]);
    return true;
}

export function prepareWin95Files(folder) {
    // LFNCMP95 uses CREATE_NEW and an initially absent LFS.DON signal.
    fs.rmSync(folder,{recursive:true,force:true});
    fs.mkdirSync(folder);
    fs.copyFileSync(path.join(repo,'assets/test/host/LFNCMP95.EXE'),path.join(folder,'LFNTEST.EXE'));
}

export function verifyWin95Files(patch, folder) {
    for(const role of ['A','B']){
        const instance=fs.readFileSync(path.join(patch,role+'.VMD'));
        assert.equal(instance.length,8,'Incomplete DOS mouse instance receipt');
        assert.deepEqual([instance.readUInt16LE(0),instance.readUInt16LE(2),instance.readUInt16LE(6)],
            [1,0,0],'INSIGNIA mouse instance or callback query failed');
        assert(instance.readUInt16LE(4)>0&&instance.readUInt16LE(4)<0xa000,'Invalid callback segment');
    }
    const lfn = fs.readFileSync(path.join(folder, 'LFS.DON'));
    assert.equal(lfn.length, 128, 'Incomplete Win95 long filename receipt');
    const stat = index => lfn.readUInt32LE(index * 4);
    assert.equal(stat(24) & 0xffff, 4, 'The Win32 fixture did not execute inside Win95');
    assert.equal(stat(20), 1, 'Win32 file operations failed: '+stat(21)+' at '+stat(28)+' error '+stat(29));
    assert.equal(stat(25), 1, `Win95 volume query failed: ${stat(26)}`);
    assert.deepEqual([stat(28), stat(29), stat(30), stat(31)], [0, 0, 65566, 1],
        `Guest LFN regression failed at stage ${stat(28)}, error ${stat(29)}`);
    const expected = Buffer.from(Array.from({ length: 65573 }, (_, i) => (i * 31 + 7) & 255));
    assert.deepEqual(fs.readFileSync(path.join(folder, 'LFRSRC.BIN')), expected);
    assert.deepEqual(fs.readFileSync(path.join(folder, 'LFRCOPY.BIN')), expected.subarray(3, -4));
    const names=fs.readdirSync(folder);
    assert(names.includes('Sample directory'));
    // Win95's VFAT checks both names. Host short names belong to a different volume.
    assert.deepEqual(fs.readFileSync(path.join(folder, 'Sample directory', 'witness.bin')), Buffer.from('LFN-data'));
    assert(!fs.existsSync(path.join(folder, '!$LFR$.TMP')));
    assert(!fs.existsSync(path.join(folder, 'LFN delete witness.tmp')));
    const name = 'Long filename test.tmp';
    assert(names.includes(name), 'Host did not receive the exact long file name');
    assert.deepEqual(fs.readFileSync(path.join(folder, name)), Buffer.from('LFN-data'), 'Wrong long file contents');
    console.log('Win95 LFN verified',name,'volume',stat(27),'mapped bytes',stat(30));
}
