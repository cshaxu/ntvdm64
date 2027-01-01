import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath, shortRoot, identity, cleanTree, claim } from './output-path.mjs';
import { hashFile, repo } from './fixture-process.mjs';
import { execFileSync } from './integration-process.mjs';

export const guestMedia = JSON.parse(fs.readFileSync(path.join(repo, 'tools/build/guest-media.json'), 'utf8'));
const sources = () => JSON.parse(process.env.NTVDM_TEST_MEDIA || '{}');

// Bind the compressed input once. Extracted files still have their own checks.
export function verifyArchive(file, name, view) {
    const digest = view?.get(file)?.digest ?? hashFile(file).toLowerCase();
    assert.equal(digest, name === 'WINNT' ? guestMedia.archive_sha256 : guestMedia.tests[name], file);
    view?.set(file, {digest});
}

// One batch owns the read-only sources. Every writable guest gets its own files.
export function prepareTestMedia(requested, output, runtime, owned = new Map(), view) {
    const paths = runtime === undefined ? sources() : {};
    if (runtime) paths.WINNT = runtime;
    const names = new Set(requested.filter(name => !Object.hasOwn(paths, name)));
    for (const name of names) {
        const sibling = runtime && Object.hasOwn(guestMedia.tests, name);
        const root = sibling ? shortRoot() : checkedPath(path.join(output, 'media'), { mkdir: true });
        const setup = /^msdos(330|500|622|700|710|800)$/.test(name);
        assert(setup || name === 'WINNT' || Object.hasOwn(guestMedia.tests, name), 'Unknown test media: ' + name);
        const zip = path.join(repo, 'assets', setup ? 'setups' : '', name + '.zip');
        // Original DOS kits are identified by kernel bytes, independent of ZIP metadata.
        const members = setup ? ['IO.SYS', 'MSDOS.SYS', 'COMMAND.COM'].map(file => name + '/' + file) : [];
        if (!setup) verifyArchive(zip, name, view);
        if (sibling) {
            // Extract members only. Applying a ZIP directory timestamp to
            // our lease root changes its Windows creation time.
            const dir = checkedPath(path.join(root, name.toLowerCase()));
            const lease = claim(dir, 'media');
            assert(lease, 'Test media in use: ' + dir);
            try {
                assert(!lease.previous, 'Interrupted media: ' + dir);
                fs.mkdirSync(dir);
                const id = identity(dir);
                owned.set(dir, {id, lease});
                lease.save({id, attemptId:process.env.NTVDM_TEST_BATCH});
            } catch (error) {
                if (!owned.has(dir)) lease.release(true);
                throw error;
            }
            const files = guestMedia.test_files.filter(row => row.path.startsWith(name + '/'));
            assert(files.length);
            execFileSync('tar.exe', ['-xf', zip, '-C', dir, '--strip-components', '1', '--', ...files.map(row => row.path)]);
        } else execFileSync('tar.exe', ['-xf', zip, '-C', root, '--', ...members]);
        for (const member of members) assert(fs.lstatSync(checkedPath(path.join(root, member))).isFile(), member);
        for (const row of guestMedia.test_files) if (row.path.startsWith(name + '/'))
            assert.equal(hashFile(path.join(root, row.path)).toLowerCase(), row.sha256, row.path);
        paths[name] = path.join(root, sibling ? name.toLowerCase() : name);
    }
    process.env.NTVDM_TEST_MEDIA = JSON.stringify(paths);
    if (names.size) console.log('Test media:', [...names].join(', '));
}

export function releaseTestMedia(owned) {
    for (const [dir, {id, lease}] of owned) {
        assert.equal(identity(dir), id, 'Test media directory replaced');
        cleanTree(dir);
        lease.release();
    }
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
