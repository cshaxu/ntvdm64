import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo } from '../../../support/fixture-process.mjs';
import { inventory } from './media-inventory.mjs';
import { checkedPath } from '../../../support/output-path.mjs';

export function prepareEarlyMedia(version, dir) {
    assert(['101', '203'].includes(version));
    const media = checkedPath(dir);
    assert(!fs.existsSync(media), 'Expected a new Windows setup media directory');
    const folder = 'ewin' + version;
    const archive = path.join(repo, 'assets/setups', folder + '.zip');
    const tool = path.join(repo, 'tools', 'win' + version + '-setup');
    const patch = (command, target) => execFileSync(process.env.ComSpec, ['/d', '/c', command + '.CMD'], {
        cwd: tool, input: target + '\r\n\r\n', windowsHide: true, timeout: 60000
    });
    const work = fs.mkdtempSync(path.join(path.dirname(media), 'media-'));
    try {
        const source = path.join(work, folder), kit = path.join(work, 'kit'), restored = path.join(work, 'restored');
        execFileSync('tar.exe', ['-xf', archive, '--', folder], { cwd: work, windowsHide: true, timeout: 15000 });
        const before = inventory(source);
        assert(before['setup.exe'] && before['mouse.drv']);
        fs.cpSync(source, kit, { recursive: true });
        patch('APPLY', kit);
        const once = inventory(kit);
        patch('APPLY', kit);
        assert.deepEqual(inventory(kit), once);
        fs.renameSync(kit, media);
        const files = inventory(media);
        const additions = ['mouse.drv', 'mouse.drv.bak', 'patch',
            ...['setup.cmd','win.cmd','ph16hlpr.cmd','pehook16.exe','pif.exe','setver.exe','hash.exe','ini.exe']
                .map(file => path.join('patch', file))];
        assert.deepEqual(Object.keys(files).filter(k => files[k] !== before[k]).sort(), additions.sort());
        assert.equal(files['mouse.drv.bak'], before['mouse.drv']);
        assert.equal(files['mouse.drv'], hashFile(path.join(repo, 'assets/release/MOUSE.DRV')));
        assert.equal(files[path.join('patch', 'pehook16.exe')], hashFile(path.join(repo, 'assets/release/PEHOOK16.EXE')));
        assert.equal(files[path.join('patch', 'setup.cmd')], hashFile(path.join(tool, 'SETUP.CMD')));
        for (const file of ['setup.exe','command.com','setup.cmd','win.cmd','setup.pif','autoexec.bat','config.sys'])
            assert.equal(files[file], before[file]);
        fs.cpSync(media, restored, { recursive: true });
        patch('UNAPPLY', restored);
        assert.deepEqual(inventory(restored), before);
        assert.deepEqual(inventory(source), before);
        return media;
    } finally {
        fs.rmSync(work, { recursive: true, force: true });
    }
}
