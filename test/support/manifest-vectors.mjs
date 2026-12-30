export function malformedManifests(baseline, rows) {
    return {
        duplicate: baseline.replaceAll('"Name":', '"Name":"run16.exe","Name":'),
        unknown: baseline.replaceAll('"Name":', '"Unknown":'),
        path: baseline.replaceAll('system32', '..'),
        hash: baseline.replaceAll(rows[0].Sha256, 'not-a-hash'),
        emptyDigest: JSON.stringify([{ ...rows[0], Sha256: '' }, ...rows.slice(1)]),
        wrongMachine: JSON.stringify([{ ...rows[0], Machine: 0 }, ...rows.slice(1)]),
        trailing: baseline + 'x',
        truncated: baseline.slice(0, baseline.lastIndexOf(']')),
        duplicateImage: JSON.stringify([...rows, rows[0]]),
        missing: JSON.stringify(rows.filter(row => row.Name !== 'run16.exe')),
        embeddedNull: baseline + '\0',
        oversized: ' '.repeat(16385)
    };
}
