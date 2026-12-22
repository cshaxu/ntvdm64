import assert from 'node:assert/strict';
import { createHash, randomUUID } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';
import { buildFixture, buildOwnedPath, fixtureOptions, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, packageBinaryRoot, verifiedPackageManifest } from './runtime-package.mjs';

const oem = 'ÇüéâäàåçêëèïîìÄÅÉæÆôöòûùÿÖÜ¢£¥₧ƒáíóúñÑªº¿⌐¬½¼¡«»░▒▓│┤╡╢╖╕╣║╗╝╜╛┐└┴┬├─┼╞╟╚╔╩╦╠═╬╧╨╤╥╙╘╒╓╫╪┘┌█▄▌▐▀αßΓπΣσµτΦΘΩδ∞φε∩≡±≥≤⌠⌡÷≈°∙·√ⁿ²■ ';
const fromCp437 = raw => Array.from(raw, byte => byte < 128 ? String.fromCharCode(byte) : oem[byte - 128]).join('');
const hex = number => '0x' + number.toString(16);
const hexBytes = raw => raw.toString('hex').replace(/(..)(?=.)/g, '$1 ');
const unavailable = { unavailable: 'Named region was unavailable during the snapshot' };

export async function buildPagedSnapshot(log) {
    const result = await buildFixture(['x64', 'ccpu-paged-snapshot'], { stdout: log, stderr: log + '.err' });
    assert.equal(result.exit, 0, 'CCPU paging snapshot build failed: ' + log);
    return path.join(repo, 'build/.ninja/fixtures-x64/ccpu-paged-snapshot.exe');
}

export function bindPagedMap(stage, map, workerInput = path.join(path.dirname(map), 'ntvdm.exe')) {
    const [{ sha256: inputSha256 } = {}] = verifiedPackageManifest(stage).filter(row => row.name.toLowerCase() === 'ntvdm.exe');
    assert(inputSha256 && hashFile(workerInput).toLowerCase() === inputSha256.toLowerCase(),
        'Link MAP must come from the selected package worker input');
    return fs.realpathSync(map);
}

function records(packet) {
    const named = new Map();
    for (let offset = 0; offset < packet.length;) {
        const end = packet.indexOf(10, offset);
        assert(end >= offset && end - offset <= 64, 'Malformed CCPU field header');
        const match = packet.toString('ascii', offset, end).match(/^(\w+) (\d+)$/);
        assert(match && !named.has(match[1]), 'Invalid or duplicate CCPU field');
        const count = Number(match[2]);
        const tail = end + 1 + count;
        assert(Number.isSafeInteger(count) && tail < packet.length && packet[tail] === 10, 'Truncated CCPU field');
        named.set(match[1], packet.subarray(end + 1, tail));
        offset = tail + 1;
    }
    return named;
}

function textRows(raw, stride, limit = 50) {
    const rows = [];
    for (let row = 0; row < Math.min(limit, Math.floor(raw.length / (80 * stride))); ++row) {
        const chars = Buffer.alloc(80);
        for (let column = 0; column < 80; ++column) chars[column] = raw[(row * 80 + column) * stride];
        const text = fromCp437(chars).trimEnd();
        if (text.replace(/^[\x00 ]+|[\x00 ]+$/g, '')) rows.push({ row, text });
    }
    return rows;
}

