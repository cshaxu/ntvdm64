import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson }
    from '../../support/fixture-process.mjs';
import { copyVerifiedGuestArchiveMembers } from '../observation/guest-archive.mjs';

const sampleOptions = new Map([['--kernel', []], ['--non-kernel', []]]);
const remaining = [];
const args = process.argv.slice(2);
for (let i = 0; i < args.length; i += 2) {
    const group = sampleOptions.get(args[i]);
    if (!group) remaining.push(...args.slice(i, i + 2));
    else {
        assert(args[i + 1] && !args[i + 1].startsWith('--'), 'Expected sample path after ' + args[i]);
        group.push(fs.realpathSync(args[i + 1]));
    }
}
const { Case, SdkArchive, OutputRoot, Rmm, Driver, Listing, Vmm } = fixtureOptions(
    ['Case', 'SdkArchive', 'OutputRoot'], ['Rmm', 'Driver', 'Listing', 'Vmm'], remaining);
assert(['rmm', 'ios', 'compat', 'krnl', 'pdb'].includes(Case), 'Expected rmm, ios, compat, krnl or pdb');
assert(['compat', 'krnl'].includes(Case) ? Driver && Listing : !Driver && !Listing,
    'Supply the matching driver and listing only for compat or krnl');
const kernels = sampleOptions.get('--kernel');
const nonKernels = sampleOptions.get('--non-kernel');
const samples = [...kernels, ...nonKernels];
if (Case === 'krnl') {
    assert(kernels.length >= 6 && nonKernels.length >= 3, 'Expected at least six kernel and three ordinary NE samples');
    assert.equal(new Set(samples.map(file => file.toLowerCase())).size, samples.length, 'Sample paths must be distinct');
} else assert.equal(samples.length, 0, 'Launch samples apply only to krnl');
assert.equal(Boolean(Rmm), Case === 'rmm', 'Specify original RMM.PDR only for the rmm test');
assert.equal(Boolean(Vmm), Case === 'pdb', 'Specify the expanded original VMM32 only for the pdb test');
const inputImage = Rmm || Vmm;
const original = inputImage && fs.realpathSync(inputImage);
const originalHash = original && hashFile(original);
if (Rmm) {
    assert.equal(originalHash, '209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0',
        'Expected the admitted original RMM.PDR');
}
if (Vmm) {
    assert.equal(originalHash, 'BAE0A8C385DA1E1E5F0DF920E54ED0FCB72EF1255234763B7AA8A0A643AF1C0C',
        'Expected the admitted original expanded VMM32');
}
const out = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const archive = fs.realpathSync(SdkArchive);
const script = path.join(repo, 'test/integration/setup/build-win95-machine-tests.cmd');
const build = await runOwned(process.env.ComSpec || 'cmd.exe',
    ['/d', '/v:off', '/s', '/c', cmdLine(script, [archive, Case])],
    { stdout: path.join(out, 'build.txt'), stderr: path.join(out, 'build.stderr'), windowsVerbatimArguments: true,
        timeout: 180000 });
assert.equal(build.exit, 0, 'Machine fixture build failed: ' + path.join(out, 'build.txt'));
const cache = path.join(repo, 'build/.ninja/win95-machine-tests');
const tester = path.join(cache, 'win95-machine-tests.exe');
const payload = Driver ? fs.realpathSync(Driver) : path.join(cache, Case + '.bin');
const listing = Listing && fs.realpathSync(Listing);
const source = Case === 'krnl' && path.join(repo, 'src/addon/win3x-win95-drv/krnlexec-sys/krnlexec.asm');
const provenance = Case === 'krnl' ? {
    source: hashFile(source), samples: samples.map(file => ({ path: file, sha256: hashFile(file) }))
} : undefined;
let inputs = original ? [original] : [];
let ntio;
if (Case === 'compat') {
    [ntio] = copyVerifiedGuestArchiveMembers(out, [['WINNT/SYSTEM32/NTIO.SYS', 'ntio.sys']]);
    assert.equal(ntio.sha256, '560532C538BBCEF4DDA5FFF0F9146E906F7ADC3AF5765D342A6DF080EDB58F02');
    inputs = [writeCompatOffsets(listing, payload, out), ntio.path];
}
if (Case === 'krnl') {
    const [guest] = copyVerifiedGuestArchiveMembers(out, [['WINNT/SYSTEM32/NTDOS.SYS', 'ntdos.sys']]);
    assert.equal(guest.sha256, '66CDD0AB42E21058926A946DED7F19E080404DD703F801B4003DEAFEAC93BE85');
    provenance.ntdos = guest.sha256;
    inputs = [writeKrnlOffsets(source, listing, payload, out), guest.path, String(kernels.length), ...samples];
}
const report = path.join(out, 'test.txt');
const execution = await runOwned(tester, [Case, payload, ...inputs],
    { stdout: report, stderr: report + '.err', timeout: 30000 });
