import assert from 'node:assert/strict';
import { execFileSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { inventory } from '../tools/setup/media-inventory.mjs';
import { checkedPath } from '../../support/output-path.mjs';
import os from 'node:os';
import { moduleClosure, toolIdentity, inputProofKey, loadProof } from '../../support/proof.mjs';

function sampleFiles(v) {
    const labels = v==='101' ? ['SETUP.LBL','DISK1','DISK2','DISK3','DISK4','DISK5'] : ['SETUP.INF'];
    return [...labels,'SETUP.EXE','KERNEL.EXE','USER.EXE','GDI.EXE','MOUSE.DRV'];
}

// Only the synthetic RUN16 fixture is reusable. The primary lease extracts
// fresh media and supplies the exact sample before it patches the real kit.
export function scriptKey(domain, v, work, nodeExe, before, original) {
    const {env} = process;
    const system = path.join(env.SystemRoot, 'System32');
    const environment = Object.fromEntries(Object.keys(env).sort().filter(k =>
        /^(ComSpec|SystemRoot|WinDir|Path|PathExt|TEMP|TMP|TMPDIR|RUN16|COPYCMD|NoDefaultCurrentDirectoryInExePath|NODE_.*)$/i.test(k)
    ).map(k => [k, env[k]]));
    const {type,bsize} = fs.statfsSync(work);
    const view = new Map();
    const tools = [nodeExe, env.ComSpec, path.join(system,'fc.exe'), path.join(system,'where.exe')];
    const archive = path.join(repo, 'assets/setups/ewin'+v+'.zip');
    if (original) view.set(archive, {digest:original.toLowerCase()});
    const sample = sampleFiles(v).map(name => {
        if (before) return [name, before[name.toLowerCase()]];
        const file = path.join(work, 'm', name);
        assert(fs.lstatSync(file).isFile() && fs.realpathSync.native(file).toLowerCase() === file.toLowerCase());
        return [name, hashFile(file)];
    });
    assert(sample.every(([,hash]) => /^[A-F0-9]{64}$/.test(hash)));
    return inputProofKey(domain, [v,work,process.cwd(),os.version(),os.release(),os.userInfo().username,
        fs.statSync(work).dev,type,bsize,environment,sample,tools.map(toolIdentity)], [
        ...moduleClosure([import.meta.filename, path.join(import.meta.dirname,'setup-contracts.mjs'),
            path.join(import.meta.dirname,'register.mjs')], [], view),
        'test.ini', 'tools/audit/Invoke-ProductVerification.mjs',
        'tools/win'+v+'-setup', 'tools/common/ph16hlpr.cmd',archive,
        ...['MOUSE.DRV','PEHOOK16.EXE','PIF.EXE','HASH.EXE','INI.EXE','SETVER.EXE'].map(f=>'assets/release/'+f)
    ], view);
}

export function prepareEarlyMedia(version, dir, workRoot) {
    assert(['101', '203'].includes(version));
    const media = checkedPath(dir);
    assert(!fs.existsSync(media), 'Expected a new Windows setup media directory');
    const folder = 'ewin' + version;
    const archive = path.join(repo, 'assets/setups', folder + '.zip');
    const tool = path.join(repo, 'tools', 'win' + version + '-setup');
    const patch = (command, target) => execFileSync(process.env.ComSpec, ['/d', '/c', command + '.CMD'], {
        cwd: tool, input: target + '\r\n\r\n', timeout: 60000
    });
    // The version already owns an empty case directory. Extract its one
    // named ZIP member directly into the final installation medium.
    assert.equal(path.basename(media).toLowerCase(),folder);
    const original = hashFile(archive);
    execFileSync('tar.exe', ['-xf', archive, '--', folder], { cwd: path.dirname(media), timeout: 15000 });
    const before = inventory(media);
    assert(before['setup.exe'] && before['mouse.drv']);
    const domain = 'early-windows/scripts/' + version;
    let reuse = false;
    try { reuse = loadProof(scriptKey(domain,version,workRoot,process.execPath,before,original)) === version; }
    catch (error) { console.warn('Unresolved script inputs',version,error.message); }
    if (!reuse) {
        const sample = path.join(workRoot,'m');
        fs.mkdirSync(sample);
        for (const file of sampleFiles(version))
            fs.copyFileSync(path.join(media,file),path.join(sample,file),fs.constants.COPYFILE_EXCL);
    }
    console.log(reuse ? 'scripts-reused' : 'media-ready');
    const release = path.join(repo, 'assets/release');
    const expected = {...before, 'mouse.drv':hashFile(path.join(release,'MOUSE.DRV')),
        'mouse.drv.bak':before['mouse.drv'], patch:'/'};
    for (const [dir, files] of [
        [tool, ['SETUP.CMD','WIN.CMD']],
        [path.join(repo,'tools/common'), ['ph16hlpr.cmd']],
        [release, ['PEHOOK16.EXE','PIF.EXE','SETVER.EXE','HASH.EXE','INI.EXE']]
    ]) for (const file of files)
        expected[path.join('patch',file.toLowerCase())]=hashFile(path.join(dir,file));
    assert(!before.patch && !before['mouse.drv.bak']);
    assert.notEqual(before['mouse.drv'],expected['mouse.drv']);
    patch('APPLY', media);
    assert.deepEqual(inventory(media), expected);
    // Exercise reversal on the actual install media after SETUP has exited.
    assert.equal(hashFile(archive), original);
    return () => {
        patch('UNAPPLY', media);
        assert.deepEqual(inventory(media), before);
    };
}
