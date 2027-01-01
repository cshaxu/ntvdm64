import { checkedPath } from '../../../support/output-path.mjs';
import { cmake } from '../../../support/cmake.mjs';
import assert from 'node:assert/strict';
import { spawn, spawnSync } from '../../../support/integration-process.mjs';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const [root] = process.argv.slice(2);
assert(root, 'Usage: verify-publication-transaction.mjs NEW_WORK_DIRECTORY');
fs.mkdirSync(checkedPath(root, { buildOnly: true }));
const publisher = fileURLToPath(new URL('../../../../tools/build/PublishTransaction.cmake', import.meta.url));
const hash = value => createHash('sha256').update(value).digest('hex');
const write = (file, value) => fs.writeFileSync(file, value, { flag: 'wx' });
const read = file => fs.readFileSync(file, 'utf8');

function setup(name) {
    const stage = path.resolve(root, name, 'stage').replaceAll('\\', '/');
    const destination = path.resolve(root, name, 'destination').replaceAll('\\', '/');
    fs.mkdirSync(stage, { recursive: true });
    fs.mkdirSync(destination);
    const args = ['-DSTAGE=' + stage, '-DDESTINATION=' + destination, '-DFILES=FIRST.EXE;SECOND.EXE',
        '-DRETIRE=OLD.EXE', '-P', publisher];
    return { stage, destination, args, transaction: path.join(destination, '.ntvdm64-publication') };
}
function publish(args, code) {
    const result = spawnSync(cmake, args, { encoding: 'utf8', timeout: 30000 });
    if (result.error) throw result.error;
    assert.equal(result.status, code, result.stdout + result.stderr);
    return result.stdout + result.stderr;
}
{
    const {stage, destination, args} = setup('success');
    write(path.join(stage, 'FIRST.EXE'), 'candidate-first');
    write(path.join(stage, 'SECOND.EXE'), 'candidate-second');
    write(path.join(destination, 'FIRST.EXE'), 'original-first');
    write(path.join(destination, 'OLD.EXE'), 'retired');
    write(path.join(destination, 'user.ini'), 'unrelated');
    publish(args, 0);
    publish(args, 0);
    assert.equal(read(path.join(destination, 'FIRST.EXE')), 'candidate-first');
    assert.equal(read(path.join(destination, 'SECOND.EXE')), 'candidate-second');
    assert.equal(read(path.join(destination, 'user.ini')), 'unrelated');
    assert(!fs.existsSync(path.join(destination, 'OLD.EXE')));
    console.log('PASS deployment, repeat, retirement and unrelated file');
}
{
    const {stage, destination, args} = setup('conflict');
    write(path.join(stage, 'FIRST.EXE'), 'candidate-first');
    write(path.join(stage, 'SECOND.EXE'), 'candidate-second');
    write(path.join(destination, 'FIRST.EXE'), 'original-first');
    fs.mkdirSync(path.join(destination, 'SECOND.EXE'));
    write(path.join(destination, 'SECOND.EXE', 'owner.txt'), 'foreign');
    assert.match(publish(args, 1), /Cannot inspect publication destination/);
    assert.equal(read(path.join(destination, 'FIRST.EXE')), 'original-first');
    assert.equal(read(path.join(destination, 'SECOND.EXE', 'owner.txt')), 'foreign');
    console.log('PASS unexpected destination refuses all moves');
}
{
    const {stage, destination, args} = setup('manifest');
    const files = [];
    for (const [folder,names] of [['drivers',['FIRST.EXE']],['tools',['SECOND.EXE']],['vdmboot',['VDMBOOT.COM','VDMFAT.DLL']]]) {
        const prefix = 'addon.' + folder + '/';
        fs.mkdirSync(path.join(stage,prefix));
        const rows = names.map(file => {
            const value = 'candidate-' + file;
            files.push(prefix + file);
            write(path.join(stage,prefix,file),value);
            return {file,sha256:hash(value)};
        });
        files.push(prefix + 'manifest.json');
        write(path.join(stage,prefix,'manifest.json'),JSON.stringify({schema:1,[folder === 'tools'?'utilities':'drivers']:rows}));
    }
    fs.mkdirSync(path.join(destination,'addon.drivers'));
    const first = path.join(destination,'addon.drivers/FIRST.EXE');
    write(first,'original-first');
    const manifestArgs = args.map(arg => arg.startsWith('-DFILES=') ? '-DFILES=' + files.join(';') : arg);
    const second = path.join(stage,'addon.tools/SECOND.EXE');
    fs.writeFileSync(second, 'changed after earlier validation');
    assert.match(publish(manifestArgs, 1), /Hash mismatch/);
    assert.equal(read(first), 'original-first');
    assert(!fs.existsSync(path.join(destination, 'addon.drivers/manifest.json')));
    fs.writeFileSync(second, 'candidate-SECOND.EXE');
    publish(manifestArgs, 0);
    for (const member of files) assert.equal(read(path.join(destination,member)),read(path.join(stage,member)));
    console.log('PASS verified manifest refuses changed staged payload and commits exact bytes');
}
{
    const {stage, destination, args, transaction} = setup('live-conflict');
    const files = ['FIRST.EXE', ...Array.from({length: 10}, (_, i) => 'middle' + i + '.exe'), 'SECOND.EXE'];
    for (const name of files) write(path.join(stage, name), 'candidate-' + name);
    write(path.join(destination, 'FIRST.EXE'), 'original-first');
    let inserted = false;
    const watcher = fs.watch(destination, () => {
        const first = path.join(destination, 'FIRST.EXE');
        if (inserted) return;
        let value;
        try { value = read(first); }
        catch (error) { if (error.code === 'ENOENT') return; throw error; }
        if (value === 'candidate-FIRST.EXE') {
            assert.equal(read(path.join(transaction, 'old', 'FIRST.EXE')), 'original-first');
            write(path.join(destination, 'SECOND.EXE'), 'second writer');
            inserted = true;
        }
    });
    const actualArgs = args.map(arg => arg.startsWith('-DFILES=') ? '-DFILES=' + files.join(';') : arg);
    try {
        const running = spawn(cmake, actualArgs, { stdio: ['ignore', 'pipe', 'pipe'], timeout: 30000 });
        let log = '';
        running.stdout.setEncoding('utf8').on('data', chunk => log += chunk);
        running.stderr.setEncoding('utf8').on('data', chunk => log += chunk);
        const code = await new Promise((resolve, reject) => {
            running.once('error', reject);
            running.once('close', resolve);
        });
        assert(inserted, 'Did not inject a second writer after the first replacement');
        assert.equal(code, 1, log);
        assert.match(log, /destination changed.*SECOND.EXE/);
        assert.equal(read(path.join(destination, 'FIRST.EXE')), 'original-first');
        assert.equal(read(path.join(destination, 'SECOND.EXE')), 'second writer');
        assert(!fs.existsSync(transaction));
        assert(files.slice(1, -1).every(name => !fs.existsSync(path.join(destination, name))));
    } finally {
        watcher.close();
    }
    console.log('PASS mid-publication failure rolls back applied files and preserves the second writer');
}
for (const legacy of [false, true]) {
    const fixture = setup(legacy ? 'recover-legacy' : 'recover');
    const {destination, args} = fixture;
    const transaction = legacy ? path.join(fixture.stage, 'publication-transaction') : fixture.transaction;
    fs.mkdirSync(path.join(transaction, 'old'), {recursive: true});
    fs.mkdirSync(path.join(transaction, 'new'));
    write(path.join(transaction, 'journal.txt'),
        destination + '\nFIRST.EXE ' + hash('original') + ' ' + hash('candidate') + '\n' +
        'SECOND.EXE ' + hash('same') + ' ' + hash('same') + '\n');
    write(path.join(destination, 'SECOND.EXE'), 'same');
    write(path.join(transaction, 'armed'), '');
    write(path.join(transaction, 'old', 'FIRST.EXE'), 'original');
    write(path.join(destination, 'FIRST.EXE'), 'second writer');
    const recover = ['-DRECOVER=ON', ...args];
    assert.match(publish(recover, 1), /recovery requires attention/);
    assert.equal(read(path.join(destination, 'FIRST.EXE')), 'second writer');
    assert.equal(read(path.join(transaction, 'old', 'FIRST.EXE')), 'original');
    fs.renameSync(path.join(destination, 'FIRST.EXE'), path.join(destination, 'preserved-writer.exe'));
    publish(recover, 0);
    assert.equal(read(path.join(destination, 'FIRST.EXE')), 'original');
    assert.equal(read(path.join(destination, 'preserved-writer.exe')), 'second writer');
    assert.equal(read(path.join(destination, 'SECOND.EXE')), 'same');
    assert(!fs.existsSync(transaction));
    console.log('PASS interrupted journal recovery preserves both the backup and the second writer');
}
