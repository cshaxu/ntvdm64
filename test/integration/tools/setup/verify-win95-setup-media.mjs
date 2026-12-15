import assert from 'node:assert/strict';
import fs from 'node:fs';
import { crc32 } from 'node:zlib';
import path from 'node:path';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../../support/fixture-process.mjs';

const { Source, Payload, Output, Scripts, Media = '95', RetainPrepared = '0' } = fixtureOptions(['Source', 'Payload', 'Output'], ['Scripts', 'Media', 'RetainPrepared']);
assert(['0', '1'].includes(RetainPrepared));
const source = fs.realpathSync(Source);
const payload = fs.realpathSync(Payload);
const scripts = fs.realpathSync(Scripts ?? path.join(repo, 'tools/win95-setup'));
const output = freshEvidence('Output', ['--output', Output]);
const media = path.join(output, 'media with spaces');
const commandEnvironment = { ...process.env, PATH: process.env.SystemRoot + '\\System32;' + process.env.SystemRoot };
for (const name of Object.keys(commandEnvironment)) {
    if (name.toLowerCase() === 'path' && name !== 'PATH') delete commandEnvironment[name];
}
const work = path.join(output, 'cabinet-preparation');
fs.mkdirSync(media);
const originals = new Map();
for (const entry of fs.readdirSync(source, { withFileTypes: true })) {
    if (!entry.isFile()) continue;
    const input = path.join(source, entry.name);
    originals.set(entry.name, hashFile(input));
    fs.copyFileSync(input, path.join(media, entry.name));
}
const cabinet = path.join(payload, 'CAB.EXE');
const formats = {
    me: { count: 27, changed: ['BASE2.CAB', 'MINI1.CAB', 'PRECOPY1.CAB'],
        groups: { 'MINI.CAB': ['mouse.drv'], 'PRECOPY1.CAB': ['command.com', 'layout1.inf', 'layout2.inf', 'predrv.inf'],
            'BASE2.CAB': ['mouse.drv'] } },
    95: { count: 29, changed: ['MINI1.CAB', 'PRECOPY1.CAB', 'PRECOPY2.CAB', 'WIN95_10.CAB'],
        groups: { 'MINI.CAB': ['mouse.drv'], 'PRECOPY1.CAB': ['command.com', 'layout.inf'], 'WIN95_03.CAB': ['mouse.drv'] } },
    98: { count: 76, changed: ['BASE5.CAB', 'BASE6.CAB', 'MINI1.CAB', 'PRECOPY2.CAB', 'PRECOPY3.CAB'],
        groups: { 'MINI.CAB': ['mouse.drv'], 'PRECOPY1.CAB': ['command.com', 'layout1.inf', 'layout2.inf'],
            'CATALOG4.CAB': ['command.com', 'mouse.drv'] } }
};
const expected = formats[Media];
assert(expected, 'Expected --media 95, 98 or me');
const changedNames = expected.changed;
const file = name => path.join(media, name);
const payloadFile = name => path.join(payload, name);
const scriptFile = name => path.join(scripts, name);
const members = [];
const preparedCabinets = [];
const steps = [];

