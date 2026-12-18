import assert from 'node:assert/strict';

export const scope = process.env.NTVDM_LAYER_SCOPE || 'all';
const owners = new Set((process.env.NTVDM_LAYER_OWNERS || '').split(',').filter(Boolean));
assert(scope === 'all' || owners.has('run16-exe'), 'Missing layer selection from tools/test.cmd');
export const includesOwner = name => scope === 'all' || owners.has(name);
