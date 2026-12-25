import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';

const { MediaRoot, RunRoot, EarlyOnly } = fixtureOptions(['MediaRoot', 'RunRoot'], ['EarlyOnly']);
function inventory(dir) {
    const result = {};
    for (const name of fs.readdirSync(dir, { recursive: true })) {
        const file = path.join(dir, name);
        result[name.toLowerCase()] = fs.statSync(file).isDirectory() ? '/' : hashFile(file);
    }
    return result;
}
function patch(command, dir) {
    execFileSync(process.env.ComSpec, ['/d', '/c', command + '.CMD'], {
        cwd: path.join(repo, 'tools/win101-setup'), input: dir + '\r\n', stdio: 'pipe'
    });
}
function prepare(action, source, output) {
    execFileSync('cmake', ['-Daction=' + action, '-Dsource=' + source, '-Doutput=' + output,
        '-P', path.join(repo, 'tools/native-setup/media.cmake')], {stdio: 'pipe'});
}
const root = path.resolve(RunRoot);
fs.mkdirSync(root);
for (const name of ['ewin101','ewin203','ewin30','ewin31','pwin32','pwin95','pwin98','pwinme']) {
    const early = name === 'ewin101' || name === 'ewin203';
    if (EarlyOnly && !early) continue;
    const source = path.resolve(MediaRoot, name);
    const before = inventory(source);
    const work = fs.mkdtempSync(path.join(root, 'media-'));
    const kit = path.join(work, 'kit');
    const moved = path.join(work, 'other');
    const restored = path.join(work, 'restored');
    try {
        if (early) {
            fs.cpSync(source, kit, {recursive:true});
            patch('APPLY', kit);
            assert.throws(() => patch('APPLY', kit), {status:2});
        } else prepare('apply', source, kit);
        fs.renameSync(kit, moved);
        const files = inventory(moved);
        if (early) {
            const expected = ['mouse.drv','mouse.drv.bak','pehook16.exe','win.ini'];
            if (name === 'ewin203') expected.push('setup.inf');
            assert.deepEqual(Object.keys(files).filter(k => files[k] !== before[k]).sort(), expected.sort());
            assert.equal(files['mouse.drv.bak'], before['mouse.drv']);
            assert(!files['pehost.pif']);
            const checkEdit = (file, entry, addition) => {
                const text = dir => fs.readFileSync(path.join(dir, file), 'latin1');
                assert.equal(text(moved), text(source).replace(entry, entry + addition));
            };
            checkEdit('WIN.INI', name === 'ewin101' ? 'run=' : 'load=', 'PEHOOK16.EXE');
            if (name === 'ewin203') checkEdit('SETUP.INF', '[apps]\r\n', '\t(8:pehook16.exe)\r\n');
        }
        for (const file of ['setup.exe','command.com']) assert.equal(files[file], before[file]);
        for (const file of ['setup.cmd','win.cmd','setup.pif','autoexec.bat','config.sys'])
            assert.equal(files[file], before[file]);
        for (const file of early ? ['mouse.drv','pehook16.exe'] : ['insignia.386','mltitask.386'])
            assert.equal(files[file], hashFile(path.join(repo, 'assets/release', file)));
        if (name === 'ewin30') {
            const backup = path.join(moved, 'MOUSE.DRV.BAK');
            const saved = fs.readFileSync(backup);
            fs.appendFileSync(backup, 'x');
            assert.throws(() => prepare('restore', moved, restored), /Modified backup/);
            assert(!fs.existsSync(restored));
            fs.writeFileSync(backup, saved);
        }
        if (early) {
            fs.cpSync(moved, restored, {recursive:true});
            patch('UNAPPLY', restored);
        } else prepare('restore', moved, restored);
        assert.deepEqual(inventory(restored), before);
        assert.deepEqual(inventory(source), before);
        if (early) fs.renameSync(moved, path.join(root,name));
        else {
            const changes = fs.readFileSync(path.join(moved, 'PATCH/UNDO.TXT'), 'utf8');
            fs.writeFileSync(path.join(root, name + '.txt'), changes);
        }
        console.log(name, Object.keys(before).length, 'entries, restored');
    } finally {
        fs.rmSync(work, {recursive: true, force: true});
    }
}
