import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../support/fixture-process.mjs';
import { verifyUserProfile } from './verify-wow32-client-view-gap.mjs';

const { Suite, GuestUser, RepositoryRoot = repo, Snapshot } = fixtureOptions(['Suite'], ['GuestUser', 'RepositoryRoot', 'Snapshot']);
if (Suite === 'user-profile') {
    const profile = verifyUserProfile(RepositoryRoot, GuestUser);
    console.log(JSON.stringify({ result: 'XP_USER_EXPORT_PROFILE_OK', guestHash: profile.sha256, exports: profile.exports.length }));
} else {
    assert.equal(Suite, 'write-frontier', 'Unknown WOW receipt suite');
    const samples = fs.readFileSync(Snapshot, 'utf8').split(/^sample-ms=/m).slice(1);
    assert.equal(samples.length, 4, 'WRITE frontier requires all four observation samples');
    let worker;
    for (const sample of samples) {
        const match = /^pid=(\d+) image=([^\r\n]+) alive=1\r?$/m.exec(sample);
        assert(match, 'WRITE worker absent from snapshot');
        const identity = match[1] + '|' + match[2];
        assert(!worker || worker === identity, 'WRITE worker identity changed between samples');
        worker = identity;
        for (const name of ['MSWRITE_MENU', 'MSWRITE_DOC', 'MSWRITE_PAGEINFO']) {
            assert.match(sample, new RegExp('^window=[0-9A-Fa-f]+ class=' + name + ' visible=1 text=', 'm'),
                'WRITE startup frontier missing visible ' + name);
        }
        assert.doesNotMatch(sample, /The NTVDM CPU has encountered an illegal instruction/i);
    }
    console.log('WOW_WRITE_STARTUP_FRONTIER samples=4 main=1 document=1 pageinfo=1 editing=unverified exit=unverified');
}
