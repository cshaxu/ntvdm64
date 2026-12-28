import { privateDesktop } from '../support/integration-process.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { setTimeout as delay } from 'node:timers/promises';
import { fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../support/fixture-process.mjs';
import { saveRuntimeManifest } from './observation/runtime-package.mjs';
import { withDosProbeSession } from './dos/probe-session.mjs';

const cache = path.join(repo, 'build/.ninja/fixtures-x86/guest-probes');
const { PackageRoot, BuildRoot, Observer, Case: selection = 'forced', Ansi: variant = '0',
    NativeParent = path.join(cache, '../forcedos-parent.exe'),
    GenericHostDll = path.join(cache, 'generic-normal/GENHOST.DLL') } =
    fixtureOptions(['PackageRoot', 'BuildRoot', 'Observer'], ['Case', 'Ansi', 'NativeParent', 'GenericHostDll']);
const groups = { dos: ['forced', 'nested', 'native'], wow: ['normal', 'sequence'] };
const grouped = Object.hasOwn(groups, selection);
assert(grouped || Object.values(groups).flat().includes(selection), 'Unknown ForceDOS case');
assert(/^[01]$/.test(variant), 'Ansi must be 0 or 1');
const observer = fs.realpathSync(Observer);
const source = fs.realpathSync(PackageRoot);
const root = freshEvidence('BuildRoot', ['--build-root', BuildRoot]);

function inputsFor(out, nested) {
    const dual = path.join(cache, 'forcedos/DUAL.EXE');
    const files = [[GenericHostDll, 'GENHOST.DLL'], [NativeParent, 'PARENT.EXE']];
    if (nested) files.push([path.join(cache, 'forcedos/PARENT.EXE'), 'DUAL.EXE'], [dual, 'FCHILD.EXE']);
    else files.push([dual, 'DUAL.EXE']);
    return files.map(([file, name]) => {
        const target = path.join(out, name);
        fs.copyFileSync(file, target, fs.constants.COPYFILE_EXCL);
        assert.equal(hashFile(target), hashFile(file));
        return target;
    });
}

async function observe(mode, ansi, out, stage, binary) {
    const tests = path.join(stage, 'tests');
    const target = path.join(tests, mode === 'native' ? 'PARENT.EXE' : 'DUAL.EXE');
    const flags = mode === 'normal' ? '0' : '0x2000';
    const api = mode === 'sequence' ? 'sequence' : ansi === '1' ? 'ansi' : 'unicode';
    const output = path.join(tests, 'output.txt');
    const report = path.join(out, 'observer.txt');
    const guest = path.join(tests, 'GENPROBE.BIN');
    const env = { ...process.env, TEMP: stage, TMP: stage, PATH: binary + ';' + path.join(process.env.SystemRoot, 'System32'),
        ...(mode === 'sequence' || mode === 'normal' ? privateDesktop : {}) };
    saveRuntimeManifest(stage, path.join(out, 'manifest.json'));
    const result = await runOwned(observer, [path.join(binary, 'run16.exe'), tests, report, '--wait',
        path.join(tests, 'PARENT.EXE'), target, flags, output, api, '--observation-timeout-ms', '30000'],
        { env, stdout: report + '.stdout', stderr: report + '.stderr', timeout: 40000 });
    writeJson(path.join(out, 'observer-process.json'), result);
    assert.equal(result.exit, 0, 'Observer failed');
    const lines = fs.readFileSync(report, 'utf8').split(/\r?\n/);
    assert(lines.includes('result=exited'), 'Observer did not record actual exit');
    fs.copyFileSync(output, path.join(out, 'output.txt'));
    const markers = [...fs.readFileSync(output, 'utf8').matchAll(/FORCEDOS_STUB_MARKER/g)].length;

    if (mode === 'native') {
        assert(lines.includes('exit=0x0000005a'), 'Native PE route changed');
    } else if (mode === 'forced' || mode === 'nested') {
        assert(lines.includes(mode === 'nested' ? 'exit=0x00000037' : 'exit=0x00000035'), 'Forced DOS exit differs');
        assert.equal(markers, mode === 'nested' ? 2 : 1, 'Forced DOS witness count differs');
        assert(!fs.existsSync(guest), 'Unexpected Win16 execution');
    } else {
        if (mode === 'sequence') assert(markers, 'First forced request did not run DOS');
        const deadline = Date.now() + 5000;
        while (!fs.existsSync(guest) && Date.now() < deadline) await delay(100);
        const bytes = fs.readFileSync(guest);
        fs.writeFileSync(path.join(out, 'guest.bin'), bytes);
        assert(bytes.length === 54 && lines.includes('exit=0x00000000'), 'Ordinary WOW did not complete');
        for (let phase = 0; phase < 3; ++phase) {
            const offset = 18 * phase;
            assert.equal(bytes.toString('ascii', offset, offset + 4), 'GEN1');
            assert.equal(bytes.readUInt16LE(offset + 4), phase);
            assert.equal(bytes.readUInt16LE(offset + 6), 0, 'WOW callback failed');
        }
    }
}

await withDosProbeSession(source, observer, async session => {
    for (const mode of grouped ? groups[selection] : [selection]) {
        const variants = !grouped ? [variant] : mode === 'sequence' ? ['0'] : ['0', '1'];
        let inputs;
        for (const ansi of variants) {
            const out = grouped ? path.join(root, mode + '-' + ansi) : root;
            if (grouped) fs.mkdirSync(out);
            inputs ??= inputsFor(out, mode === 'nested');
            await session(inputs, (stage, binary) => observe(mode, ansi, out, stage, binary));
            const witness = 'PASS ForceDOS ' + mode;
            fs.writeFileSync(path.join(out, 'result.txt'), witness + '\n');
            console.log(witness);
        }
    }
});
