// Longest-contiguous-match ordering used by both historical mirror inventories.
// Repeated tokens remain eligible at every frequency. Ties select the earliest
// span on the left, then the earliest span on the right.
export function matchingBlocks(left, right) {
    const positions = new Map();
    for (let index = 0; index < right.length; ++index) {
        const key = right[index];
        if (!positions.has(key)) positions.set(key, []);
        positions.get(key).push(index);
    }

    const matches = [];
    const regions = [[0, left.length, 0, right.length]];
    const lengthAt = new Uint32Array(right.length);
    const lastRow = new Uint32Array(right.length);
    let generation = 0;
    while (regions.length) {
        const [first, last, low, high] = regions.pop();
        let bestLeft = first, bestRight = low, bestSize = 0;
        ++generation;
        for (let index = first; index < last; ++index, ++generation) {
            const candidates = positions.get(left[index]);
            if (!candidates) continue;
            // Descending updates leave the prior row's diagonal available in place.
            for (let slot = candidates.length - 1; slot >= 0; --slot) {
                const at = candidates[slot];
                if (at < low) break;
                if (at >= high) continue;
                const size = at > low && lastRow[at - 1] === generation - 1 ? lengthAt[at - 1] + 1 : 1;
                lengthAt[at] = size;
                lastRow[at] = generation;
                const beginLeft = index - size + 1, beginRight = at - size + 1;
                if (size > bestSize || (size === bestSize &&
                    (beginLeft < bestLeft || (beginLeft === bestLeft && beginRight < bestRight)))) {
                    bestLeft = beginLeft;
                    bestRight = beginRight;
                    bestSize = size;
                }
            }
        }
        if (!bestSize) continue;
        matches.push([bestLeft, bestRight, bestSize]);
        if (first < bestLeft && low < bestRight) regions.push([first, bestLeft, low, bestRight]);
        if (bestLeft + bestSize < last && bestRight + bestSize < high)
            regions.push([bestLeft + bestSize, last, bestRight + bestSize, high]);
    }

    const blocks = [];
    for (const block of matches.sort((a, b) => a[0] - b[0] || a[1] - b[1])) {
        const prior = blocks.at(-1);
        if (prior && prior[0] + prior[2] === block[0] && prior[1] + prior[2] === block[1]) prior[2] += block[2];
        else blocks.push(block);
    }
    blocks.push([left.length, right.length, 0]);
    return blocks;
}

export function editBlocks(left, right, file = '') {
    // A repeated run can attract the longest match before an earlier retained line.
    if (file.startsWith('src/non-mvdm/')) {
        const gaps = [];
        let start = 0;
        for (let i = 0; i <= right.length; ++i) {
            const at = i === right.length ? left.length : left.indexOf(right[i], start);
            if (at < 0) break;
            if (start < at) gaps.push(['delete', start, at, i, i]);
            if (i === right.length) return gaps;
            start = at + 1;
        }
    }
    const edits = [];
    let a = 0, b = 0;
    for (const [nextA, nextB, size] of matchingBlocks(left, right)) {
        if (a < nextA || b < nextB)
            edits.push([a === nextA ? 'insert' : b === nextB ? 'delete' : 'replace', a, nextA, b, nextB]);
        a = nextA + size;
        b = nextB + size;
    }
    return edits;
}

// Charge local lines for C1 and both sides elsewhere.
export function mirrorCost(file, edits) {
    const subset = file.startsWith('src/non-mvdm/');
    let points = 0, added = 0, removed = 0;
    for (const [, a, b, c, d] of edits) {
        if (!subset || d > c) ++points;
        added += d - c;
        removed += b - a;
    }
    return { nonerror_points: points, nonerror_lines: added + (subset ? 0 : removed),
        lexical_points: edits.length, lexical_lines: added + removed,
        added_lines: added, removed_lines: removed };
}
