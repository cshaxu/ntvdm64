import fs from 'node:fs';
import path from 'node:path';
import { createHash } from 'node:crypto';
import { componentSources } from '../../../tools/audit/verify-component-symmetry.mjs';

// One immutable input per Tools process for the proof and its negative fixtures.
const hash = createHash('sha256');
export const snapshot = componentSources((file, bytes) => {
    hash.update(JSON.stringify([file, bytes.length])).update(bytes);
});
// Include independent membership so a newly introduced script missed by
// componentSources cannot inherit a previously successful isolation check.
export const integrationRoot = path.resolve(import.meta.dirname, '../../integration');
export const scripts = fs.readdirSync(integrationRoot, {recursive:true})
    .filter(file => /\.(?:[ch]|[cm]?js)$/i.test(file)).sort();
hash.update(JSON.stringify(scripts));
export const snapshotKey = hash.digest('hex');
