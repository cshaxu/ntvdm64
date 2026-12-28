import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from '../../support/integration-process.mjs';
import { fileURLToPath } from 'node:url';
import { createHash } from 'node:crypto';
import { buildOwnedPath, fixtureOptions, hashFile, repo } from '../../support/fixture-process.mjs';
import { CoffObject, DIR32, ExecutableImage, REL32, relocationMask } from '../../support/ccpu-link-image.mjs';

const xpRevision = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89';
const ccpu = 'softpc.new/base/ccpu386';
const [mode, ...args] = process.argv.slice(2);
const checks = new Map([['sign-flag', signFlags], ['transfer', transfers], ['alu', alu], ['neg64', neg64], ['control', controls]]);
assert(checks.has(mode), 'Expected sign-flag, transfer, alu, neg64 or control');
const { Image, WorkerBuild, Output, Fixture, XpRoot } = fixtureOptions(
    ['Image', 'WorkerBuild', 'Output', ...(mode === 'neg64' ? ['Fixture'] : [])], mode === 'control' ? ['XpRoot'] : [], args);
const output = buildOwnedPath(Output);
assert(!fs.existsSync(output), 'Expected fresh build evidence');
const image = new ExecutableImage(Image);
const loadObject = name => new CoffObject(path.join(WorkerBuild, 'obj/ccpu', name + '.obj'));
const sha = data => createHash('sha256').update(data).digest('hex').toUpperCase();
const numbers = values => [...values].sort((a, b) => a - b);
const symbolFor = name => '_' + name.toUpperCase();
const checker = hashFile(fileURLToPath(import.meta.url));
const parser = hashFile(fileURLToPath(new URL('../../support/ccpu-link-image.mjs', import.meta.url)));
const peParser = hashFile(fileURLToPath(new URL('../../support/pe-image.mjs', import.meta.url)));

function unique(image, body, mask, label) {
    const matches = image.find(body, mask);
    assert.equal(matches.length, 1, 'Expected unique bytes for ' + label);
    return matches[0];
}

function decoder() {
    const object = loadObject('c_main');
    const { body, relocations } = object.function('_ccpu');
    const offset = unique(image, body, relocationMask(relocations, 0, body.length), '_ccpu');
    return { object, body, relocations, offset };
}

function inferGlobals(names, objects) {
    const globals = new Map();
    for (const name of names) {
        const { body, relocations } = objects.get(name).function(symbolFor(name));
        const start = unique(image, body, relocationMask(relocations, 0, body.length), name);
        for (const { offset, symbol, kind } of relocations) {
            assert.equal(kind, DIR32);
            const address = (image.bytes.readUInt32LE(start + offset) - body.readUInt32LE(offset)) >>> 0;
            if (globals.has(symbol)) assert.equal(globals.get(symbol), address, symbol);
            globals.set(symbol, address);
        }
    }
    return globals;
}

function relocateAbsolute(body, relocations, globals) {
    const linked = Buffer.from(body);
    for (const { offset, symbol, kind } of relocations) {
        assert(kind === DIR32 && globals.has(symbol), 'Missing absolute relocation target: ' + symbol);
        linked.writeUInt32LE((globals.get(symbol) + body.readUInt32LE(offset)) >>> 0, offset);
    }
    return linked;
}

function linkedReference(position, kind, opcode) {
    if (kind === DIR32) return image.bytes.readUInt32LE(position);
    assert(kind === REL32 && (opcode === 0xe8 || opcode === 0xe9), 'Expected direct relative transfer');
    return image.va(position) + 4 + image.bytes.readInt32LE(position);
}

function decoderReferences(dec, symbol, targets) {
    const references = dec.relocations.filter(row => row.symbol === symbol).map(({ offset, kind }) => {
        assert.equal(dec.body.readUInt32LE(offset), 0);
        const position = dec.offset + offset;
        const destination = linkedReference(position, kind, dec.body[offset - 1]);
        assert(targets.has(destination), symbol + ' decoder target mismatch');
        return { reference_va: image.va(position), kind: kind === DIR32 ? 'function_pointer' : 'relative_transfer',
            target_va: destination };
    });
    assert(references.length, 'No decoder reference for ' + symbol);
    return references;
}

