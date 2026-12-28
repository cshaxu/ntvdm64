import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, repo, writeJson } from '../../support/fixture-process.mjs';

export function prepareLfnPair(c, base, prompt, mouse=false) {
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
        const paths = [remote, path.join(remote, 'Directory check.txt'), prompt ?? '',
            mouse ? path.join(prompt, role + '.VMD') : ''];
        const data = Buffer.alloc(128 * paths.length);
        paths.forEach((value, i) => {
            assert(Buffer.byteLength(value) < 128, 'LFN path too long: ' + value);
            data.write(value, i * 128);
        });
        fs.writeFileSync(path.join(c, role + '.LFN'), data, { flag: 'wx' });
        fs.copyFileSync(path.join(repo, 'assets/test/LFN' + role + '.COM'), path.join(c, role + '.COM'));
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

export async function prepareWin95Files(folder, out) {
    fs.mkdirSync(folder);
    const build=await buildFixture(['x86','win95-lfncmp95'],{stdout:path.join(out,'lfn-build.log')});
    assert.equal(build.exit,0,'Failed to build the Win95 Win32 file witness');
    fs.copyFileSync(path.join(repo,'build/.ninja/fixtures-x86/win95-lfncmp95/LFNTEST.EXE'),path.join(folder,'LFNTEST.EXE'));
}

export function verifyWin95Files(patch, folder, out) {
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
    const volume = { passed: true, serial: stat(27) };
    assert.deepEqual([stat(28), stat(29), stat(30), stat(31)], [0, 0, 65566, 1],
        `Guest LFN regression failed at stage ${stat(28)}, error ${stat(29)}`);
    const expected = Buffer.from(Array.from({ length: 65573 }, (_, i) => (i * 31 + 7) & 255));
    assert.deepEqual(fs.readFileSync(path.join(folder, 'LFRSRC.BIN')), expected);
    assert.deepEqual(fs.readFileSync(path.join(folder, 'LFRCOPY.BIN')), expected.subarray(3, -4));
    assert(fs.readdirSync(folder).includes('Sample directory'));
    // Win95's VFAT checks both names. Host short names belong to a different volume.
    assert.deepEqual(fs.readFileSync(path.join(folder, 'Sample directory', 'witness.bin')), Buffer.from('LFN-data'));
    assert(!fs.existsSync(path.join(folder, '!$LFR$.TMP')));
    assert(!fs.existsSync(path.join(folder, 'LFN delete witness.tmp')));
    const regressions = { mappedSourceBytes: stat(30), renamedShortPath: true, singleFileDelete: true };
    const name = 'Long filename test.tmp';
    assert(fs.readdirSync(folder).includes(name), 'Host did not receive the exact long file name');
    assert.deepEqual(fs.readFileSync(path.join(folder, name)), Buffer.from('LFN-data'), 'Wrong long file contents');
    writeJson(path.join(out, 'win95-lfn.json'), { name, volume, regressions });
}
