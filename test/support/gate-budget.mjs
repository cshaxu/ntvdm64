import assert from 'node:assert/strict';

const tiers = ['L0', 'L1', 'L2', 'L3', 'L4', 'L5'];

// Supervised children can split a marker across writes or batch several releases.
export function gateProgress(marker, notify) {
    let partial = '';
    return { onOutput(chunk) {
        const rows = (partial + chunk).split(/\r?\n/);
        partial = rows.pop();
        for (const row of rows) if (row === marker) notify();
    } };
}

export function gateSlots(value = process.env.NTVDM_GATE_LIMIT ?? 4) {
    assert(/^[1-4]$/.test(String(value)), 'Gate limit must be 1..4');
    return Number(value);
}

function pool(limit, planned, observe) {
    assert.equal(limit, gateSlots(limit));
    const waiting = [];
    const held = new Set();
    // A task may finish collecting input before its exclusive consumer exits.
    const blocked = job => held.has(job.resource) || held.has(job.lifetimeResource);
    let free = limit;
    let pending;
    function request() {
        // All promise continuations, including newly unblocked children,
        // must enter this turn's ready queue before selecting the next job.
        if (planned) pending ??= setImmediate(dispatch);
        else dispatch();
    }
    function dispatch() {
        pending = undefined;
        if (planned) waiting.sort((a, b) => a.level - b.level ||
            a.rank - b.rank || a.round - b.round || a.order - b.order);
        while (free && waiting.length) {
            // Backfill once, then let releases accumulate for the oldest
            // ready wide request. Resource waiters cannot reserve capacity.
            let index = -1;
            for (const [i, job] of waiting.entries()) {
                if (blocked(job)) continue;
                if (job.slots <= free) { index = i; break; }
                if (planned && job.bypassed) break;
            }
            if (index < 0) break;
            if (planned) for (let i = 0; i < index; ++i)
                if (!blocked(waiting[i])) waiting[i].bypassed = true;
            const [{ slots, resource, lifetimeResource, start }] = waiting.splice(index, 1);
            free -= slots;
            if (resource) held.add(resource);
            if (lifetimeResource) held.add(lifetimeResource);
            start();
        }
    }
    return async job => {
        const { slots, resource, lifetimeResource, level, order, index } = job;
        // Unit priorities express component layers. Among integration groups
        // admit wide children first, then interleave equal-width submissions.
        const rank = level === 0 ? job.priority ?? 0 : index == null ? -1 : -slots;
        const round = level === 0 ? 0 : index ?? job.round ?? 0;
        assert(Number.isInteger(slots) && slots >= 1 && slots <= limit);
        assert(!lifetimeResource || lifetimeResource !== resource);
        observe?.(job, 'ready');
        await new Promise(start => {
            waiting.push({ slots, resource, lifetimeResource, level, order, rank, round, start });
            request();
        });
        let owns = Boolean(resource);
        function releaseResource() {
            if (!owns) return;
            owns = false;
            held.delete(resource);
            if (waiting.length) request();
        }
        let remaining = slots;
        function releaseSlot() {
            assert(remaining > 1, 'Keep the last slot until task cleanup');
            observe?.(job, 'resize');
            job.slots = --remaining;
            free++;
            if (waiting.length) request();
        }
        try {
            observe?.(job, 'start');
            return await job.run(releaseResource, releaseSlot);
        } finally {
            free += remaining;
            if (lifetimeResource) held.delete(lifetimeResource);
            if (owns) releaseResource();
            else if (waiting.length) request();
            observe?.(job, 'finish');
        }
    };
}

export function limitGates(execute, limit = gateSlots(), width = () => 1) {
    const reserve = pool(limit, false);
    return (...args) => reserve({ slots: width(args[0]), run: () => execute(...args) });
}

// Validate the entire graph before starting work. Only data edges affect
// readiness. Tier, width and submission order break ties between ready jobs.
function topology(jobs) {
    const nodes = new Map();
    const ordered = [];
    for (const job of jobs) {
        const level = tiers.indexOf(job.tier);
        assert(level >= 0, 'Unknown tier: ' + job.tier);
        assert(job.id && !nodes.has(job.id), 'Missing or duplicate job id: ' + job.id);
        nodes.set(job.id, { dependsOn: [], ...job, slots: job.slots ?? 1, level, order: nodes.size });
    }
    function visit(id) {
        const node = nodes.get(id);
        assert(node, 'Missing dependency: ' + id);
        if (node.dependencies) return node;
        assert(!node.visiting, 'Dependency cycle at ' + id);
        node.visiting = true;
        if (node.milestone) {
            assert(!node.dependsOn.length && node.milestone.ready, 'Invalid milestone: ' + id);
            node.producer = visit(node.milestone.from);
        }
        node.dependencies = node.dependsOn.map(visit);
        ordered.push(node);
        return node;
    }
    // Interleave direct readers of independent leased inputs just like
    // group children. This breaks ties only, never adds a graph edge.
    for (const node of nodes.values()) {
        visit(node.id);
        if (node.dependencies.length !== 1) continue;
        const [source] = node.dependencies;
        if (source.dispose) {
            node.round = source.readers ?? 0;
            source.readers = node.round + 1;
        }
    }
    // Interleave independent materializations with other groups. Within a
    // tier give the largest pending input a head start. Cached inputs need
    // no estimate and retain their registration order.
    const rounds = new Map();
    for (const job of ordered.filter(n => n.dispose && n.pendingBytes > 0)
        .sort((a,b) => b.pendingBytes - a.pendingBytes)) {
        job.round = rounds.get(job.tier) ?? 0;
        rounds.set(job.tier, job.round + 1);
    }
    return ordered;
}

// Coordinators never reserve a slot while waiting for their own children.
// Even if the first failure breaks a join, drain every submitted lease.
async function group(node, reserve) {
    const children = [];
    function submit(child) {
        const index = children.length;
        const task = reserve({ id: node.id + '/' + index, ...child, slots: child.slots ?? 1,
            parent: node.id, index, tier: node.tier, level: node.level, order: node.order });
        children.push(task);
        return task;
    }
    try {
        return await node.run(submit);
    } finally {
        await Promise.allSettled(children);
    }
}

export async function runGatePlan(jobs, limit = gateSlots(), observe) {
    if (process.env.NTVDM_TRACE_ENTRY) console.log('queue-ready', Date.now());
    const reserve = pool(limit, true, observe);
    return runGraph(jobs, node => node.group ? group(node, reserve) : reserve(node));
}

// Subgraphs share the enclosing gate's leases. A coordinator waiting for
// a build milestone never occupies a slot.
export async function runGraph(jobs, execute) {
    const ordered = topology(jobs);
    for (const node of ordered) {
        if (node.producer) {
            // A producer can publish a result before its own tests finish.
            // Failure or exit without the result must unblock every waiter.
            node.done = Promise.race([node.milestone.ready, node.producer.done.then(() => {
                throw Error('Missing milestone: ' + node.id);
            })]);
        } else {
            node.done = Promise.all(node.dependencies.map(dep => dep.done))
                .then(inputs => execute(node, ...inputs));
        }
    }
    await join(ordered.map(node => node.done));
}

// Drain every owner before cleanup. A dependency failure can reach several
// children, so report each cause once and keep successful values in input order.
export async function join(tasks) {
    const results = await Promise.allSettled(tasks);
    const errors = new Set(results.filter(r => r.status === 'rejected').map(r => r.reason));
    if (errors.size) throw new AggregateError(errors, [...errors].map(error => error.message).join('\n'));
    return results.map(r => r.value);
}