async function command(name, script, args, expectedSuccess = true) {
    let stdin;
    if (script === 'APPLY.CMD' || script === 'UNAPPLY.CMD') {
        assert.equal(payload.toLowerCase(), fs.realpathSync(path.join(repo, 'assets/release')).toLowerCase());
        stdin = path.join(output, name + '.input.txt');
        fs.writeFileSync(stdin, args[0] + '\r\n');
        args = [];
    }
    const cmd = cmdLine(scriptFile(script), args);
    const result = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', cmd], {
        timeout: 360000, windowsVerbatimArguments: true, stdin, env: commandEnvironment,
        stdout: path.join(output, name + '.log'), stderr: path.join(output, name + '.err')
    });
    steps.push({ name, exit: result.exit, expectedSuccess });
    assert.equal(result.exit === 0, expectedSuccess, name + ' unexpected exit ' + result.exit);
}
function header(bytes) {
    assert(bytes.length >= 36 && bytes.toString('ascii', 0, 4) === 'MSCF', 'Invalid native cabinet output');
    const folders = bytes.readUInt16LE(26);
    const members = bytes.readUInt16LE(28);
    const flags = bytes.readUInt16LE(30);
    assert(!(flags & 4), 'Reserved cabinet header');
    let table = 36;
    for (const bit of [1, 2]) {
        if (!(flags & bit)) continue;
        for (let count = 0; count < 2; ++count) {
            const end = bytes.indexOf(0, table);
            assert(end >= table, 'Truncated cabinet linkage');
            table = end + 1;
        }
    }
    assert(table + 8 * folders <= bytes.length, 'Truncated cabinet folder table');
    return { folders, members, flags, table };
}
function compressedFolder(bytes, table, index) {
    const row = table + index * 8;
    const start = bytes.readUInt32LE(row);
    const blocks = bytes.readUInt16LE(row + 4);
    let end = start;
    for (let block = 0; block < blocks; ++block) {
        assert(end + 8 <= bytes.length, 'Truncated data record');
        end += 8 + bytes.readUInt16LE(end + 4);
    }
    assert(end <= bytes.length, 'Truncated compressed folder');
    return { metadata: bytes.subarray(row + 4, row + 8), data: bytes.subarray(start, end) };
}
function verifyOriginalStreams(original, adapted) {
    const old = header(original);
    const next = header(adapted);
    assert(next.folders === old.folders || next.folders === old.folders + 1, 'Unexpected folder count');
    assert(original.subarray(30, old.table).equals(adapted.subarray(30, next.table)), 'Cabinet linkage changed');
    const insert = old.flags & 2 ? old.folders - 1 : old.folders;
    for (let index = 0; index < old.folders; ++index) {
        const expected = compressedFolder(original, old.table, index);
        const actual = compressedFolder(adapted, next.table, index + Number(next.folders > old.folders && index >= insert));
        assert(expected.metadata.equals(actual.metadata), 'Original compression metadata changed');
        assert(expected.data.equals(actual.data), 'Original compressed bytes changed');
    }
}

await command('prepare', 'PREPARE-CABS.CMD', [media, work, cabinet, payloadFile('MOUSE.DRV'),
    payloadFile('INI.EXE'), payloadFile('COMMAND.COM'), payloadFile('winlogo.exe')]);
