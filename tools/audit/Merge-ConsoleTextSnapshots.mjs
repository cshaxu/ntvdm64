import { checkedPath } from '../../test/support/output-path.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

export function mergeConsoleTextSnapshots(snapshots) {
    const lines = [];
    for (const snapshot of snapshots) {
        if (/^# capture-error=/m.test(snapshot)) throw new Error('Console snapshot capture failed');
        const current = [...snapshot.matchAll(/^\[\d+\] ?(.*?)\r?$/gm)].map(match => match[1]);
        if (!current.length) continue;
        let overlap = Math.min(lines.length, current.length);
        for (; overlap > 0; --overlap) {
            const start = lines.length - overlap;
            const matches = current.slice(0, overlap).every((line, index) =>
                line === lines[start + index] || (index === overlap - 1 && line.startsWith(lines[start + index])));
            if (matches) break;
        }
        if (lines.length && !overlap) throw new Error('Console snapshots have no contiguous text overlap');
        if (overlap) lines[lines.length - 1] = current[overlap - 1];
        lines.push(...current.slice(overlap));
    }
    return lines.map((line, index) => '[' + index + '] ' + line).join('\r\n');
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const [output, ...inputs] = process.argv.slice(2);
    if (!output || !inputs.length) throw new Error('Expected transcript output and ordered snapshot files');
    const snapshots = inputs.map(file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));
    fs.writeFileSync(checkedPath(output), mergeConsoleTextSnapshots(snapshots), { flag: 'wx' });
}
