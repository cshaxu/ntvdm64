import { createHash } from 'node:crypto';
import { componentSources } from '../../../tools/audit/verify-component-symmetry.mjs';

// One immutable input per Tools process for the proof and its negative fixtures.
const hash = createHash('sha256');
export const snapshot = componentSources((file, bytes) => {
    hash.update(JSON.stringify([file, bytes.length])).update(bytes);
});
export const snapshotKey = hash.digest('hex');