export function decodePagedSnapshot(packet, { pid, image, output, frozen, saveRam }) {
    const data = records(packet);
    const get = (key, size) => {
        const bytes = data.get(key);
        assert(bytes?.length === size, 'Unexpected size for CCPU field ' + key);
        return bytes;
    };
    const words = (key, count) => {
        const raw = get(key, count * 4);
        return Array.from({ length: count }, (_, i) => raw.readUInt32LE(4 * i));
    };
    function linear(key) {
        const raw = data.get(key);
        assert(raw && raw.length >= 28 && raw.readUInt32LE(4) === raw.length - 28, 'Broken linear field ' + key);
        const address = hex(raw.readUInt32LE(0));
        const count = raw.readUInt32LE(8);
        assert(count <= 4 && count % 2 === 0, 'Broken page walk ' + key);
        if (raw.length === 28) return { address };
        const walks = [];
        for (let i = 0; i < count; i += 2)
            walks.push({ pde: hex(raw.readUInt32LE(12 + 4 * i)), pte: hex(raw.readUInt32LE(16 + 4 * i)) });
        if (!walks.length) walks.push({});
        return { address, bytes: raw.subarray(28), walks };
    }

    const [base, quiesced] = words('meta', 2);
    assert.equal(quiesced, Number(frozen));
    const [ip] = words('_CCPU_IP', 1), registers = words('_CCPU_GR', 8), cr = words('_CCPU_CR', 4);
    const flags = words('_CCPU_FLAGS', 32), [cpl] = words('_CCPU_CPL', 1);
    const sr = get('_CCPU_SR', 216);
    const segments = Array.from({ length: 6 }, (_, i) => ({ selector: hex(sr.readUInt16LE(36 * i)),
        big: sr.readUInt32LE(36 * i + 24), base: hex(sr.readUInt32LE(36 * i + 28)), limit: hex(sr.readUInt32LE(36 * i + 32)) }));
    const result = { pid, nonAtomic: !frozen, quiescedDiagnostic: frozen, image, base: hex(base), ip: hex(ip),
        cr: cr.map(hex), cpuFlags: { if: flags[9], vm: flags[17], iopl: flags[12], cpl },
        registers: registers.map(hex), segments };
    const optionalHex = names => Object.fromEntries(names.filter(key => data.has(key)).map(key => [key, hexBytes(data.get(key))]));
    result.hostTimerDiagnostic = optionalHex(['_TimerEventUSec', '_CurrHeartBeat', '_LastTimeCounterZero',
        '_ticks_blocked', '_timer_int_enabled', '_timers']);
    if (saveRam) result.descriptorRegisters = optionalHex(['_CCPU_SAR', '_CCPU_STAR']);
    result.commandDelivery = {};
    for (const key of ['_IsFirstCall', '_DosEnvCreated', '_cchVDMEnv32']) {
        if (data.has(key)) result.commandDelivery[key] = words(key, 1)[0];
    }
    const namedWords = (key, keys) => Object.fromEntries(words(key, keys.length).map((value, index) => [keys[index], value]));
    if (data.has('_VDMInfo')) {
        result.commandDelivery.VDMInfo = namedWords('_VDMInfo', ['environmentBytes', 'desktopBytes', 'titleBytes', 'reservedBytes',
            'commandBytes', 'applicationBytes', 'pifBytes', 'directoryBytes', 'state']);
    }
    const bios = raw => raw?.length ? { biosMode: raw[0], biosColumns: raw.readUInt16LE(1),
        biosRows: raw[0x3b] + 1, biosCharHeight: raw.readUInt16LE(0x3c) } : unavailable;
    result.textGeometry = { physical: bios(data.get('bios')), currentLinear: bios(linear('linearBios').bytes) };
    for (const key of ['_now_width', '_now_height']) {
        if (data.has(key)) result.textGeometry[key] = get(key, 4).readInt32LE();
    }
    const serial = [];
    for (let i = 0; i < 4; ++i) {
        if (!data.has('serial' + i)) continue;
        serial.push({ adapter: i, ...namedWords('serial' + i, ['type', 'rx', 'dcbValid']) });
    }
    if (serial.length) result.serialAdapters = serial;
    if (data.has('guestLog')) {
        const raw = data.get('guestLog');
        result.residentGuestLog = { physical: hex(words('logOffset', 1)[0]), length: raw.length, text: fromCp437(raw) };
    }
    for (const label of ['code', 'stack']) {
        const { address, bytes, walks } = linear(label);
        result[label] = bytes ? { linear: address, bytes: [hexBytes(bytes), walks] } : { linear: address, ...unavailable };
    }
    if (data.has('timer')) {
        const { address, bytes, walks } = linear('timer');
        result.retailTimerDiagnostic = bytes ? { linear: address,
            words: Array.from({ length: 8 }, (_, i) => hex(bytes.readUInt32LE(4 * i))), walks } : unavailable;
    }
    const pixels = (name, stride) => data.get(name)?.length ? textRows(data.get(name), stride) : unavailable;
    result.textMemory = { physical: pixels('text', 2), paged: pixels('pagedText', 2) };
    Object.assign(result, optionalHex(['_EGA_planes', '_Video_mode', '_Currently_emulated_video_mode',
        '_IdleDisabledFromPIF', '_IdleNoActivity', '_ienabled']));
    if (data.get('egaText')?.length) {
        for (const stride of [4, 8]) result.textMemory['egaStride' + stride] = pixels('egaText', stride);
    }
    if (data.has('_PCDisplay')) {
        result.display = namedWords('_PCDisplay', ['modeChangeRequired', 'bytesPerLine', 'charsPerLine', 'charWidth',
            'charHeight', 'screenStart', 'screenHeightRaw', 'screenPointer', 'screenLength', 'displayDisabled']);
        if (data.get('screenText')?.length) {
            for (const stride of [2, 4]) result.textMemory['screenPointerStride' + stride] = pixels('screenText', stride);
        }
    }
    const ram = data.get('ram'), gaps = data.get('ramGaps');
    assert.equal(Boolean(ram), saveRam);
    if (ram) {
        assert(ram.length && gaps && gaps.length % 12 === 0, 'Broken owned RAM receipt');
        const unreadablePages = [];
        for (let i = 0; i < gaps.length; i += 12) {
            const offset = gaps.readUInt32LE(i), bytes = gaps.readUInt32LE(i + 4), error = gaps.readUInt32LE(i + 8);
            assert(bytes && offset + bytes <= ram.length, 'Invalid unreadable page extent');
            unreadablePages.push({ offset, bytes, error: 'Win32 error ' + error });
        }
        const ramFile = output.slice(0, -path.extname(output).length) + '.ram';
        fs.writeFileSync(ramFile, ram, { flag: 'wx' });
        result.ramSnapshot = { path: ramFile, bytes: ram.length, sha256: createHash('sha256').update(ram).digest('hex'),
            unreadablePages, unreadableFill: 'zero, not observed guest bytes' };
    }
    return result;
}

