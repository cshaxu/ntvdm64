import assert from 'node:assert/strict';
import { execFileSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { inventory } from '../tools/setup/media-inventory.mjs';
import { checkedPath } from '../../support/output-path.mjs';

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
    // Script failure paths need only the original files checked by APPLY.
    const sample = path.join(workRoot, 'm');
    fs.mkdirSync(sample);
    const labels = version==='101' ? ['SETUP.LBL','DISK1','DISK2','DISK3','DISK4','DISK5'] : ['SETUP.INF'];
    for (const file of [...labels,'SETUP.EXE','KERNEL.EXE','USER.EXE','GDI.EXE','MOUSE.DRV'])
        fs.copyFileSync(path.join(media,file),path.join(sample,file),fs.constants.COPYFILE_EXCL);
    if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',version,'media-ready sent ms',Date.now());
    console.log('media-ready');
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
