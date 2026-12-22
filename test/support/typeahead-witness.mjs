import { checkedPath } from './output-path.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

// Reappearing output does not prove a second execution.
function memReports(text) {
    const plain = text.replace(/^\[\d+\]\s?/gm, '');
    const pattern = /^[A-Za-z]:[^\r\n]*>(?<command>run16 mem|mem)\s*\r?\n(?<body>(?:(?!^[A-Za-z]:[^\r\n]*>).)*?)^\s*MS-DOS resident in High Memory Area\s*$/gms;
    return [...plain.matchAll(pattern)].map(({ groups: { body, command } }) => {
        for (const marker of ['bytes total conventional memory', 'bytes available to MS-DOS',
            'largest executable program size', 'bytes total contiguous extended memory',
            'bytes available contiguous extended memory', 'bytes available XMS memory']) {
            assert.equal(body.split(marker).length, 2, 'Missing or duplicate actual MEM output: ' + marker);
        }
        const size = body.match(/^\s*(\d+) largest executable program size\s*$/m);
        assert(size, 'Missing MEM execution identity');
        const normalized = command.toLowerCase();
        return { command: normalized, size: size[1], key: normalized + '|' + body.replace(/\s/g, '') };
    });
}

export function assertTypeaheadWitness(before, snapshots, commands, commandLines) {
    assert(commands.length > 0 && commands.length === commandLines.length, 'Invalid witness expectations');
    const stale = new Set(memReports(before).map(report => report.key));
    const seen = new Set();
    const witnesses = [];
    for (const { line, text } of snapshots) {
        const inPage = new Set();
        for (const report of memReports(text)) {
            assert(!inPage.has(report.key), 'Duplicate MEM execution in one page');
            inPage.add(report.key);
            assert(!stale.has(report.key), 'Stale pre-input MEM report');
            if (seen.has(report.key)) continue;
            seen.add(report.key);
            const index = witnesses.length;
            assert(index < commands.length && report.command === commands[index].toLowerCase() &&
                line >= commandLines[index], 'Extra, premature or reordered MEM execution');
            // Require the report before the next MEM command was submitted.
            assert(index + 1 === commands.length || line < commandLines[index + 1], 'Ambiguous MEM command attribution');
            witnesses.push({ Command: report.command, Size: report.size, FirstSnapshot: line });
        }
    }
    assert.equal(witnesses.length, commands.length, 'Missing complete MEM executions');
    return witnesses;
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const [output, before, countText, ...args] = process.argv.slice(2);
    const count = Number(countText);
    assert(output && before && Number.isInteger(count) && count > 0 && count * 2 < args.length,
        'Expected output, initial page, command count, command/line pairs and ordered page files');
    const commands = [], lines = [];
    for (let index = 0; index < count * 2; index += 2) {
        commands.push(args[index]);
        const line = Number(args[index + 1]);
        assert(Number.isInteger(line) && line > 0, 'Invalid expected command line');
        lines.push(line);
    }
    const read = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
    const snapshots = args.slice(count * 2).map((file, index) => ({ line: index + 1, text: read(file) }));
    const witnesses = assertTypeaheadWitness(read(before), snapshots, commands, lines);
    fs.writeFileSync(checkedPath(output), JSON.stringify(witnesses, null, 2) + '\n', { flag: 'wx' });
}
