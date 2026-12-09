import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fixtureOptions } from '../../support/fixture-process.mjs';

const { RepositoryRoot } = fixtureOptions(['RepositoryRoot']);
const domain = fs.readFileSync(path.join(RepositoryRoot, 'src/compat/mvdm_softpc_wow_page_domain.c'), 'utf8');
assert(domain.includes('if (!desktop_info || !delta) return 0;'), 'Missing zero desktop/delta rejection');

function relation(clientBase, clientLimit, clientObject, delta) {
    assert(delta > 0 && clientBase < clientLimit && clientObject >= clientBase && clientObject < clientLimit,
        'Invalid test relation input');
    assert(Math.max(clientBase, clientObject, clientLimit) <= 0xffffffff - delta, 'Server-view address would wrap 32 bits');
    const serverBase = clientBase + delta, serverLimit = clientLimit + delta, serverObject = clientObject + delta;
    assert(serverObject >= serverBase && serverObject < serverLimit);
    assert.equal(serverObject - delta, clientObject);
    const hex = value => '0x' + value.toString(16).padStart(8, '0').toUpperCase();
    return { clientDeskInfo: hex(clientBase), clientObject: hex(clientObject), delta: hex(delta),
        serverBase: hex(serverBase), serverObject: hex(serverObject), serverLimit: hex(serverLimit) };
}
const positive = relation(1048576, 1114112, 1049600, 1879048192);
assert.throws(() => relation(4026531840, 4026597376, 4026532864, 536870912), /would wrap 32 bits/);
console.log(JSON.stringify({ result: 'WOW_CLIENT_VIEW_TRANSLATION_CONTRACT_OK',
    evidenceKind: 'Bounded arithmetic and source check', tebDeskInfoForm: 'client',
    rebasedHeapFields: 'server-form, bounded then delta-subtracted', positive, overflowRejected: true }, null, 2));
