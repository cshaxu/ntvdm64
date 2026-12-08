import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

export const packageComponents = ['run16.exe', 'ntsrv.exe', 'ntcon.exe', 'ntvdm.exe',
    'ntvwm.exe', 'ntmon.exe', 'WOW32.DLL', 'VDMREDIR.DLL', 'nthook32.dll', 'nthook64.dll',
    'VCDEX.DLL', 'NTVDMD.DLL', 'VJOY.DLL'];
const allowedNames = new Set(packageComponents.map(name => name.toLowerCase()));
const keys = new Set(['Name', 'RelativePath', 'Machine', 'Sha256', 'PackageId', 'InputSha256']);
const hash = /^[a-f\d]{64}$/i;
const uuid = /^[a-f\d]{8}(?:-[a-f\d]{4}){3}-[a-f\d]{12}$/i;

export function readPackageManifest(file) {
    const descriptor = fs.openSync(file, 'r');
    let bytes;
    try {
        const input = fs.fstatSync(descriptor);
        if (!input.isFile() || input.size < 2 || input.size > 16384) throw Error('Invalid manifest size');
        const buffer = Buffer.alloc(input.size + 1);
        if (fs.readSync(descriptor, buffer, 0, buffer.length, 0) !== input.size) {
            throw Error('Manifest length changed while reading');
        }
        bytes = buffer.subarray(0, input.size);
    } finally {
        fs.closeSync(descriptor);
    }
    if (bytes.includes(0)) throw Error('Invalid manifest encoding');
    const text = bytes.toString('utf8').replace(/^\uFEFF/, '');
    // Read members before constructing the row so duplicate keys and non-integer
    // spellings cannot disappear in JSON.parse normalization.
    const token = /[ \t\r\n]*(?:"(?:[\x20-\x21\x23-\x5b\x5d-\x7e]|\\(?:["\\/]|u[\da-fA-F]{4}))*"|[0-9]+|[[\]{},:])/y;
    let current;
    function advance() {
        current = token.exec(text)?.[0].trimStart();
    }
    function expect(wanted) {
        if (current !== wanted) throw Error('Expected ' + wanted);
        advance();
    }
    function string(maximum) {
        if (!current?.startsWith('"')) throw Error('Expected a JSON string');
        const value = JSON.parse(current);
        if (value.length >= maximum || !/^[\x20-\x7e]*$/.test(value)) throw Error('Invalid manifest text');
        advance();
        return value;
    }
    advance();
    expect('[');
    const rows = [];
    const seen = new Set();
    let packageId;
    do {
        expect('{');
        const row = {};
        do {
            const key = string(32);
            if (!keys.has(key) || Object.hasOwn(row, key)) throw Error('Unexpected or duplicate manifest key');
            expect(':');
            if (key === 'Machine') {
                if (current !== '332' && current !== '34404') throw Error('Invalid manifest machine');
                row[key] = Number(current);
                advance();
            } else row[key] = string(128);
            if (current !== ',') break;
            advance();
        } while (true);
        expect('}');
        if (Object.keys(row).length !== keys.size) throw Error('Missing manifest field');
        const name = row.Name.toLowerCase();
        const id = row.PackageId.toLowerCase();
        if (!allowedNames.has(name) || seen.has(name) ||
            row.RelativePath.toLowerCase() !== 'system32\\' + name ||
            !hash.test(row.Sha256) || !hash.test(row.InputSha256) || !uuid.test(id) ||
            !/[1-9a-f]/.test(id) || (packageId && packageId !== id)) throw Error('Invalid manifest row');
        packageId = id;
        seen.add(name);
        rows.push(row);
        if (current !== ',') break;
        advance();
    } while (true);
    if (current !== ']' || !/^[ \t\r\n]*$/.test(text.slice(token.lastIndex)) ||
        seen.size < 10 || packageComponents.slice(0, seen.size).some(name => !seen.has(name.toLowerCase()))) {
        throw Error('Invalid manifest component set or trailing input');
    }
    return rows;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    try {
        const [file, ...extra] = process.argv.slice(2);
        if (!file || extra.length) throw Error('Usage: package-manifest.mjs manifest.json');
        const rows = readPackageManifest(file);
        process.stdout.write(rows.map(row =>
            [row.Name, row.Machine, row.PackageId, row.Sha256, row.InputSha256].join(' ')).join('\r\n') + '\r\n');
    } catch (error) {
        console.error(error.message);
        process.exitCode = 13;
    }
}