assert.equal(execution.exit, 0, 'Instruction fixture failed: ' + report + '.err');
if (original) assert.equal(hashFile(original), originalHash, 'Original input changed');
const result = fs.readFileSync(report, 'utf8').trim();
const details = Case === 'rmm' ? undefined : JSON.parse(result);
if (details) assert.equal(details.result, 'pass');
else assert.match(result, /^PASS real adapter instructions:/);
if (provenance) {
    for (const item of provenance.samples) assert.equal(hashFile(item.path), item.sha256);
    for (const row of details.cases) {
        if (row.inputIndex === undefined) continue;
        row.input = samples[row.inputIndex];
        delete row.inputIndex;
    }
}
writeJson(path.join(out, 'receipt.json'), { case: Case, sdkArchiveSha256: hashFile(archive),
    fixtureSha256: hashFile(tester), payloadSha256: hashFile(payload), originalSha256: originalHash || ntio?.sha256,
    listingSha256: listing ? hashFile(listing) : undefined,
    provenance, build, execution, result: details ?? result });
console.log(result);

function writeCompatOffsets(listing, driver, output) {
    const names = ['request', 'ios_prepare', 'k_counter', 'k_return_hook', 'multiplex', 'd_read_vector', 'd_swap',
        'd_int19', 'lpt_strategy', 'lpt_interrupt', 'com_interrupt', 'k_int16_entry', 'collect_rmd',
        'd_int13', 'a_bios_a20_callback', 'rmd_ready', 'r_count', 'r_himem_header', 'interrupt', 'a_versions', 'a_version', 'a_old_21', 'a_handler', 'a_old_2f', 'a_agent_version', 'logo_validate', 'logo_header', 'a_xms', 'a_xms_entry', 'root_dispatch',
        'root_parse_options', 'logo_parse_options', 'root_path', 'logo_path', 'logo_enabled'];
    const offsets = new Map();
    let pending = [];
    for (const line of fs.readFileSync(listing, 'utf8').split(/\r?\n/)) {
        const label = line.slice(40).trim().match(/^([A-Za-z_]\w*):?(?:\s+(?:db|dw|dd|times)\b|:$)/);
        if (label) pending.push(label[1]);
        const address = line.match(/^\s*\d+\s+([0-9A-F]{8})\s/);
        if (!address) continue;
        for (const name of pending) offsets.set(name, parseInt(address[1], 16));
        pending = [];
    }
    return writeOffsets(names, offsets, driver, path.join(output, 'compat-offsets.bin'));
}

function writeKrnlOffsets(source, listing, driver, output) {
    const names = ['old21', 'dosdata', 'flagoff', 'path', 'matched', 'armed', 'exec_hook', 'inspect', 'request', 'interrupt'];
    const addressed = fs.readFileSync(listing, 'utf8').split(/\r?\n/)
        .map(line => line.match(/^\s*(\d+)\s+([0-9A-F]{8})\s/)).filter(Boolean);
    const offsets = new Map();
    fs.readFileSync(source, 'utf8').split(/\r?\n/).forEach((line, index) => {
        const label = line.match(/^([A-Za-z_]\w*)(?::|\s+(?:d[bwdq]|times)\s)/);
        if (!label || !names.includes(label[1])) return;
        const next = addressed.find(row => Number(row[1]) >= index + 1);
        if (next) offsets.set(label[1], parseInt(next[2], 16));
    });
    return writeOffsets(names, offsets, driver, path.join(output, 'krnl-offsets.bin'));
}

function writeOffsets(names, offsets, driver, file) {
    const length = fs.statSync(driver).size;
    const data = Buffer.alloc(names.length * 4);
    for (const [index, name] of names.entries()) {
        const address = offsets.get(name);
        assert(address !== undefined && address < length, 'Missing or invalid machine-test symbol: ' + name);
        data.writeUInt32LE(address, index * 4);
    }
    fs.writeFileSync(file, data, { flag: 'wx' });
    return file;
}
