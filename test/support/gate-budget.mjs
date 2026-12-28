import assert from 'node:assert/strict';

// Reserve all lanes before starting a group. Release them only after cleanup.
export function limitGates(execute, limit = 4, width = () => 1, priority, resource) {
    assert(Number.isInteger(limit) && limit >= 1 && limit <= 8, 'Gate limit must be 1..8');
    const waiting = [];
    const held = new Set();
    let free = limit;
    function dispatch() {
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
            waiting.push({slots, key, start, rank: priority?.(args[0])});
            if (priority) waiting.sort((a,b) => b.rank - a.rank);
            dispatch();
        });
        try {
            return await execute(...args);
        } finally {
            if (key) held.delete(key);
            free += slots;
            // Let dependants of this completion enter the ready queue first.
            if (priority && waiting.length) setImmediate(dispatch);
            else dispatch();
        }
    };
}