function checkCrcTable(original, updated, cabinetPath) {
    let rows = 0, changed = 0, active = false;
    const expectedBytes = fs.readFileSync(original, 'latin1').replace(/^[^\r\n]+/gm, line => {
        if (line.startsWith('[')) active = line.toLowerCase() === '[setup.cabs.crc]';
        if (!active || line.startsWith('[') || line.startsWith(';')) return line;
        const [, name, value] = /^([\w.-]+\.cab),(\d+)$/i.exec(line);
        assert.equal(crc32(fs.readFileSync(path.join(source, name))) & 65535, Number(value), name);
        const next = crc32(fs.readFileSync(cabinetPath(name))) & 65535;
        ++rows;
        if (next !== Number(value)) ++changed;
        return name + ',' + next;
    });
    assert.equal(rows, 23);
    assert.equal(changed, 1);
    assert(fs.readFileSync(updated).equals(Buffer.from(expectedBytes, 'latin1')), 'Incorrect PREDRV bytes');
    return { rows, changed };
}
const verifiedCatalogues = {
    me: { 'layout1.inf': { 'command.com': ['1'] }, 'layout2.inf': { 'mouse.drv': ['2'] } },
    95: { 'layout.inf': { 'mouse.drv': ['10'], 'command.com': ['1'] } },
    98: { 'layout1.inf': { 'command.com': ['2', '6'] }, 'layout2.inf': { 'mouse.drv': ['6'] } }
};
assert.deepEqual(fs.readdirSync(path.join(work, 'sets')).map(name => name.toUpperCase()).sort(), Object.keys(expected.groups).sort());
for (const [first, replacements] of Object.entries(expected.groups)) {
    const group = path.join(work, 'sets', first);
    const extracted = path.join(output, 'inspect-' + first);
    const extraction = await runOwned(cabinet, ['extract', path.join(group, first), extracted], {
        timeout: 120000, stdout: extracted + '.log', stderr: extracted + '.err'
    });
    assert.equal(extraction.exit, 0, 'Cannot extract ' + first);
    const originalFiles = path.join(group, 'files');
    const extractedFiles = path.join(extracted, 'files');
    const inputNames = fs.readdirSync(originalFiles);
    assert.equal(fs.readdirSync(extractedFiles).length, inputNames.length, 'Member count changed: ' + first);
    for (const member of inputNames) {
        const name = member.toLowerCase();
        const file = path.join(extractedFiles, member);
        const changed = replacements.includes(name);
        const catalogue = verifiedCatalogues[Media][name];
        if (changed && name === 'predrv.inf') {
            checkCrcTable(path.join(originalFiles, member), file, cab => {
                const staged = path.join(work, 'sets/BASE2.CAB', cab);
                return fs.existsSync(staged) ? staged : path.join(source, cab);
            });
        } else if (changed && catalogue) {
            const rows = fs.readFileSync(file, 'latin1').split(/\r?\n/);
            for (const [key, disks] of Object.entries(catalogue)) {
                const entries = rows.filter(row => row.toLowerCase().startsWith(key + '='));
                assert.equal(entries.length, disks.length, 'Wrong catalog occurrence count for ' + key);
                entries.forEach((row, index) => {
                    const fields = row.slice(row.indexOf('=') + 1).split(',');
                    assert.equal(fields[0], disks[index], 'Catalog remapped the cabinet');
                    assert.equal(Number(fields[2]), fs.statSync(payloadFile(key)).size, 'Wrong catalog size');
                    assert(!fields[3], 'Original checksum was retained');
                });
            }
        } else {
            const input = changed ? payloadFile(member) : path.join(originalFiles, member);
            assert.equal(hashFile(file), hashFile(input), 'Cabinet member differs: ' + first + '/' + member);
        }
        members.push({ group: first, member, sha256: hashFile(file), replaced: changed });
    }
    for (const cab of fs.readdirSync(group).filter(item => /\.cab$/i.test(item))) {
        const original = fs.readFileSync(file(cab));
        const adapted = fs.readFileSync(path.join(group, cab));
        const changed = !original.equals(adapted);
        // Payload and catalogue edits may each add a folder in the same cabinet.
        const intermediate = path.join(work, 'payload', first, cab);
        if (fs.existsSync(intermediate)) {
            const payloadBytes = fs.readFileSync(intermediate);
            verifyOriginalStreams(original, payloadBytes);
            verifyOriginalStreams(payloadBytes, adapted);
        } else if (changed) verifyOriginalStreams(original, adapted);
        preparedCabinets.push({ name: cab.toUpperCase(), changed });
    }
}
assert.deepEqual(preparedCabinets.filter(row => row.changed).map(row => row.name).sort(), changedNames);
assert.equal(members.filter(row => row.replaced).length, Object.values(expected.groups).flat().length);
assert.equal([...originals.keys()].filter(name => /\.cab$/i.test(name)).length, expected.count);

