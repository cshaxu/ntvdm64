import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath } from './output-path.mjs';
import { hashFile, repo } from './fixture-process.mjs';
import { execFileSync } from './integration-process.mjs';

export const guestMedia = JSON.parse(fs.readFileSync(path.join(repo, 'tools/build/guest-media.json'), 'utf8'));
const sources = () => JSON.parse(process.env.NTVDM_TEST_MEDIA || '{}');

// One batch owns the read-only sources. Every writable guest gets its own files.
export function prepareTestMedia(requested, output, runtime) {
    const paths = runtime === undefined ? sources() : {};
    if (runtime) paths.WINNT = runtime;
    const names = new Set(requested.filter(name => !Object.hasOwn(paths, name)));
    for (const name of names) {
        const root = checkedPath(path.join(output, 'media'), { mkdir: true });
        const setup = /^msdos(330|500|622|700|710|800)$/.test(name);
        assert(setup || name === 'WINNT' || Object.hasOwn(guestMedia.tests, name), 'Unknown test media: ' + name);
        const zip = path.join(repo, 'assets', setup ? 'setups' : '', name + '.zip');
        // Original DOS kits are identified by kernel bytes, independent of ZIP metadata.
        const members = setup ? ['IO.SYS', 'MSDOS.SYS', 'COMMAND.COM'].map(file => name + '/' + file) : [];
        if (!setup) assert.equal(hashFile(zip).toLowerCase(), name === 'WINNT' ? guestMedia.archive_sha256 : guestMedia.tests[name], zip);
        execFileSync('tar.exe', ['-xf', zip, '-C', root, '--', ...members]);
        for (const member of members) assert(fs.lstatSync(checkedPath(path.join(root, member))).isFile(), member);
        for (const row of guestMedia.test_files) if (row.path.startsWith(name + '/'))
            assert.equal(hashFile(path.join(root, row.path)).toLowerCase(), row.sha256, row.path);
        paths[name] = path.join(root, name);
    }
    process.env.NTVDM_TEST_MEDIA = JSON.stringify(paths);
    if (names.size) console.log('Test media:', [...names].join(', '));
}

export function testMedia(name) {
    const paths = sources();
    assert(Object.hasOwn(paths, name), 'Unprepared test media: ' + name);
    return checkedPath(paths[name]);
}

export function copyTestMedia(name, destination, files) {
    const source = testMedia(name);
    for (const file of files) {
        const target = checkedPath(path.join(destination, file));
        fs.mkdirSync(path.dirname(target), { recursive: true });
        fs.copyFileSync(path.join(source, file), target, fs.constants.COPYFILE_EXCL);
    }
}
