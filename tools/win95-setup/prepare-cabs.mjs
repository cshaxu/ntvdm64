import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';

const [media, work, cab, mouse, ini, command, ...extra] = process.argv.slice(2);
if (!command || extra.length) throw Error('Expected media, fresh work, CAB.EXE, MOUSE.DRV, INI.EXE and COMMAND.COM');
const payloads = new Map([['mouse.drv', mouse], ['command.com', command]]);
const run = (exe, args) => execFileSync(exe, args, {
    encoding: 'utf8', windowsHide: true, maxBuffer: 32 * 1024 * 1024,
    stdio: ['ignore', 'pipe', 'inherit']
});
const key = name => name.toLowerCase();
const cabinets = new Map();
const members = [];
for (const record of run(cab, ['scan', media]).trimEnd().split(/\r?\n/)) {
    const [kind, name, ...fields] = record.split('\t');
    if (kind === 'cabinet') {
        const [id, index, next = ''] = fields;
        cabinets.set(key(name), { name, id, index: Number(index), next });
    } else if (kind === 'member') {
        const [member, size] = fields;
        const cabinet = cabinets.get(key(name));
        if (!cabinet) throw Error('Member without a cabinet: ' + member);
        members.push({ cabinet, name: member, size: Number(size) });
    } else throw Error('Invalid CAB scan record: ' + record);
}

for (const cabinet of cabinets.values()) {
    if (!cabinet.next) continue;
    const next = cabinets.get(key(cabinet.next));
    if (!next || next.previous || next.id !== cabinet.id || next.index !== cabinet.index + 1) {
        throw Error('Invalid cabinet continuation from ' + cabinet.name + ' to ' + cabinet.next);
    }
    next.previous = cabinet;
}
function head(cabinet) {
    while (cabinet.previous) cabinet = cabinet.previous;
    return cabinet;
}

const requested = members.filter(({ name }) => payloads.has(key(name)));
for (const name of payloads.keys()) {
    if (!requested.some(member => key(member.name) === name)) throw Error('Missing setup member: ' + name);
}
const catalogues = members.filter(({ name }) => /^layout\d*\.inf$/i.test(name));
if (!catalogues.length) throw Error('No Setup layout catalogs found in the media');

fs.mkdirSync(work);
const sets = path.join(work, 'sets');
fs.mkdirSync(sets);
const replacements = new Map();
function replace(member, file) {
    const root = head(member.cabinet);
    if (!replacements.has(root)) replacements.set(root, []);
    replacements.get(root).push('--replace', member.name, file);
}
for (const member of requested) replace(member, payloads.get(key(member.name)));

const payloadSets = path.join(work, 'payload');
fs.mkdirSync(payloadSets);
const candidates = new Map();
const cabinetIndex = new Map();
for (const [root, args] of replacements) {
    const output = path.join(payloadSets, root.name);
    run(cab, ['replace', path.join(media, root.name), output, ...args]);
    candidates.set(root, output);
    for (const row of fs.readFileSync(path.join(output, 'members.tsv'), 'utf8').trimEnd().split(/\r?\n/)) {
        const [, name, , , index, originalIndex] = row.split('\t');
        if (payloads.has(key(name))) cabinetIndex.set(root.name + ':' + key(name) + ':' + originalIndex, Number(index));
    }
}
replacements.clear();
const extracted = new Map();
const configured = new Set();
for (const [index, member] of catalogues.entries()) {
    const root = head(member.cabinet);
    if (!extracted.has(root)) {
        const output = path.join(work, 'catalog-' + index);
        run(cab, ['extract', path.join(media, root.name), output]);
        extracted.set(root, output);
    }
    let input = path.join(extracted.get(root), 'files', member.name);
    const catalogue = input;
    const rows = run(ini, ['list', input, '--codepage', '28591']).trimEnd().split(/\r?\n/);
    for (const [line, row] of rows.entries()) {
        const [occurrence, state, section, name, value] = row.split('\t');
        if (state !== 'active' || key(section) !== 'sourcedisksfiles' || !payloads.has(key(name))) continue;
        const fields = value.split(',');
        const [disk, , bytes] = fields;
        const matches = requested.filter(entry => key(entry.name) === key(name) &&
            entry.cabinet.index + 1 === Number(disk) && entry.size === Number(bytes));
        if (matches.length !== 1) throw Error('Unresolved catalog member: ' + member.name + '/' + name + '=' + value);
        const original = matches[0].cabinet;
        const indexKey = head(original).name + ':' + key(name) + ':' + original.index;
        if (!cabinetIndex.has(indexKey)) throw Error('Missing replacement cabinet: ' + name);
        fields[0] = String(cabinetIndex.get(indexKey) + 1);
        fields[2] = String(fs.statSync(payloads.get(key(name))).size);
        if (/^[a-f0-9]{4}$/i.test(fields[3] ?? '')) fields[3] = '';
        const output = path.join(work, 'layout-' + index + '-' + line + '.inf');
        run(ini, [input, output, 'set', section, name, fields.join(','), '--occurrence', occurrence, '--codepage', '28591']);
        input = output;
        configured.add(key(name));
    }
    if (input !== catalogue) replace(member, input);
}
for (const name of payloads.keys()) {
    if (!configured.has(name)) throw Error('No setup catalog entry for ' + name);
}
for (const [root, args] of replacements) {
    run(cab, ['replace', path.join(candidates.get(root) ?? media, root.name), path.join(sets, root.name), ...args]);
    candidates.delete(root);
}
for (const [root, output] of candidates) fs.renameSync(output, path.join(sets, root.name));