export async function capturePagedSnapshot(helper, pin, map, target, { freeze = false, saveRam = false } = {}) {
    const output = buildOwnedPath(target);
    assert(output.toLowerCase().endsWith('.json') && !fs.existsSync(output), 'Expected fresh JSON snapshot evidence');
    const { pid, image, created } = pin;
    assert(Number.isInteger(pid) && pid > 0 && /^[0-9a-f]{16}$/i.test(created), 'Expected pinned worker identity');
    const packet = output + '.' + randomUUID() + '.packet';
    const error = output + '.stderr';
    assert(!fs.existsSync(error), 'Snapshot evidence already exists');
    try {
        const result = await runOwned(helper, [String(pid), image, created, map, freeze ? '1' : '0', saveRam ? '1' : '0'],
            { stdout: packet, stderr: error, timeout: saveRam ? 60000 : 15000 });
        if (result.exit !== 0) return { exit: result.exit };
        const snapshot = decodePagedSnapshot(fs.readFileSync(packet), { pid, image, output, frozen: freeze, saveRam });
        try {
            fs.writeFileSync(output, JSON.stringify(snapshot, null, 2) + '\n', { flag: 'wx' });
        } catch (error) {
            if (snapshot.ramSnapshot) fs.unlinkSync(snapshot.ramSnapshot.path);
            throw error;
        }
        return { exit: 0, snapshot };
    } finally {
        fs.rmSync(packet, { force: true });
    }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
    const flag = new Set(['--freeze', '--save-ram']);
    const args = process.argv.slice(2);
    const { Pid, Created, Stage, Map: map, Output, WorkerInput } = fixtureOptions(
        ['Pid', 'Created', 'Stage', 'Map', 'Output'], ['WorkerInput'], args.filter(item => !flag.has(item)));
    const stage = inspectPhysicalRuntimeStage(Stage);
    const image = path.join(packageBinaryRoot(stage.root), 'ntvdm.exe');
    const selected = bindPagedMap(stage.root, map, WorkerInput);
    const output = buildOwnedPath(Output);
    const helper = await buildPagedSnapshot(output + '.build');
    const result = await capturePagedSnapshot(helper, { pid: Number(Pid), image, created: Created }, selected, output,
        { freeze: args.includes('--freeze'), saveRam: args.includes('--save-ram') });
    if (result.snapshot) console.log(JSON.stringify(result.snapshot, null, 2));
    process.exitCode = result.exit;
}
