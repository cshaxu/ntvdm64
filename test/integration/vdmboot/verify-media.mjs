import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';

const { MediaRoot, RunRoot } = fixtureOptions(['MediaRoot', 'RunRoot']);
function inventory(dir) {
    const result = {};
    for (const name of fs.readdirSync(dir, { recursive: true })) {
        const file = path.join(dir, name);
        result[name.toLowerCase()] = fs.statSync(file).isDirectory() ? '/' : hashFile(file);
    }
    return result;
}
function prepare(action, source, output) {
    execFileSync('cmake', ['-Daction=' + action, '-Dsource=' + source, '-Doutput=' + output,
        '-P', path.join(repo, 'tools/native-setup/media.cmake')], {stdio: 'pipe'});
}
const root = path.resolve(RunRoot);
fs.mkdirSync(root);
for (const name of ['ewin101','ewin203','ewin30','ewin31','pwin32','pwin95','pwin98','pwinme']) {
    const source = path.join(MediaRoot, name);
    const before = inventory(source);
    const work = fs.mkdtempSync(path.join(root, 'media-'));
    const kit = path.join(work, 'kit');
    const moved = path.join(work, 'other');
    const restored = path.join(work, 'restored');
    try {
        prepare('apply', source, kit);
        fs.renameSync(kit, moved);
        const files = inventory(moved);
        if (name === 'ewin101' || name === 'ewin203') {
            assert(!files['pehost.pif']);
            const ini = fs.readFileSync(path.join(moved,'WIN.INI'),'latin1');
            assert.match(ini,name === 'ewin101' ? /^\s*run=PEHOOK16\.EXE\s*$/im : /^\s*load=PEHOOK16\.EXE\s*$/im);
            if (name === 'ewin203') {
                const inf = fs.readFileSync(path.join(moved,'SETUP.INF'),'latin1');
                assert.match(inf,/8:pehook16\.exe/i);
                assert.doesNotMatch(inf,/pehost\.pif/i);
            }
        }
        for (const file of ['setup.exe','command.com']) assert.equal(files[file], before[file]);
        for (const file of ['setup.cmd','win.cmd','setup.pif','autoexec.bat','config.sys'])
            assert.equal(files[file], before[file]);
        for (const file of name === 'ewin101' || name === 'ewin203' ? ['pehook16.exe'] : ['insignia.386','mltitask.386'])
            assert.equal(files[file], hashFile(path.join(repo, 'assets/release', file)));
        if (name === 'ewin101') {
            const backup = path.join(moved, 'MOUSE.DRV.BAK');
            const saved = fs.readFileSync(backup);
            fs.appendFileSync(backup, 'x');
            assert.throws(() => prepare('restore', moved, restored), /Modified backup/);
            assert(!fs.existsSync(restored));
            fs.writeFileSync(backup, saved);
        }
        prepare('restore', moved, restored);
        assert.deepEqual(inventory(restored), before);
        assert.deepEqual(inventory(source), before);
        const changes = fs.readFileSync(path.join(moved, 'PATCH/UNDO.TXT'), 'utf8');
        fs.writeFileSync(path.join(root, name + '.txt'), changes);
        console.log(name, Object.keys(before).length, 'entries, restored');
    } finally {
        fs.rmSync(work, {recursive: true, force: true});
    }
}