function signFlags() {
    const names = 'cbw cwde cwd cdq lahf sahf stc clc cmc std cld'.split(' ');
    const objects = new Map(names.map(name => [name, loadObject(name)]));
    const globals = inferGlobals(['cwde', 'lahf'], objects);
    const dec = loadObject('c_main');
    const functions = names.map(name => {
        const symbol = symbolFor(name), object = objects.get(name);
        const { body, relocations } = object.function(symbol);
        const matches = image.find(relocateAbsolute(body, relocations, globals));
        assert(matches.length, name);
        const targets = new Set(matches.map(offset => image.va(offset)));
        const calls = [];
        for (const { body: code, relocations: entries } of dec.sections) {
            for (const { offset, symbol: target, kind } of entries) {
                if (target !== symbol || kind !== REL32) continue;
                assert.equal(code[offset - 1], 0xe8);
                const start = Math.max(0, offset - 24), end = Math.min(code.length, offset + 28);
                for (const match of image.find(code.subarray(start, end), relocationMask(entries, start, end))) {
                    const call = match + offset - start;
                    const dest = linkedReference(call, kind, code[offset - 1]);
                    if (targets.has(dest)) calls.push({ call_va: image.va(call - 1), target_va: dest });
                }
            }
        }
        assert(calls.length, 'No corresponding direct decoder call: ' + name);
        return { name, object_sha256: sha(object.bytes), bytes: body.length, absolute_relocations: relocations.length,
            code_match_vas: numbers(targets), decoder_calls: calls };
    });
    return { image_sha256: sha(image.bytes), decoder_object_sha256: sha(dec.bytes), globals: Object.fromEntries(globals),
        functions, limitation: 'Code/call correspondence only; guest behavior is a separate test' };
}

function transfers() {
    const dec = decoder();
    const functions = ['not', 'xchg', 'lea'].map(name => {
        const obj = loadObject(name), symbol = symbolFor(name);
        const { body, relocations } = obj.function(symbol);
        assert(!relocations.length, 'These pure pointer bodies have no external references: ' + name);
        const targets = new Set(image.find(body).map(offset => image.va(offset)));
        assert(targets.size, name);
        return { name, object_sha256: sha(obj.bytes), bytes: body.length, body_match_vas: numbers(targets),
            decoder_references: decoderReferences(dec, symbol, targets) };
    });
    return { image_sha256: sha(image.bytes), functions, decoder_object_sha256: sha(dec.object.bytes),
        decoder_function_bytes: dec.body.length, decoder_relocations: dec.relocations.length,
        limitation: 'Code/reference evidence only; actual behavior is tested separately' };
}

function alu() {
    const names = 'add adc and cmp dec inc neg or sbb sub test xor'.split(' ');
    const anchors = ['cwde', 'lahf', ...names];
    const objects = new Map(anchors.map(name => [name, loadObject(name)]));
    const globals = inferGlobals(anchors, objects);
    const dec = decoder();
    const functions = names.map(name => {
        const symbol = symbolFor(name), object = objects.get(name);
        const { body, relocations } = object.function(symbol);
        const target = image.va(unique(image, relocateAbsolute(body, relocations, globals), undefined, name));
        return { name, object_sha256: sha(object.bytes), bytes: body.length, absolute_relocations: relocations.length,
            function_va: target, decoder_references: decoderReferences(dec, symbol, new Set([target])) };
    });
    return { image_sha256: sha(image.bytes), decoder_object_sha256: sha(dec.object.bytes), globals: Object.fromEntries(globals),
        functions, decoder_function_bytes: dec.body.length, decoder_function_va: image.va(dec.offset),
        decoder_relocations: dec.relocations.length,
        limitation: 'Code/binding correspondence; behavior and indirect call flow are separately audited' };
}

function neg64() {
    const object = loadObject('c_neg64');
    const { body, relocations } = object.function('_neg64');
    assert(!relocations.length, 'NEG64 must have no relocated dependencies');
    const target = image.va(unique(image, body, undefined, 'worker NEG64'));
    const callers = ['mul64', 'div64'].map(name => {
        const object = loadObject('c_' + name);
        const { body, relocations } = object.function('_' + name);
        const first = unique(image, body, relocationMask(relocations, 0, body.length), name);
        const calls = relocations.filter(row => row.symbol === '_neg64').map(({ offset, kind }) => {
            assert(kind === REL32 && body[offset - 1] === 0xe8, 'Expected direct NEG64 call');
            assert.equal(linkedReference(first + offset, kind, body[offset - 1]), target);
            return image.va(first + offset - 1);
        });
        assert(calls.length, 'Missing original signed helper call: ' + name);
        return { name, object_sha256: sha(object.bytes), function_va: image.va(first), neg64_call_vas: calls };
    });
    const witness = new ExecutableImage(Fixture);
    const images = [
        { role: 'worker', path: path.resolve(Image), image_sha256: sha(image.bytes), neg64_va: target, callers },
        { role: 'fixture', path: path.resolve(Fixture), image_sha256: sha(witness.bytes),
            neg64_va: witness.va(unique(witness, body, undefined, 'fixture NEG64')), callers: [] }
    ];
    return { object_sha256: sha(object.bytes), function_bytes: body.length, function_sha256: sha(body),
        relocated_dependencies: 0, images,
        limitation: 'Selected code and signed-helper calls only; guest decoder and arithmetic faults remain separate' };
}

