import assert from 'node:assert/strict';
import { arms, blank, isLine, lines, logicalLines, sha } from './mirror-exclusion-proof.mjs';
import { editBlocks, matchingBlocks } from './mirror-edit-blocks.mjs';

const numeric = line => /^[ \t]*#[ \t]*line[ \t]+[1-9]\d*[ \t]*(?:\r?\n)?$/.test(line);

// Only replay a reviewed transition on the exact reviewed region. The old
// side must undergo the same arm removal, including newly excluded bodies.
// Keep physical coordinates even for a removed gap (next retained boundary).
export function coordinates(original, current, right, masked, proof, prior, historical, reviewed) {
    const source = right.map(i => current[i]);
    const unchanged = { source, positions: right, changes: [] };
    if (original.some(isLine)) return unchanged;
    let replay = proof && sha(Buffer.from(current.join(''), 'latin1')) === proof.final_sha256;
    if (!replay && proof && reviewed && sha(reviewed) === proof.final_sha256) {
        // Reverse only frozen gaps still inside unchanged runs. Product edits
        // elsewhere stay in the image compared with XP. A changed coordinate,
        // branch structure or two-line context invalidates reuse of that gap.
        const old = lines(prior), fixed = lines(reviewed);
        const guards = text => text.filter(line => /^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b/.test(line));
        const runs = matchingBlocks(fixed, current);
        const expected = logicalLines(fixed), actual = logicalLines(current);
        const restored = current.slice();
        if (JSON.stringify(guards(fixed)) !== JSON.stringify(guards(current))) return unchanged;
        for (const [, a, b, c, d] of editBlocks(old, fixed).reverse()) {
            const run = runs.find(([i,, n]) => i <= Math.max(0, c - 2) && i + n >= Math.min(fixed.length, d + 2));
            if (!run) continue;
            const at = run[1] + c - run[0];
            if (expected[c] !== actual[at]) continue;
            restored.splice(at, d - c, ...old.slice(a, b));
        }
        prior = Buffer.from(restored.join(''), 'latin1');
        replay = true;
    }
    let retained = right, input = current;
    if (replay) {
        const [old, branches] = arms(prior);
        const omit = new Set();
        for (const key of masked) {
            const range = branches.get(key);
            if (!range) return unchanged;
            for (let i = range[0] + 1; i < range[1]; ++i)
                if (!isLine(old[i])) omit.add(i);
        }
        input = old;
        retained = [...old.keys()].filter(i => !omit.has(i));
    }
    if (historical) {
        // T495 checked every numeric reset. Later product changes can reuse
        // that proof only at an unchanged, unique local boundary with the
        // same enclosing conditional directives.
        const region = (text, i) => text.slice(Math.max(0, i - 2), i + 3).join('');
        const signature = text => {
            const stack = [];
            return text.map((line, i) => {
                if (/^\s*#\s*(?:if|ifdef|ifndef)\b/.test(line)) stack.push([line]);
                if (/^\s*#\s*(?:else|elif)\b/.test(line)) stack.at(-1)?.push(line);
                if (/^\s*#\s*endif\b/.test(line)) stack.pop();
                return numeric(line) ? JSON.stringify([stack, region(text, i)]) : null;
            });
        };
        const known = signature(lines(historical.bytes));
        const actual = signature(input);
        const unique = (keys, value) => keys.indexOf(value) === keys.lastIndexOf(value) && keys.includes(value);
        retained = retained.filter(i => !actual[i] || !unique(known, actual[i]) || !unique(actual, actual[i]));
    }
    if (retained === right) return unchanged;
    const restored = retained.map(i => input[i]);

    const positions = [], changes = [];
    let old = 0, now = 0;
    for (const [, a, b, c, d] of editBlocks(restored, source)) {
        while (old < a) { positions.push(right[now++]); ++old; }
        assert.equal(now, c);
        const priorGap = restored.slice(a, b), gap = source.slice(c, d);
        if (![...priorGap, ...gap].every(line => blank(line) || numeric(line))) return unchanged;
        changes.push({ current_line: (right[c] ?? current.length) + 1,
            previous: priorGap, current: gap });
        while (old < b) { positions.push(right[c] ?? current.length); ++old; }
        now = d;
    }
    return { source: restored, positions: positions.concat(right.slice(now)), changes };
}
