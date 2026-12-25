import { renderCvid } from '../../../support/cvid-render.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';

const { Suite, OutputRoot, Generator, Checker, Map, Object: CoffObject } = fixtureOptions(
    ['Suite', 'OutputRoot'], ['Generator', 'Checker', 'Map', 'Object']);
const suites = ['font', 'cvidc', 'tib'];
assert(Suite === 'all' || suites.includes(Suite), 'Unknown build tool check');
assert(!Generator || ['font', 'cvidc'].includes(Suite), 'Generator selects one suite');
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const builtTools = path.join(repo, 'build/.ninja/build-tools');
const worker = path.join(repo, 'build/.ninja/msvc-x86-release/worker');
const stamp = new Date('2001-01-01T00:00:00Z');
for (const name of Suite === 'all' ? suites : [Suite]) {
    const root = Suite === 'all' ? path.join(out, name) : out;
    if (root !== out) fs.mkdirSync(root);
    const tool = fs.realpathSync((name === 'tib' ? Checker : Generator) ?? path.join(builtTools, 'ntvdm-' + name + '.exe'));
    const cases = [];
    async function run(label, args, expectedSuccess = true) {
        const result = await runOwned(tool, args, { stdout: path.join(root, label + '.log'), timeout: 20000 });
        assert.equal(result.exit === 0, expectedSuccess, 'Unexpected exit for ' + label);
        cases.push({ name: label, exit: result.exit, expectedSuccess });
    }
    function verify(file, expected, stable = true) {
        assert.equal(hashFile(file), expected, 'Changed output ' + path.basename(file));
        if (stable) assert.equal(fs.statSync(file).mtimeMs, stamp.getTime(), 'Cache invalidation ' + path.basename(file));
    }
    const result = { suite: name, toolSha256: hashFile(tool), cases };
    if (name === 'font') {
        const rom = path.join(repo, 'src/mvdm-guest/softpc.new/roms/v7vga.rom');
        const romHash = hashFile(rom);
        const header = path.join(root, 'native_pc_font.h');
        const expected = 'B295271C7D37D9D409B77FB9E01D429FBA8091F428AD7746A6A5073963790D83';
        await run('exact-production-font-header', [rom, header]);
        verify(header, expected, false);
        fs.utimesSync(header, stamp, stamp);
        await run('unchanged-output', [rom, header]);
        verify(header, expected);
        const bad = path.join(root, 'wrong.rom');
        const bytes = fs.readFileSync(rom);
        bytes[0] ^= 1;
        fs.writeFileSync(bad, bytes);
        await run('wrong-rom', [bad, header], false);
        verify(header, expected);
        fs.writeFileSync(bad, Buffer.from([1, 2, 3]));
        await run('truncated-rom', [bad, header], false);
        verify(header, expected);
        await run('missing-destination', [rom, path.join(root, 'missing/child.h')], false);
        assert.equal(hashFile(rom), romHash);
        assert(!fs.existsSync(header + '.tmp'));
        Object.assign(result, { romSha256: romHash, headerSha256: expected, sourcePreserved: true });
    } else if (name === 'cvidc') {
        const relative = 'src/mvdm-host/softpc.new/base';
        const base = path.join(root, 'source', relative);
        const generated = path.join(root, 'generated');
        const header = path.join(generated, 'cvidc_cpu_binding.inc');
        const expected = {
            'cvidc_cpu_binding.inc': 'F6F480D0BFF8A1CAB2C495506C831E69BF17276D82775F4037F435578C7D5E7E',
            'cvidc_selected_providers.inc': 'E088FA7905FC642FFA2B2726A5D2301C2869335D7E3149FBBFDF42B52E836B67',
            'cvidc_accessor_cases.inc': 'F69B1244CD763084239D4775C76A6D5414009DDAC7B1AD2C02BF926616CF3A49',
            'v7_selected_plane.h': '4B29B95AE0C805B0383A73F42306E60CBE16177B7F3D46A67BDC48B50BC0F856'
        };

        const input = path.join(root, 'source');
        const sources = ['cvidc/c2cpusad.h','cvidc/cpu4gen.h','cvidc/evidgen.h','inc/sas.h',
            'cpu/src/evid/vglob.c','inc/egaports.h']
            .map(file => path.join(relative, file));
        sources.push('src/compat/include/generated/x86/prod/sas4gen.h');
        for (const source of sources) {
            const output = path.join(input, source);
            fs.mkdirSync(path.dirname(output), { recursive: true });
            fs.copyFileSync(path.join(repo, source), output);
        }
        renderCvid('new', path.join(base, 'cvidc'));
        await run('production-projection', [header, base]);
        for (const [file, hash] of Object.entries(expected)) {
            const output = path.join(generated, file);
            verify(output, hash, false);
            fs.utimesSync(output, stamp, stamp);
        }
        await run('unchanged-output', [header, base]);
        for (const [file, hash] of Object.entries(expected)) verify(path.join(generated, file), hash);
        const cpu = path.join(base, 'cvidc/cpu4gen.h');
        const text = fs.readFileSync(cpu, 'utf8');
        const changed = text.replace(/^\s*IMPORT[^\r\n;]*\bc_[A-Za-z0-9_]+[^\r\n;]*;/m, '');
        assert.notEqual(changed, text, 'Missing negative-test declaration');
        fs.writeFileSync(cpu, changed);
        await run('changed-metadata-rejected', [header, base], false);
        for (const [file, hash] of Object.entries(expected)) verify(path.join(generated, file), hash);
        result.outputs = expected;
    } else {
        const map = fs.realpathSync(Map ?? path.join(worker, 'ntvdm.exe.map'));
        const object = fs.realpathSync(CoffObject ?? path.join(worker, 'obj/dpmi/dpmiint.obj'));
        await run('actual-product', [map, object]);
        const mapText = fs.readFileSync(map, 'utf8');
        const objectBytes = fs.readFileSync(object);
        for (const [label, text] of [
            ['wrong-owner', mapText.replaceAll('dpmiint.obj', 'stubs.obj')],
            ['missing-startup-binding', mapText.replaceAll('_compat_worker_monitor_bind_current_thread', '_missing_startup_binding')]
        ]) {
            assert.notEqual(text, mapText, 'Missing map fixture mutation');
            const file = path.join(root, label + '.map');
            fs.writeFileSync(file, text);
            await run(label, [file, object], false);
        }
        const owner = /^\s+([\da-f]+:[\da-f]+)\s+_VdmTib\s+([\da-f]{8})\s/im.exec(mapText);
        assert(owner, 'Actual MAP owner missing');
        const overlap = path.join(root, 'overlap.map');
        fs.writeFileSync(overlap, mapText + '\n ' + owner[1] + ' _test_overlap ' + owner[2] + ' data.obj\n');
        await run('overlapping-symbol', [overlap, object], false);
        async function rejectObject(label, bytes) {
            const file = path.join(root, label + '.obj');
            fs.writeFileSync(file, bytes);
            await run(label, [map, file], false);
        }
        for (const length of [0, 19, 100]) await rejectObject('truncated-' + length, objectBytes.subarray(0, length));
        const wrongMachine = Buffer.from(objectBytes);
        wrongMachine.writeUInt16LE(0x8664, 0);
        await rejectObject('wrong-machine', wrongMachine);
        const table = objectBytes.readUInt32LE(8);
        const count = objectBytes.readUInt32LE(12);
        const strings = table + count * 18;
        let location;
        for (let index = 0; index < count;) {
            const entry = table + index * 18;
            const long = objectBytes.readUInt32LE(entry) === 0;
            const start = long ? strings + objectBytes.readUInt32LE(entry + 4) : entry;
            const identifier = objectBytes.subarray(start, long ? objectBytes.length : start + 8).toString('ascii').split('\0', 1)[0];
            if (identifier === '_VdmTib') { location = entry; break; }
            index += 1 + objectBytes[entry + 17];
        }
        assert(location !== undefined, 'Actual COFF definition missing');
        const common = Buffer.from(objectBytes);
        common.writeUInt16LE(0, location + 12);
        await rejectObject('common-definition', common);
        const section = objectBytes.readUInt16LE(location + 12);
        const short = Buffer.from(objectBytes);
        short.writeUInt32LE(0xfc0, 20 + short.readUInt16LE(16) + (section - 1) * 40 + 16);
        await rejectObject('short-storage', short);
        Object.assign(result, { objectSha256: hashFile(object), mapSha256: hashFile(map) });
    }
    writeJson(path.join(root, 'result.json'), result);
    console.log('PASS ' + name + ' build tool checks');
}
