import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, hashFile, withScratchDirectory, freshEvidence } from '../../support/fixture-process.mjs';

export function evidenceRoot(root) {
    const candidate = buildOwnedPath(root);
    assert.equal(fs.realpathSync(candidate).toLowerCase(), candidate.toLowerCase(), 'Linked evidence root');
    return fs.realpathSync(candidate);
}

export function readObservation(file) {
    const bytes = fs.readFileSync(file);
    return (bytes[0] === 0xff && bytes[1] === 0xfe ? bytes.toString('utf16le') : bytes.toString('utf8')).replace(/^\uFEFF/, '');
}

export function readObservationCsv(file) {
    function parse(line) {
        const fields = [];
        const token = /(?:"((?:[^"]|"")*)"|([^",]*))(,|$)/gy;
        do {
            const match = token.exec(line);
            assert(match, 'Malformed CSV cell: ' + file);
            fields.push(match[1] === undefined ? match[2].trim() : match[1].replaceAll('""', '"'));
            if (!match[3]) return fields;
        } while (token.lastIndex <= line.length);
    }
    const lines = readObservation(file).trimEnd().split(/\r?\n/);
    const headers = parse(lines.shift());
    assert.equal(headers.length, new Set(headers).size, 'Duplicate CSV headers: ' + file);
    return lines.map(line => {
        const cells = parse(line);
        assert.equal(cells.length, headers.length, 'Malformed CSV row: ' + file);
        return Object.fromEntries(headers.map((field, index) => [field, cells[index]]));
    });
}

export function numericCsv(file, fields) {
    return readObservationCsv(file).map(row => Object.fromEntries(fields.map(field => {
        const value = row[field];
        assert(value !== undefined && /^\d+$/.test(value), 'Missing or invalid integer ' + field + ': ' + file);
        return [field, BigInt(value)];
    })));
}

export function writeObservationCsv(file, rows, fields = Object.keys(rows[0] ?? {})) {
    const quote = value => '"' + String(value ?? '').replaceAll('"', '""') + '"';
    const lines = [fields.map(quote).join(','), ...rows.map(row => fields.map(key => quote(row[key])).join(','))];
    fs.writeFileSync(file, lines.join('\n') + '\n', { flag: 'wx' });
}

export function recordInputs(output, files) {
    writeObservationCsv(output, files.map(file => ({ Path: path.resolve(file), Hash: hashFile(file) })));
}

// A caller asking for an explicit report owns its lifetime.
export async function performanceRun(name, option, destination, measure) {
    if (destination) return measure(freshEvidence(option, ['-' + option.toLowerCase(), destination]));
    await withScratchDirectory(name, async dir => {
        await measure(dir);
        const file = name === 'command-perf' ? 'measurements.json' : 'summary.json';
        console.log(fs.readFileSync(dir + '/' + file, 'utf8'));
    });
}
