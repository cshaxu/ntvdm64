import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, hashFile, repo } from '../../test/observation/fixture-process.mjs';
import { matchingBlocks } from './mirror-edit-blocks.mjs';

export function armInventory(raw) {
    // Suppress directives inside comments while preserving physical positions and quoted strings.
    const lines = raw.toString('latin1').replace(/\/\*[\s\S]*?\*\/|\/\/[^\r\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'/g,
        match => match.startsWith('/') ? match.replace(/[^\r\n]/g, ' ') : match).split('\n');
    const arms = [], stack = [], errors = [];
    let logical = 1;
    for (let index = 0; index < lines.length; ++index, ++logical) {
        const physical = index + 1, recorded = logical;
        let line = lines[index].replace(/\r+$/, '');
        while (line.trimEnd().endsWith('\\') && index + 1 < lines.length) {
            ++logical;
            line = line.trimEnd().slice(0, -1) + ' ' + lines[++index].trimStart();
        }
        const match = line.match(/^\s*#\s*(if|ifdef|ifndef|elif|else|endif|error)\b(.*)/);
        if (match) {
            const [, directive, tail] = match;
            const frame = stack.at(-1);
            if (directive === 'endif') {
                if (frame) stack.pop();
                else errors.push({ line: physical, directive });
            } else if (directive === 'error') {
                if (frame) arms[frame.active].excluded = true;
            } else {
                const opens = directive === 'if' || directive === 'ifdef' || directive === 'ifndef';
                if (!opens && !frame) errors.push({ line: physical, directive });
                else {
                    const active = arms.length;
                    const parent = opens ? (frame?.active ?? null) : frame.parent;
                    const group = opens ? active : frame.group;
                    const marker = (lines[index + 1] ?? '').match(/^\s*#\s*line\s+(\d+)\b/);
                    arms.push({ line: physical, logical_line: recorded, directive,
                        expression: tail.trim().split(/\s+/).join(' '), parent, group,
                        body_line_marker: marker ? Number(marker[1]) : null, excluded: false });
                    if (opens) stack.push({ parent, active, group });
                    else frame.active = active;
                }
            }
        }
        const marker = line.match(/^\s*#\s*line\s+(\d+)\b/);
        if (marker) logical = Number(marker[1]) - 1;
    }
    if (stack.length) errors.push({ unclosed: stack.length });
    return [arms, errors];
}

const token = arm => JSON.stringify([arm.directive, arm.expression]);
function matchArms(original, current) {
    const pairs = new Map(), used = new Set(), anchors = new Map();
    const from = original.map(token), to = current.map(token);
    function pair(left, right) {
        pairs.set(left, right);
        used.add(right);
    }
    function addAnchor(id, line) {
        const key = JSON.stringify([to[id], line]);
        if (!anchors.has(key)) anchors.set(key, []);
        anchors.get(key).push(id);
    }
    for (const [id, arm] of current.entries()) {
        addAnchor(id, arm.logical_line);
        if (arm.body_line_marker && arm.body_line_marker - 1 !== arm.logical_line) addAnchor(id, arm.body_line_marker - 1);
    }
    for (const [id, arm] of original.entries()) {
        let candidates = anchors.get(JSON.stringify([from[id], arm.line])) ?? [];
        if (arm.group !== id && pairs.has(arm.group)) {
            const group = current[pairs.get(arm.group)].group;
            candidates = candidates.filter(candidate => current[candidate].group === group);
        }
        if (candidates.length === 1 && !used.has(candidates[0])) pair(id, candidates[0]);
    }
    // Branches of a matched group can still correspond after another branch was excluded.
    for (const [id, arm] of original.entries()) {
        if (pairs.has(id) || arm.group === id || !pairs.has(arm.group)) continue;
        const group = current[pairs.get(arm.group)].group;
        const candidates = [...current.keys()].filter(index =>
            !used.has(index) && current[index].group === group && to[index] === from[id]);
        if (candidates.length === 1) pair(id, candidates[0]);
    }
    for (const [left, right, size] of matchingBlocks(from, to)) {
        for (let offset = 0; offset < size; ++offset) {
            if (!pairs.has(left + offset) && !used.has(right + offset)) pair(left + offset, right + offset);
        }
    }

    const conflicts = new Set();
    for (const [id, actual] of pairs) {
        const expected = pairs.get(original[id].parent);
        let ancestor = current[actual].parent;
        if (expected !== undefined) {
            while (ancestor !== null && ancestor !== expected) ancestor = current[ancestor].parent;
            if (ancestor === null) conflicts.add(id);
        }
        const group = pairs.get(original[id].group);
        if (group !== undefined && current[group].group !== current[actual].group) conflicts.add(id);
    }
    const covered = new Set([...pairs].filter(([id, actual]) =>
        !conflicts.has(id) && current[actual].excluded).map(([id]) => id));
    const skipped = [], leads = [];
    for (const [id, arm] of original.entries()) {
        let parent = arm.parent;
        while (parent !== null && !covered.has(parent)) parent = original[parent].parent;
        if (parent !== null) {
            skipped.push(id);
            conflicts.delete(id);
        } else if (!pairs.has(id)) leads.push(id);
    }
    return { matched: Object.fromEntries(pairs), skipped_inside_error: skipped,
        unmatched_original_leads: leads, ancestry_conflicts: [...conflicts].sort((a, b) => a - b) };
}

const [identities, target, ...extra] = process.argv.slice(2);
assert(identities && target && !extra.length, 'Expected <identities.json> <fresh build output>');
const output = buildOwnedPath(target);
assert(!fs.existsSync(output), 'Output must be fresh');
const checkpoint = JSON.parse(fs.readFileSync(identities, 'utf8'));
assert(!checkpoint.not_in_census?.length && !checkpoint.not_in_tree?.length,
    'Tracked C/H mirror inventory is not reconciled');

const counts = {};
const add = (key, amount = 1) => { counts[key] = (counts[key] ?? 0) + amount; };
const files = checkpoint.files.map(row => {
    assert(/^src\/(?:mvdm-host|non-mvdm)\//.test(row.path) && /\.(?:c|h)$/i.test(row.path) &&
        !row.path.split('/').includes('..') && !row.path.includes('\\'), 'Outside host C/H audit scope: ' + row.path);
    const current = path.join(repo, row.path);
    assert(hashFile(current).toLowerCase() === row.current_sha256 &&
        hashFile(row.original).toLowerCase() === row.original_sha256, 'Identity changed after checkpoint: ' + row.path);
    const [old, oldErrors] = armInventory(fs.readFileSync(row.original));
    const [now, newErrors] = armInventory(fs.readFileSync(current));
    const comparison = matchArms(old, now);
    if (oldErrors.length || newErrors.length) add('parser_error_files');
    add('files');
    add('original_arms', old.length);
    add('current_arms', now.length);
    add('current_error_arms', now.filter(arm => arm.excluded).length);
    add('inside_existing_error', comparison.skipped_inside_error.length);
    add('unmatched_original_leads', comparison.unmatched_original_leads.length);
    add('files_with_leads', Number(comparison.unmatched_original_leads.length > 0));
    add('ancestry_conflicts', comparison.ancestry_conflicts.length);
    add('files_with_ancestry_conflicts', Number(comparison.ancestry_conflicts.length > 0));
    return { path: row.path, original: row.original, original_sha256: row.original_sha256,
        current_sha256: row.current_sha256, original_arms: old, current_arms: now,
        ...comparison, parser_errors: { original: oldErrors, current: newErrors } };
});
const result = { checkpoint_head: checkpoint.head, counts,
    extra_preprocessor_files: checkpoint.extra_preprocessor_files ?? [],
    assembly_condition_files: checkpoint.assembly_condition_files ?? [],
    extra_unresolved: checkpoint.extra_unresolved ?? [], files };
fs.writeFileSync(output, JSON.stringify(result, null, 2) + '\n', { flag: 'wx' });
console.log(JSON.stringify(counts));
