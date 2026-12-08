import assert from 'node:assert/strict';

export function correlateWowCallbacks(latency, callbacks, window, thread) {
    assert(latency.length === 15 && callbacks.length === 30, 'Incomplete input/callback set');
    const records = [...callbacks].sort((a, b) => a.slot - b.slot);
    assert.equal(new Set(records.map(row => row.slot)).size, 30, 'Repeated reservation');
    const output = [];
    for (let index = 0; index < latency.length; ++index) {
        const { operation, start, stop, frequency } = latency[index];
        const [down, up] = records.slice(index * 2, index * 2 + 2);
        assert(start <= stop && frequency > 0n, 'Invalid input interval');
        for (const row of [down, up]) {
            assert(row.window === window && row.thread === thread && row.normal && row.accepted &&
                row.frequency === frequency && row.returned >= row.entered, 'Wrong native callback identity/state/clock');
            assert(row.phase_count === 1 && row.phase_entered >= row.entered && row.phase_returned >= row.phase_entered &&
                row.phase_returned <= row.returned, 'Ambiguous or unordered dispatch phase');
        }
        const expectedDown = index < 12 ? 516 : 513;
        assert(operation === BigInt(index) && down.message === expectedDown && up.message === expectedDown + 1 &&
            down.entered <= up.entered && down.entered + 1n >= start && stop + 1n >= down.entered, 'Wrong input-to-callback pairing');
        const last = down.returned > up.returned ? down.returned : up.returned;
        const microseconds = ticks => Number(ticks) * 1000000 / Number(frequency);
        const result = {
            operation: index, kind: index < 12 ? 'flag' : 'reveal', window, thread, frequency: Number(frequency),
            entryDelayUs: microseconds(down.entered - start), downCallbackUs: microseconds(down.returned - down.entered),
            upCallbackUs: microseconds(up.returned - up.entered), callbackSpanUs: microseconds(last - down.entered),
            betweenCallbacksUs: microseconds(up.entered - down.returned), observationAfterReturnUs: microseconds(stop - last),
            totalUs: microseconds(stop - start), nested: up.entered < down.returned
        };
        for (const [name, row] of [['down', down], ['up', up]]) {
            result[name + 'PreUs'] = microseconds(row.phase_entered - row.entered);
            result[name + 'DispatchUs'] = microseconds(row.phase_returned - row.phase_entered);
            result[name + 'PostUs'] = microseconds(row.returned - row.phase_returned);
        }
        output.push(result);
    }
    return output;
}
