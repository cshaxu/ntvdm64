import assert from 'node:assert/strict';

// Reserve all lanes before starting a group. Release them only after cleanup.
export function limitGates(execute, limit = 4, width = () => 1, priority) {
    assert(Number.isInteger(limit) && limit >= 1 && limit <= 8, 'Gate limit must be 1..8');
    const waiting = [];
    let free = limit;
    function dispatch() {
        while (waiting.length && waiting[0].slots <= free) {
            const {slots, start} = waiting.shift();
            free -= slots;
            start();
        }
    }
    return async (...args) => {
        const slots = width(args[0]);
        assert(Number.isInteger(slots) && slots >= 1 && slots <= limit);
        await new Promise(start => {
            waiting.push({slots, start, rank: priority?.(args[0])});
            if (priority) waiting.sort((a,b) => b.rank - a.rank);
            dispatch();
        });
        try {
            return await execute(...args);
        } finally {
            free += slots;
            // Let dependants of this completion enter the ready queue first.
            if (priority && waiting.length) setImmediate(dispatch);
            else dispatch();
        }
    };
}
