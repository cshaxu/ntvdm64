import { checkedPath } from '../../../support/output-path.mjs';
import assert from 'node:assert/strict';
import { spawnSync } from '../../../support/integration-process.mjs';
import { guestMedia, verifiedGuestInventory } from '../../../support/guest-archive.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repo = path.resolve(fileURLToPath(new URL('../../../../', import.meta.url)));
const json = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));

function cmdArgument(value) {
    if (/["%\r\n]/.test(value)) throw new Error('Invalid CMD argument: ' + value);
    return '"' + value + '"';
}

function checkDestination(entry, destination, code, logfile) {
    const command = '"' + [entry, destination].map(cmdArgument).join(' ') + '"';
    const result = spawnSync(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command], {
        cwd: repo, windowsVerbatimArguments: true
    });
    if (result.error) throw result.error;
    const output = Buffer.concat([result.stdout, result.stderr]);
    fs.writeFileSync(logfile, output);
    assert.equal(result.status, code, 'Destination result mismatch: ' + destination);
    if (code === 2) assert.match(output.toString(), /publication into O:\\WINNT is prohibited/i);
}

function checkArchive() {
    const addon = ['tools','drivers','vdmboot'].flatMap(dir => {
        const data = json(path.join(repo, 'assets/release/addon.' + dir, 'manifest.json'));
        return data.drivers ?? data.utilities;
    });
    const excluded = new Set([...addon, ...guestMedia.test_files].map(row => row.sha256.toUpperCase()));
    const members = verifiedGuestInventory();
    for (const [name, {sha256}] of members) {
        assert(!/(^|\/)(packages|PATCH)\/|\.cmd$|win\d+-(setup|launch)\.zip$/i.test(name), 'Tool package in guest archive: ' + name);
        assert(!excluded.has(sha256), 'Test or addon in guest archive: ' + name);
    }
    assert(members.size > 0, 'Guest archive is empty');
    return { guestMembers: members.size, archiveSha256: guestMedia.archive_sha256 };
}

try {
    const [, , option, target, ...rest] = process.argv;
    assert((option === '--output' || option === '-Output') && target && !rest.length,
        'Usage: node Test-PublicationBoundary.mjs --output <new-directory>');
    const out = checkedPath(target, { buildOnly: true });
    fs.mkdirSync(out);
    const check = path.join(repo, 'tools/build/addon/check-destination.cmd');
    const cases = [
        ['O:\\WINNT', 2], ['O:\\WINNT\\', 2], ['O:\\WINNT\\system32\\', 2],
        ['o:/winnt/system32', 2], ['O:\\WINNT\\packages\\nested', 2],
        ['O:\\WINNT\\system32\\..\\tests', 2], [path.join(repo, 'assets/release'), 0],
        ['O:\\WINNT-other', 0]
    ];
    for (const [index, [destination, code]] of cases.entries()) {
        checkDestination(check, destination, code, path.join(out, 'case-' + index + '.log'));
    }
    const template = fs.readFileSync(path.join(repo, 'tools/build/addon/publish-addons.cmd.in'), 'utf8');
    const candidate = path.join(out, 'publisher.cmd');
    fs.writeFileSync(candidate, template.replace('@publish_repo@', () => repo)
        .replace('@publish_build@', () => out).replace(/\r?\n/g, '\r\n'));
    const publishers = [path.join(repo, 'tools/publish-addons.cmd'), candidate];
    for (const publisher of publishers) {
        checkDestination(publisher, 'O:\\WINNT\\system32', 2, path.join(out, 'reject-' + path.basename(publisher) + '.log'));
    }
    const result = { passed: true, destinationCases: cases.length, publisherChecks: publishers.length, ...checkArchive() };
    fs.writeFileSync(path.join(out, 'result.json'), JSON.stringify(result, null, 2) + '\n');
    console.log('PASS publication destinations and original guest archive identities');
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}
