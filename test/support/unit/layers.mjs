import assert from 'node:assert/strict';

export const scope = process.env.NTVDM_LAYER_SCOPE || 'all';
const owners = new Set((process.env.NTVDM_LAYER_OWNERS || '').split(',').filter(Boolean));
export const exact = scope.startsWith('only-');
assert(scope === 'all' || (exact ? owners.size : owners.has('run16-exe')), 'Missing layer selection from tools/test.cmd');
export const includesOwner = name => scope === 'all' || owners.has(name);

// LayerScope.cmake owns the component order, including in scoped selections.
const groups = (process.env.NTVDM_LAYER_GROUPS ?? '').split(';');
const ranks = new Map(groups.flatMap((group, index) => group.split(',').map(owner => [owner, index])));
export const unitLayer = owner => ranks.get(owner) ?? groups.length;

// The layer is the primary key. Among ready peers, give a longer
// indivisible chain a head start before the other slots drain.
export const unitPriority = (layer, count) => layer + 1 / (count + 2);
