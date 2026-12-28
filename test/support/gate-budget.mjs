import assert from 'node:assert/strict';

const levels = { L0: 0, L1: 1, L2: 2, L3: 3, L4: 4, L5: 5 };

// Reserve all lanes before starting a group. Release them only after cleanup.
export function limitGates(execute, limit = 4, width = () => 1, priority, resource, tier) {
    const maximum = tier ? 4 : 8;
    assert(Number.isInteger(limit) && limit >= 1 && limit <= maximum, `Gate limit must be 1..${maximum}`);
    const waiting = [];
    const held = new Set();
    let free = limit;
    let pending;
    function defer() {
        pending ??= setImmediate(() => {
            pending = undefined;
            dispatch();
        });
    }
    function dispatch() {
        if (tier || priority) waiting.sort((a, b) => a.level - b.level || b.rank - a.rank);
        // Each suite is finite. Fill holes with ready work in stable priority order.
        while (free && waiting.length) {
            const index = waiting.findIndex(job => job.slots <= free && !held.has(job.key));
            if (index < 0) break;
            const [{ slots, key, start }] = waiting.splice(index, 1);
            free -= slots;
            if (key) held.add(key);
            start();
        }
    }
    return async (...args) => {
        const slots = width(args[0]), key = resource?.(args[0]);
        assert(Number.isInteger(slots) && slots >= 1 && slots <= limit);
        await new Promise(start => {
            const level = levels[tier?.(args[0])] ?? 6;
            waiting.push({ slots, key, start, level, rank: priority?.(args[0]) ?? 0 });
            // Include all ready tiers from this turn before assigning the first slot.
            if (tier) defer();
            else dispatch();
        });
        try {
            return await execute(...args);
        } finally {
            if (key) held.delete(key);
            free += slots;
            // Let dependants of this completion enter the ready queue first.
            if (waiting.length) {
                if (tier || priority) defer();
                else dispatch();
            }
        }
    };
}
