import { checkedPath } from '../../../support/output-path.mjs';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repo = path.resolve(fileURLToPath(new URL('../../../../', import.meta.url)));
const sha256 = bytes => createHash('sha256').update(bytes).digest('hex');
const json = file => JSON.parse(fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, ''));

function cmdArgument(value) {
    if (/["%\r\n]/.test(value)) throw new Error('Invalid CMD argument: ' + value);
    return '"' + value + '"';
}

function checkDestination(entry, destination, code, logfile) {
    const command = '"' + [entry, destination].map(cmdArgument).join(' ') + '"';
    const result = spawnSync(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command], {
        cwd: repo, windowsHide: true, windowsVerbatimArguments: true
    });
    if (result.error) throw result.error;
    const output = Buffer.concat([result.stdout, result.stderr]);
    fs.writeFileSync(logfile, output);
    assert.equal(result.status, code, 'Destination result mismatch: ' + destination);
    if (code === 2) assert.match(output.toString(), /publication into O:\\WINNT is prohibited/i);
}

function tar(...args) {
    const result = spawnSync('tar.exe', args, { cwd: repo, windowsHide: true, maxBuffer: 32 * 1024 * 1024 });
    if (result.error) throw result.error;
    assert.equal(result.status, 0, result.stderr.toString());
    return result.stdout;
}

function checkArchive() {
    const guest = json(path.join(repo, 'assets/winnt-guest-manifest.json'));
    const addon = json(path.join(repo, 'assets/release/addon-manifest.json'));
    const hashes = new Set([...addon.drivers, ...addon.utilities].map(row => row.sha256.toLowerCase()));
    const archive = path.join(repo, 'assets/winnt.zip');
    assert.equal(sha256(fs.readFileSync(archive)), guest.archive_sha256.toLowerCase(), 'Guest archive changed');
    const declared = new Map();
    for (const row of [...guest.files, ...guest.archive_only]) {
        assert(!declared.has(row.path), 'Duplicate manifest member: ' + row.path);
        declared.set(row.path, row);
    }
    const seen = new Set();
    for (const name of tar('-tf', archive).toString('utf8').split(/\r?\n/).filter(Boolean)) {
        if (name.endsWith('/')) continue;
        assert(!/(^|\/)(packages|PATCH)\/|\.cmd$|win\d+-(setup|launch)\.zip$/i.test(name), 'Tool package in guest archive: ' + name);
        assert(!seen.has(name), 'Duplicate archive member: ' + name);
        const row = declared.get(name);
        assert(row, 'Unmanifested member: ' + name);
        const hash = sha256(tar('-xOf', archive, '--', name));
        assert(hash === row.sha256.toLowerCase() && !hashes.has(hash), 'Wrong member identity: ' + name);
        seen.add(name);
    }
    assert(seen.size > 0, 'Guest archive is empty');
    return { guestMembers: seen.size, archiveSha256: guest.archive_sha256 };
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