await command('apply', 'APPLY.CMD', [media, payload]);
const stagedVmd = path.join(media, 'PATCH/VMD.VXD');
assert.equal(fs.existsSync(stagedVmd), Media === 'me');
if (fs.existsSync(stagedVmd)) assert.equal(hashFile(stagedVmd), hashFile(path.join(scripts, 'VMD.VXD')));
assert.equal(hashFile(path.join(media, 'PATCH/LOGO.SYS')), hashFile(path.join(work, 'LOGO.SYS')), 'Artwork deployment differs');
let crcTable;
if (Media === 'me') {
    const deployed = path.join(output, 'applied-catalogues');
    const unpack = await runOwned(cabinet, ['extract', file('PRECOPY1.CAB'), deployed], {
        timeout: 120000, stdout: deployed + '.log', stderr: deployed + '.err'
    });
    assert.equal(unpack.exit, 0);
    crcTable = checkCrcTable(path.join(work, 'catalogs/PRECOPY1.CAB/files/predrv.inf'),
        path.join(deployed, 'files/predrv.inf'), file);
}
const patch = file('PATCH');
const logo = hashFile(path.join(patch, 'LOGO.SYS'));
{
    const embedded = path.join(output, 'embedded.sys');
    const decode = await runOwned(payloadFile('winlogo.exe'),
        [path.join(work, 'catalogs/PRECOPY1.CAB/files/WINBOOT.SYS'), embedded],
        {stdout:embedded + '.log', stderr:embedded + '.err', timeout:10000});
    assert.equal(decode.exit, 0);
    assert.equal(logo, hashFile(embedded));
}
for (const name of ['W9XFAT.SYS', 'W9XFAT.DLL', 'w9xcore.sys', 'w9xcore.386', 'w9xlfn.386', 'W9XLFN.DLL', 'w9xtimer.386', 'W9XTIMER.DLL', 'PIF.EXE', 'INI.EXE']) {
    assert.equal(hashFile(path.join(patch, name)), hashFile(payloadFile(name)), 'Deployed payload mismatch: ' + name);
}
assert(!fs.existsSync(path.join(patch, 'MOUSE.DRV')), 'Mouse belongs only in installation cabinets');
assert.equal(hashFile(path.join(patch, 'SETUP.CMD')), hashFile(scriptFile('SETUP.CMD')));
for (const name of ['FINISH.CMD', 'INSTALL.CMD', 'DATA', 'CABWORK']) {
    assert(!fs.existsSync(path.join(patch, name)), 'Unexpected setup entry or stage: ' + name);
}
const backups = fs.readdirSync(media).filter(name => /\.CAB\.BAK$/i.test(name)).sort();
assert.deepEqual(backups.map(name => name.slice(0, -4).toUpperCase()).sort(), changedNames);
const adapted = new Map();
for (const [name, digest] of originals) {
    if (!/\.cab$/i.test(name)) continue;
    const hash = hashFile(file(name));
    assert.equal(hash !== digest, changedNames.includes(name.toUpperCase()), 'Wrong changed set: ' + name);
    adapted.set(name, hash);
}
for (const name of backups) {
    const original = [...originals.keys()].find(key => key.toLowerCase() === name.slice(0, -4).toLowerCase());
    assert.equal(hashFile(file(name)), originals.get(original), 'Backup differs: ' + name);
}
async function rejectRestore(name, member) {
    const before = fs.readFileSync(member);
    const damaged = Buffer.from(before);
    damaged[0] ^= 1;
    fs.writeFileSync(member, damaged);
    try {
        await command(name, 'UNAPPLY.CMD', [media], false);
        for (const [cab, digest] of adapted) {
            if (file(cab).toLowerCase() !== member.toLowerCase()) assert.equal(hashFile(file(cab)), digest, 'Failed restore changed another cabinet');
        }
        assert(fs.readFileSync(member).equals(damaged), 'Refusal changed its input');
    } finally {
        fs.writeFileSync(member, before);
    }
}
// These copies contain only files used by recovery. Recreate each rename
// boundary from the actual published payload and real cabinet bytes.
await command('repeat', 'APPLY.CMD', [media, payload], false);
for (const [name, digest] of adapted) assert.equal(hashFile(file(name)), digest);
const order = fs.readFileSync(path.join(patch, 'CABNEW.TXT'), 'ascii').trim().split(/\r?\n/).map(row => row.split('|')[1]);
assert.deepEqual(order.map(n => n.toUpperCase()).sort(), changedNames);
for (const phase of ['apply', 'restore']) {
    const interrupted = path.join(output, 'interrupted-' + phase);
    const kit = path.join(interrupted, 'PATCH');
    fs.cpSync(patch, kit, { recursive: true });
    for (const [index, name] of order.entries()) {
        const current = path.join(interrupted, name);
        const old = file(name + '.BAK');
        if (phase === 'apply' && index > 0) {
            fs.copyFileSync(file(name), path.join(kit, name));
            fs.copyFileSync(old, index === 1 ? current + '.BAK' : current);
        } else if (phase === 'restore' && index === 0) {
            fs.copyFileSync(old, current);
        } else {
            fs.copyFileSync(old, current + '.BAK');
            fs.copyFileSync(file(name), current);
        }
    }
    if (phase === 'apply') {
        const pending = path.join(kit, order[1]);
        fs.appendFileSync(pending, 'changed');
        await command('reject-staged', 'UNAPPLY.CMD', [interrupted], false);
        assert.equal(hashFile(path.join(interrupted, order[0])), hashFile(file(order[0])));
        assert(!fs.existsSync(path.join(interrupted, order[1])));
        fs.copyFileSync(file(order[1]), pending);
    }
    await command('resume-' + phase, 'UNAPPLY.CMD', [interrupted]);
    for (const name of order) assert.equal(hashFile(path.join(interrupted, name)), hashFile(file(name + '.BAK')));
    assert.deepEqual(fs.readdirSync(interrupted).map(n => n.toUpperCase()).sort(), changedNames);
}
await rejectRestore('reject-backup', file(backups[0]));
await rejectRestore('reject-current', file(backups[0].slice(0, -4)));
fs.writeFileSync(path.join(patch, 'USER.TXT'), 'keep', { flag: 'wx' });
await command('unapply', 'UNAPPLY.CMD', [media]);
for (const [name, digest] of originals) {
    assert.equal(hashFile(file(name)), digest, 'Restored media differs: ' + name);
    assert.equal(hashFile(path.join(source, name)), digest, 'Original source changed: ' + name);
}
assert(!fs.readdirSync(media).some(name => /\.BAK$/i.test(name)));
assert.deepEqual(fs.readdirSync(patch), ['USER.TXT']);
assert.equal(fs.readFileSync(path.join(patch, 'USER.TXT'), 'utf8'), 'keep');
assert(!fs.existsSync(file('SETUP.CMD')), 'Legacy setup entry appeared');
// Remove only the sentinel created by this fixture. A clean reapply should
// produce exactly the same changed set with intact originals.
fs.unlinkSync(path.join(patch, 'USER.TXT'));
fs.rmdirSync(patch);
await command('reapply', 'APPLY.CMD', [media, payload]);
for (const [name, digest] of adapted) assert.equal(hashFile(file(name)), digest, 'Reapply differs: ' + name);
for (const name of order) assert.equal(hashFile(file(name + '.BAK')), hashFile(path.join(source, name)));
assert.equal(hashFile(path.join(patch, 'SETUP.CMD')), hashFile(scriptFile('SETUP.CMD')));
assert(!fs.readdirSync(media).some(n => /^CABWORK-/i.test(n)));
if (RetainPrepared === '0') {
    await command('restore-again', 'UNAPPLY.CMD', [media]);
    for (const [name, digest] of originals) assert.equal(hashFile(file(name)), digest);
    assert(!fs.existsSync(patch));
}
writeJson(path.join(output, 'result.json'), { passed: true, retained: RetainPrepared === '1', logo, files: originals.size, cabinets: preparedCabinets,
    members, changedNames, crcTable, steps, sourceUnchanged: true, unrelatedPatchPreserved: true });
console.log('PASS setup preparation, stream preservation and media recovery (' + members.length + ' members)');
