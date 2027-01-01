import assert from 'node:assert/strict';
import { toolFiles } from '../files.mjs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../../support/fixture-process.mjs';
import { cliCases } from '../cli.mjs';

export async function cab(argv, remaining, files = toolFiles(false)) {
    const { fs, freshEvidence, hashFile } = files;
    const { Cab, Output } = fixtureOptions(['Output'], ['Cab'], argv);
    const cab = fs.realpathSync(Cab ?? path.join(repo, 'build/.ninja/addon/cab/cab.exe'));
    const out = freshEvidence('Output', ['--output', Output]);
    const loc = name => path.join(out, name);
    const input = loc('input');
    fs.mkdirSync(input);
    let state = 2718;
    for (const file of ['alpha.bin', 'beta.dat', 'gamma.txt']) {
        // Every member must still cross two full cabinets.
        const contents = Buffer.alloc(2 * 65536 + 1);
        for (let index = 0; index < contents.length; ++index) {
            state ^= state << 13;
            state ^= state >>> 17;
            state ^= state << 5;
            contents[index] = state;
        }
        fs.writeFileSync(path.join(input, file), contents);
    }
    const replacement = loc('replacement.txt');
    fs.writeFileSync(replacement, 'generic replacement fixture');
    const steps = [];
    const commands = [];
    const run = (name, args, success = true) => commands.push({ name, args, success });
    async function flush() {
        await cliCases(cab, commands, remaining, 30000, files);
        for (const {name, success, result: {exit, stderr}} of commands) {
            steps.push({ name, exit, expectedSuccess: success });
            assert.equal(exit === 0, success, 'Unexpected CAB exit: ' + name + ' (' + exit + '): ' + stderr);
        }
        commands.length = 0;
    }
    function sameFiles(root, namesToSources) {
        for (const [name, source] of Object.entries(namesToSources)) {
            assert.equal(hashFile(path.join(root, 'files', name)), hashFile(source), 'Unexpected bytes: ' + name);
        }
    }
    const originals = Object.fromEntries(fs.readdirSync(input).map(name => [name, path.join(input, name)]));
    const packed = loc('packed/sample01.cab');
    run('pack', ['pack', input, loc('packed'), '--prefix', 'sample', '--cab-size', '65536']);
    run('list', ['list', packed]);
    run('extract', ['extract', packed, loc('extracted')]);
    const combined = ['--replace', 'AlPhA.BIN', replacement, '--replace', 'gamma.txt', replacement];
    run('repack', ['repack', packed, loc('repacked'), ...combined]);
    run('extract-repacked', ['extract', loc('repacked/sample01.cab'), loc('re-extracted')]);
    run('local-spanning-refusal', ['replace', packed, loc('local-span'), '--replace', 'alpha.bin', replacement], false);

    const small = loc('small-input');
    fs.mkdirSync(small);
    for (const name of ['one.dat', 'two.dat', 'three.dat']) fs.writeFileSync(path.join(small, name), ('payload-' + name).repeat(2000));
    const local = loc('local-source/data01.cab');
    run('local-source', ['pack', small, loc('local-source')]);
    run('local-change', ['replace', local, loc('local-change'), '--replace', 'one.dat', replacement, '--replace', 'three.dat', replacement]);
    run('select-member', ['extract', local, loc('selected'), 'two.dat']);
    run('select-missing', ['extract', local, loc('missing'), 'absent.dat'], false);
    run('unchanged-delta', ['replace', local, loc('delta'), '--changed-only', '--replace', 'one.dat', path.join(small, 'one.dat')]);
    run('local-extract', ['extract', loc('local-change/data01.cab'), loc('local-extract')]);
    run('local-identity', ['replace', local, loc('local-identity'), '--replace', 'one.dat', path.join(small, 'one.dat')]);
    await flush();
    const cabinets = fs.readdirSync(loc('packed')).filter(name => /\.cab$/i.test(name)).length;
    assert(cabinets >= 3, 'Continuation was not exercised');
    sameFiles(loc('extracted'), originals);
    sameFiles(loc('re-extracted'), { 'alpha.bin': replacement, 'gamma.txt': replacement, 'beta.dat': originals['beta.dat'] });
    assert.deepEqual(fs.readdirSync(loc('local-change/files')).sort(), ['one.dat','three.dat']);
    assert.deepEqual(fs.readdirSync(loc('selected/files')), ['two.dat']);
    assert(!fs.existsSync(loc('delta/data01.cab')));
    sameFiles(loc('local-extract'), { 'one.dat': replacement, 'three.dat': replacement, 'two.dat': path.join(small, 'two.dat') });
    assert.equal(hashFile(local), hashFile(loc('local-identity/data01.cab')), 'A no-op changed the cabinet');

    // A chain longer than pack can create, with one uncompressed file per volume.
    // This keeps the reader boundary test independent of external Setup media.
    const longRoot = loc('long-chain');
    fs.mkdirSync(longRoot);
    const longCount = 69;
    const volumeName = i => `long-${i}.cab`;
    const memberName = i => `file-${i}.txt`;
    const payload = i => Buffer.from(`volume ${i}\n`, 'ascii');
    for (let i = 0; i < longCount; ++i) {
        const hasPrevious = i > 0;
        const hasNext = i + 1 < longCount;
        const links = Buffer.from(
            (hasPrevious ? volumeName(i - 1) + '\0disk\0' : '') +
            (hasNext ? volumeName(i + 1) + '\0disk\0' : ''), 'ascii');
        const name = Buffer.from(memberName(i) + '\0', 'ascii');
        const data = payload(i);
        const filesAt = 36 + links.length + 8;
        const dataAt = filesAt + 16 + name.length;
        const bytes = Buffer.alloc(dataAt + 8 + data.length);
        bytes.write('MSCF');
        bytes.writeUInt32LE(bytes.length, 8);
        bytes.writeUInt32LE(filesAt, 16);
        bytes[24] = 3;
        bytes[25] = 1;
        bytes.writeUInt16LE(1, 26);
        bytes.writeUInt16LE(1, 28);
        bytes.writeUInt16LE(Number(hasPrevious) | (Number(hasNext) << 1), 30);
        bytes.writeUInt16LE(978, 32);
        bytes.writeUInt16LE(i, 34);
        links.copy(bytes, 36);
        bytes.writeUInt32LE(dataAt, filesAt - 8);
        bytes.writeUInt16LE(1, filesAt - 4);
        bytes.writeUInt32LE(data.length, filesAt);
        name.copy(bytes, filesAt + 16);
        bytes.writeUInt16LE(data.length, dataAt + 4);
        bytes.writeUInt16LE(data.length, dataAt + 6);
        data.copy(bytes, dataAt + 8);
        fs.writeFileSync(path.join(longRoot, volumeName(i)), bytes);
    }
    const longFirst = path.join(longRoot, volumeName(0));
    const longPatched = loc('long-replaced');
    const lastMember = memberName(longCount - 1);
    run('long-list', ['list', longFirst]);
    run('long-replace', ['replace', longFirst, longPatched, '--replace', lastMember, replacement]);
    run('long-extract', ['extract', path.join(longPatched, volumeName(0)), loc('long-extracted')]);
    await flush();
    for (let i = 0; i < longCount - 1; ++i) {
        assert.equal(hashFile(path.join(longPatched, volumeName(i))), hashFile(path.join(longRoot, volumeName(i))));
        assert.deepEqual(fs.readFileSync(loc('long-extracted/files/' + memberName(i))), payload(i));
    }
    sameFiles(loc('long-extracted'), { [lastMember]: replacement });
    fs.writeFileSync(loc('invalid.cab'), Buffer.from([1, 2, 3, 4]));
    fs.mkdirSync(loc('nested/child'), { recursive: true });
    for (const [name, arguments_] of [
        ['local-missing', ['replace', local, loc('local-missing'), '--replace', 'missing.dat', replacement]],
        ['local-duplicate', ['replace', local, loc('local-duplicate'), '--replace', 'one.dat', replacement, '--replace', 'one.dat', replacement]],
        ['existing-output', ['extract', packed, loc('extracted')]],
        ['missing-member', ['repack', packed, loc('missing'), '--replace', 'absent.txt', replacement]],
        ['duplicate-replacement', ['repack', packed, loc('duplicate'), '--replace', 'alpha.bin', replacement, '--replace', 'alpha.bin', replacement]],
        ['bad-option', ['pack', input, loc('bad'), '--layout', 'irrelevant']],
        ['bad-capacity', ['pack', input, loc('small'), '--cab-size', '0']],
        ['duplicate-output', ['pack', input, loc('packed')]],
        ['invalid-cabinet', ['list', loc('invalid.cab')]],
        ['nested-directory', ['pack', loc('nested'), loc('nested-output')]]
    ]) run(name, arguments_, false);
    await flush();
    sameFiles(loc('extracted'), originals);
    console.log('PASS generic cabinet operations (' + steps.length + ' commands)');
    return { cabinets, longChainCabinets: longCount, steps };
}
