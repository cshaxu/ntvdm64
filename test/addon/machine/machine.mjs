import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildEnvironment, hashFile, repo, runOwned, writeJson }
    from '../../support/fixture-process.mjs';
import { vectorInput } from '../vector-input.mjs';
import { copyVerifiedGuestArchiveMembers, verifiedGuestArchiveMember } from '../../support/guest-archive.mjs';

export const machineBuild = path.join(repo, 'build/.ninja/win95-machine-tests');
export const machine = path.join(machineBuild, 'win95-machine-tests.exe');

export async function buildMachine(archive, out, capture) {
    const env = await buildEnvironment('x64');
    const build = await runOwned(path.join(env.NTVDM_CMAKE_BIN, 'cmake.exe'),
        ['-DFIXTURE_BUILD=' + machineBuild, '-DFIXTURE_TARGET=win95-machine-tests',
            '-DUNICORN_ARCHIVE=' + archive, '-P', path.join(repo, 'tools/build/BuildFixtureGraph.cmake')],
        { capture, env, stdout: path.join(out, 'build.txt'),
            stderr: path.join(out, 'build.stderr'), timeout: 180000 });
    assert.equal(build.exit, 0, 'Machine fixture build failed: ' + (capture ? out : path.join(out, 'build.txt')));
    // Input preparation consumes only the exit status. Standalone machine runs publish provenance.
    if (capture) return build;
    return { ...build, sdkArchiveSha256: hashFile(archive), fixtureSha256: hashFile(machine) };
}

export async function runMachine({ Case, Driver, Listing, kernels, samples, original, originalHash, out, build, capture, signal, ntio }) {
    const payload = Driver ? fs.realpathSync(Driver) : path.join(machineBuild, Case + '.bin');
    assert(fs.statSync(payload, {throwIfNoEntry: false})?.isFile(), 'Missing machine input: ' + payload);
    const listing = Listing && fs.realpathSync(Listing);
    const source = Case === 'krnl' && path.join(repo, 'src/addon/win3x-win95-drv/krnlexec-sys/krnlexec.asm');
    const provenance = Case === 'krnl' ? {
        source: hashFile(source), samples: samples.map(file => ({ path: file, sha256: hashFile(file) }))
    } : undefined;
    let inputs = original ? [original] : [];
    let stdin;
    if (Case === 'compat') {
        ntio ??= verifiedGuestArchiveMember('WINNT/SYSTEM32/NTIO.SYS');
        assert.equal(ntio.sha256, '560532C538BBCEF4DDA5FFF0F9146E906F7ADC3AF5765D342A6DF080EDB58F02');
        stdin = vectorInput([compatOffsets(listing, payload), ntio.bytes]);
    }
    if (Case === 'krnl') {
        const [guest] = copyVerifiedGuestArchiveMembers(out, [['WINNT/SYSTEM32/NTDOS.SYS', 'ntdos.sys']]);
        assert.equal(guest.sha256, '66CDD0AB42E21058926A946DED7F19E080404DD703F801B4003DEAFEAC93BE85');
        provenance.ntdos = guest.sha256;
        inputs = [writeKrnlOffsets(source, listing, payload, out), guest.path, String(kernels.length), ...samples];
    }
    const report = path.join(out, 'test.txt');
    const execution = await runOwned(machine, [Case, payload, ...inputs],
        { capture, signal, stdin, stdout: report, stderr: report + '.err', timeout: 30000 });
    assert.equal(execution.exit, 0, 'Instruction fixture failed: ' + (capture ? out : report + '.err'));
    if (original) assert.equal(hashFile(original), originalHash, 'Original input changed');
    const result = (capture?.stdout ?? fs.readFileSync(report, 'utf8')).trim();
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
    const { sdkArchiveSha256, fixtureSha256, ...invocation } = build;
    const receipt = { case: Case, sdkArchiveSha256, fixtureSha256,
        payloadSha256: hashFile(payload), originalSha256: originalHash || ntio?.sha256,
        listingSha256: listing ? hashFile(listing) : undefined,
        provenance, build: invocation, execution, result: details ?? result };
    if (!capture) writeJson(path.join(out, 'receipt.json'), receipt);
    return receipt;
}

function compatOffsets(listing, driver) {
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
    return offsetBytes(names, offsets, driver);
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
    const file = path.join(output, 'krnl-offsets.bin');
    fs.writeFileSync(file, offsetBytes(names, offsets, driver), { flag: 'wx' });
    return file;
}

function offsetBytes(names, offsets, driver) {
    const length = fs.statSync(driver).size;
    const data = Buffer.alloc(names.length * 4);
    for (const [index, name] of names.entries()) {
        const address = offsets.get(name);
        assert(address !== undefined && address < length, 'Missing or invalid machine-test symbol: ' + name);
        data.writeUInt32LE(address, index * 4);
    }
    return data;
}
