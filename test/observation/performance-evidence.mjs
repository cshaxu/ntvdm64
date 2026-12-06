import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, hashFile } from './fixture-process.mjs';

export function evidenceRoot(root) {
    const candidate = buildOwnedPath(root);
    assert.equal(fs.realpathSync(candidate).toLowerCase(), candidate.toLowerCase(), 'Linked evidence root');
    return fs.realpathSync(candidate);
}

export function readObservation(file) {
    const bytes = fs.readFileSync(file);
    return (bytes[0] === 0xff && bytes[1] === 0xfe ? bytes.toString('utf16le') : bytes.toString('utf8')).replace(/^\uFEFF/, '');
}

export function numericCsv(file, fields) {
    const lines = readObservation(file).trimEnd().split(/\r?\n/);
    const unquote = value => value.trim().replace(/^"([^"]*)"$/, '$1');
    const headers = lines.shift().split(',').map(unquote);
    assert.equal(headers.length, new Set(headers).size, 'Duplicate CSV headers: ' + file);
    const columns = fields.map(field => {
        const column = headers.indexOf(field);
        assert(column >= 0, 'Missing CSV field ' + field + ': ' + file);
        return column;
    });
    return lines.map(line => {
        const cells = line.split(',').map(unquote);
        assert.equal(cells.length, headers.length, 'Malformed CSV row: ' + file);
        return Object.fromEntries(fields.map((field, index) => {
            const value = cells[columns[index]];
            assert(/^\d+$/.test(value), 'Invalid integer ' + field + ': ' + file);
            return [field, BigInt(value)];
        }));
    });
}

export function writeObservationCsv(file, rows, fields = Object.keys(rows[0] ?? {})) {
    const quote = value => '"' + String(value ?? '').replaceAll('"', '""') + '"';
    const lines = [fields.map(quote).join(','), ...rows.map(row => fields.map(key => quote(row[key])).join(','))];
    fs.writeFileSync(file, lines.join('\n') + '\n', { flag: 'wx' });
}

export function recordInputs(output, files) {
    writeObservationCsv(output, files.map(file => ({ Path: path.resolve(file), Hash: hashFile(file) })));
}