function sourceIdentity(stem) {
    const file = ccpu + '/' + stem + '.c';
    const source = fs.readFileSync(path.join(repo, 'src/mvdm-host', file));
    const original = execFileSync('git', ['-C', XpRoot ?? 'O:/repos.external/winxpscodes', 'cat-file', 'blob',
        xpRevision + ':Source/XPSP1/NT/base/mvdm/' + file], { timeout: 10000 });
    let expected = original;
    if (stem === 'lidt' || stem === 'sidt') {
        const old = '#else\n   (op1)\n   IU32 op1[2];\n#endif';
        const excluded = '#else\n#error Unsupported excluded original configuration\n\n#endif';
        const parts = original.toString('latin1').split(old);
        assert.equal(parts.length, 3, 'Unexpected XP non-ANSI declarations in ' + file);
        expected = Buffer.from(parts.join(excluded), 'latin1');
    }
    assert(source.equals(expected), 'Source differs from pinned XP SP1 baseline: ' + file);
    return { xp_source_sha256: sha(original), source_sha256: sha(source) };
}

function controls() {
    const cached = new ExecutableImage(path.join(WorkerBuild, 'ntvdm.exe'));
    assert.equal(image.base, cached.base);
    assert.deepEqual(image.code, cached.code);
    for (const [start, end] of image.code)
        assert(image.bytes.subarray(start, end).equals(cached.bytes.subarray(start, end)),
            'Selected executable bytes differ from the worker that produced the MAP');
    const map = path.join(WorkerBuild, 'ntvdm.exe.map');
    const functions = new Map();
    for (const line of fs.readFileSync(map, 'utf8').split(/\r?\n/)) {
        const match = /^\s+\w+:\w+\s+(\S+)\s+([0-9a-f]+)\s+f\s+original-ccpu386:(\S+)\s*$/i.exec(line);
        if (match) functions.set(match[1], [Number.parseInt(match[2], 16), match[3]]);
    }
    const dec = decoder();
    assert.equal(image.va(dec.offset), functions.get('_ccpu')?.[0]);
    const expected = { cli: ['CLI'], clts: ['CLTS'], wait: ['WAIT'], rsrvd: ['RSRVD'], div: ['DIV8', 'DIV16', 'DIV32'],
        lidt: ['LIDT16', 'LIDT32'], sidt: ['SIDT16', 'SIDT32'], jcxz: ['JCXZ', 'JECXZ'], str: ['STR'] };
    const records = Object.entries(expected).flatMap(([stem, names]) => {
        const identity = sourceIdentity(stem), object = loadObject(stem);
        return names.map(name => {
            const symbol = '_' + name;
            assert(functions.has(symbol), 'Missing selected function: ' + name);
            const [target, owner] = functions.get(symbol);
            assert.equal(owner, stem + '.obj');
            const { body, relocations } = object.function(symbol);
            const matches = image.find(body, relocationMask(relocations, 0, body.length));
            assert(matches.some(offset => image.va(offset) === target), name);
            const references = decoderReferences(dec, symbol, new Set([target]))
                .map(row => ({ reference_va: row.reference_va, relocation_kind: row.kind === 'function_pointer' ? DIR32 : REL32 }));
            return { name, function_va: target, body_bytes: body.length, masked_relocation_words: relocations.length,
                object_sha256: sha(object.bytes), ...identity, decoder_references: references,
                guest_scope: name === 'STR' ? 'Real-mode rejection only; helper not entered' : 'See separate control guest assertions' };
        });
    });
    const nop = loadObject('nop');
    nop.function('_NOP');
    assert(!functions.has('_NOP') && !dec.relocations.some(row => row.symbol === '_NOP'));
    return { xp_revision: xpRevision, image_sha256: sha(image.bytes), map_sha256: hashFile(map),
        cached_worker_sha256: sha(cached.bytes), executable_sections_equal: true, decoder_object_sha256: sha(dec.object.bytes),
        decoder_bytes: dec.body.length, functions: records, unused_nop_helper_object_sha256: sha(nop.bytes),
        limitation: 'Code bindings only; no privilege, operand, exception or lifecycle proof without guest evidence' };
}

const result = { result: 'pass', ...checks.get(mode)(), checker_sha256: checker, parser_sha256: parser, pe_parser_sha256: peParser };
fs.writeFileSync(output, JSON.stringify(result, null, 2) + '\n', { flag: 'wx' });
console.log(JSON.stringify(mode === 'control' ?
    { result: 'pass', functions: result.functions.length, nop_helper_referenced: false } : result));
