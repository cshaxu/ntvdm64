import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { buildOwnedPath, fixtureOptions, repo, writeJson } from '../../test/support/fixture-process.mjs';
import { coordinates } from './mirror-coordinates.mjs';
import { editBlocks, mirrorCost } from './mirror-edit-blocks.mjs';
import { arms, branchBody, guard, guardAnchors, isError, isLine, logicalLines, preferAncestry, sha, witnessedReferencePairs }
    from './mirror-exclusion-proof.mjs';

const pin = 'a2f6d7c93aa4f11efc51147566d5961c59a8ef89';
const roots = ['src/mvdm-host', 'src/non-mvdm', 'src/mvdm-guest'];
const projectMetadata = new Set(['src/mvdm-host/README.md', 'src/non-mvdm/README.md']);
const newLocalGuards = new Set(['src/mvdm-host/softpc.new/host/src/sim32.c', 'src/mvdm-host/softpc.new/obj.vdm/ntvdm.c']);
const byName = (left, right) => left < right ? -1 : Number(left > right);
const component = file => file.split('/').slice(0, 2).join('/');

function git(cwd, args, input) {
    return execFileSync('git', ['-C', cwd, ...args],
        { input, windowsHide: true, timeout: 120000, maxBuffer: 96 * 1024 * 1024 });
}

function ledgerRows(bytes) {
    const input = bytes.toString('utf8');
    const rows = [];
    let row = [];
    const fields = /(?:"((?:[^"]|"")*)"|([^,"\r\n]*))(,|\r?\n|$)/gy;
    while (fields.lastIndex < input.length) {
        const match = fields.exec(input);
        assert(match && match[0].length, 'Invalid mirror CSV entry');
        row.push(match[1] === undefined ? match[2] : match[1].replaceAll('""', '"'));
        if (match[3] !== ',') {
            rows.push(row);
            row = [];
        }
    }
    const header = rows.shift();
    return rows.map(values => {
        assert.equal(values.length, header.length, 'Malformed mirror CSV row');
        return Object.fromEntries(header.map((key, index) => [key, values[index]]));
    });
}

function readBlobs(root, ids) {
    const received = new Map();
    if (!ids.length) return received;
    const data = git(root, ['cat-file', '--batch'], ids.join('\n') + '\n');
    let cursor = 0;
    for (const expected of ids) {
        const end = data.indexOf(10, cursor);
        assert(end >= cursor, 'Missing Git blob header: ' + expected);
        const [identity, type, length] = data.toString('ascii', cursor, end).split(' ');
        assert(identity === expected && type === 'blob' && /^\d+$/.test(length), 'Wrong Git blob: ' + expected);
        cursor = end + 1;
        const size = Number(length);
        received.set(expected, data.subarray(cursor, cursor + size));
        cursor += size;
        assert.equal(data[cursor++], 10, 'Truncated Git blob: ' + expected);
    }
    assert.equal(cursor, data.length, 'Unexpected Git batch data');
    return received;
}

const [target, ...options] = process.argv.slice(2);
assert(target && !target.startsWith('-'), 'Expected <output> [--source-root <XP repo>] [--reference-census ... --reference-revision ...]');
const { Revision, SourceRoot = 'O:/repos.external/winxpscodes', ReferenceCensus, ReferenceRevision } =
    fixtureOptions([], ['Revision', 'SourceRoot', 'ReferenceCensus', 'ReferenceRevision'], options);
assert.equal(Boolean(ReferenceCensus), Boolean(ReferenceRevision), 'Reference census and revision must be supplied together');
const output = buildOwnedPath(target);
fs.mkdirSync(output);

const referenceFiles = new Map(), referenceExclusions = new Map();
let referenceRevision;
if (ReferenceCensus) {
    const read = name => JSON.parse(fs.readFileSync(path.join(ReferenceCensus, name), 'utf8'));
    referenceRevision = git(repo, ['rev-parse', '--verify', '--end-of-options', ReferenceRevision + '^{commit}']).toString().trim();
    for (const row of read('files.json')) {
        assert(!referenceFiles.has(row.path), 'Duplicate reference file: ' + row.path);
        referenceFiles.set(row.path, row);
    }
    for (const row of read('exclusions.json')) {
        assert(referenceFiles.has(row.path), 'Reference exclusion has no file identity: ' + row.path);
        if (!referenceExclusions.has(row.path)) referenceExclusions.set(row.path, []);
        referenceExclusions.get(row.path).push(row);
    }
}

const tree = new Map(), byBlob = new Map();
for (const item of git(SourceRoot, ['ls-tree', '-rz', pin]).toString('utf8').split('\0').filter(Boolean)) {
    const divider = item.indexOf('\t');
    const [, kind, blob] = item.slice(0, divider).split(' ');
    if (kind !== 'blob') continue;
    const name = item.slice(divider + 1);
    tree.set(name.toLowerCase(), [name, blob]);
    if (!byBlob.has(blob)) byBlob.set(blob, []);
    byBlob.get(blob).push(name);
}
const ledger = fs.readFileSync(path.join(repo, 'docs/etc/evidence/t485-s1/host-mirror-census.csv'));
const old = new Map(ledgerRows(ledger).map(row => [row.path, row]));
// Delivery reviews unstaged inputs. Git still lists a deleted working file
// in the index, so record the retirement before attempting to read it.
const retired = new Set(git(repo, ['diff', '--no-renames', '--diff-filter=D', '--name-only', '-z',
    'HEAD', '--', 'src/non-mvdm', 'src/mvdm-host']).toString('utf8').split('\0').filter(Boolean));
const head = git(repo, ['rev-parse', '--verify', '--end-of-options', (Revision ?? 'HEAD') + '^{commit}']).toString().trim();
const revision = new Map();
if (Revision) {
    retired.clear();
    for (const item of git(repo, ['ls-tree', '-rz', head, '--', ...roots]).toString().split('\0').filter(Boolean)) {
        const [id, file] = item.split('\t');
        revision.set(file, id.split(' ')[2]);
    }
}
const content = readBlobs(repo, [...new Set(revision.values())]);
const local = file => Revision ? content.get(revision.get(file)) : fs.readFileSync(path.join(repo, file));
const evidence = (commit, file) => git(repo, ['show', commit + ':docs/etc/evidence/' + file]);
const reviewedRevision = 'f150e5383f73861bf4c50260d3aac0bd68ae4403';
const reviewed = ledgerRows(evidence(reviewedRevision, 't512-s2-paths.csv'))
    .filter(row => row.operation === 'compress');
const transitions = new Map(reviewed.map(row => [row.path, row]));
const originals = readBlobs(repo, [...new Set(reviewed.map(row => row.previous_blob))]);
const history = '3249c52e6aaa471d08dacd4e596989cb49f2f058';
const legacy = new Map(JSON.parse(evidence(history,
    't495-s14-mirror-compression/preservation.json')).files.map(row => [row.path, row]));
const historicIds = new Map(git(repo, ['ls-tree', '-rz', history, '--', roots[0]]).toString()
    .split('\0').filter(Boolean).map(item => {
        const [id, file] = item.split('\t');
        return [file, id.split(' ')[2]];
    }));
const historic = readBlobs(repo, [...new Set([...legacy.keys()].map(file => historicIds.get(file)))]);
for (const [file, record] of legacy) {
    record.bytes = historic.get(historicIds.get(file));
    assert.equal(sha(record.bytes), record.afterSha256);
}
const scaffolding = [];
const tracked = Revision ? [...revision.keys()] : git(repo, ['ls-files', '-z', ...roots]).toString('utf8').split('\0')
    .filter(file => file && !retired.has(file));
tracked.sort((a, b) => roots.indexOf(component(a)) - roots.indexOf(component(b)) ||
    byName(a.toLowerCase(), b.toLowerCase()) || byName(a, b));
const paths = new Set(tracked);
const files = [], points = [], exclusions = [], unresolved = [], metadata = [], nonexclusions = [];

function discover(file, index) {
    const prior = old.get(file);
    if (projectMetadata.has(file)) {
        metadata.push({ path: file, sha256: sha(local(file)),
            role: 'project-owned mirror divergence register; not original source' });
        return undefined;
    }
    const root = component(file);
    const expected = 'Source/XPSP1/NT/' + (root === 'src/non-mvdm' ? '' : 'base/mvdm/') + file.slice(root.length + 1);
    let mapping = tree.get(expected.toLowerCase());
    if (prior && (prior.after_baseline !== 'XP' || (mapping && prior.after_original_blob !== mapping[1]))) {
        unresolved.push({ path: file, reason: 'ledger/path baseline disagreement', expected: mapping ?? null, prior });
        return undefined;
    }
    if (!mapping && prior) {
        const candidates = byBlob.get(prior.after_original_blob);
        if (candidates?.length === 1) mapping = [candidates[0], prior.after_original_blob];
    }
    if (!mapping) {
        unresolved.push({ path: file, reason: 'missing or ambiguous fixed original', expected });
        return undefined;
    }
    return { file, index, mapping, prior };
}

function diffLines(edits) {
    return edits.reduce((total, [, a, b, c, d]) => total + b - a + d - c, 0);
}

function measure({ file, index, mapping, prior }, original) {
    const current = local(file);
    const currentHash = sha(current), identical = original.equals(current);
    const source = { order: index + 1, path: file, original_path: mapping[0], original_blob: mapping[1],
        original_sha256: sha(original), current_sha256: currentHash, byte_identical: identical,
        prior_hash_matches: prior?.after_sha256 === currentHash };
    if (identical) {
        files.push({ ...source, raw_points: 0, raw_lines: 0, ...mirrorCost(file, []),
            exclusions: 0, unresolved_exclusions: 0 });
        return;
    }

    let inherited = new Map(), witnesses = new Map();
    if (referenceExclusions.has(file)) {
        const identity = referenceFiles.get(file);
        assert.equal(identity.original_blob, mapping[1], 'Reference original blob mismatch: ' + file);
        const load = (revision, name) => git(repo, ['show', revision + ':' + name]);
        [inherited, witnesses] = witnessedReferencePairs(original, load(referenceRevision, file), current,
            identity, referenceExclusions.get(file), load);
    }
    const [before, originalArms] = arms(original);
    const [after, currentArms] = arms(current);
    const logical = logicalLines(after);
    const raw = editBlocks(before, after);
    const removed = new Set(), inserted = new Set(), used = new Set();
    const errors = after.map((line, i) => isError(line) ? i : -1).filter(i => i !== -1);
    const oldErrors = new Set(before.filter(isError).map(guard));
    const masked = [];
    const exclusionOffset = exclusions.length;
    for (const [key, [start, end]] of currentArms) {
        const body = branchBody(after, start, end);
        if (body.length !== 1 || !isError(after[body[0]])) continue;
        const [error] = body;
        if (file === 'src/mvdm-host/softpc.new/base/dos/emm_mngr.c' &&
            after[error].trim() === '#error Excluded unsupported non-NTVDM LIM writeback profile') {
            nonexclusions.push({ path: file, current_error: error + 1,
                reason: 'local profile assertion; original writeback body remains selected for CCPU; no original body is masked' });
            used.add(error);
            continue;
        }

        let pair = originalArms.get(key), proof = 'exact conditional ancestry and arm ordinal';
        const anchors = guardAnchors(before, originalArms, after, start, end, error, logical);
        if (anchors.length === 1 && !preferAncestry(before, after, start, pair, anchors[0])) {
            pair = anchors[0];
            proof = 'original arm guard (recorded profile alias permitted) and exact logical-line anchor; changed guard remains counted';
        }
        if (!anchors.length && pair && start >= 3 && after[start].trim() === '#ifdef X86GFX') {
            // Splitting the XP guard around getNtScreenState shifts later ordinals.
            const context = after.slice(start - 3, start + 1).join('');
            const exact = [...originalArms.values()].filter(([i]) => before.slice(i - 3, i + 1).join('') === context);
            if (exact.length === 1) {
                pair = exact[0];
                proof = 'unique XP guard with three exact preceding lines';
            }
        }
        const witness = witnesses.get(error);
        if (inherited.has(error)) {
            pair = inherited.get(error);
            proof = 'verified prior census/source ' + (witness?.commit ?? referenceRevision) +
                '; identical source except blank/numeric #line edits; original arm and error-only shell rechecked';
        }
        if (!pair) continue;
        const [a, b] = pair;
        if (removed.has(a + 1)) {
            if (file.endsWith('/host/src/nt_fulsc.c') && after[start - 5]?.includes('getNtScreenState') && after[start].trim() === '#ifdef X86GFX') {
                used.add(error);
                nonexclusions.push({ path: file, current_error: error + 1, reason: 'local split of already paired X86GFX arm' });
            }
            continue;
        }
        used.add(error);
        if (before.slice(a + 1, b).some(isError)) continue;
        masked.push(key);
        for (let i = a + 1; i < b; ++i) removed.add(i);
        for (let i = start + 1; i < end; ++i) if (!isLine(after[i])) inserted.add(i);
        const record = { path: file, original_start: a + 2, original_end: b, current_error: error + 1,
            proof: proof + '; replacement body contains only error/line/blank' };
        if (witness) record.witness = witness;
        exclusions.push(record);
    }
    const unmatched = [];
    for (const error of errors) {
        if (used.has(error) || oldErrors.has(guard(after[error]))) continue;
        if (newLocalGuards.has(file)) nonexclusions.push({ path: file, current_error: error + 1,
            reason: 'new local guard replaces original unconditional code; all omitted bytes remain counted and require S23 review' });
        else unmatched.push(error + 1);
    }
    if (unmatched.length) unresolved.push({ path: file, reason: 'unpaired error directives', lines: unmatched });

    const left = [...before.keys()].filter(index => !removed.has(index));
    const right = [...after.keys()].filter(index => !inserted.has(index));
    const xp = left.map(i => before[i]);
    const unadjusted = editBlocks(xp, right.map(i => after[i]), file);
    const transition = transitions.get(file);
    const reviewedFile = transition && currentHash !== transition.final_sha256 &&
        !current.equals(originals.get(transition.previous_blob)) &&
        git(repo, ['show', reviewedRevision + ':' + file]);
    const layout = component(file) === roots[0]
        ? coordinates(before, after, right, masked, transition?.xp_blob === mapping[1] ? transition : undefined,
            originals.get(transition?.previous_blob), legacy.get(file), reviewedFile)
        : { positions: right, changes: [] };
    const measured = layout.changes.length ? editBlocks(xp, layout.source, file) : unadjusted;
    for (const change of layout.changes) scaffolding.push({ path: file, ...change });
    const relevant = { ...source, raw_points: raw.length, raw_lines: diffLines(raw), ...mirrorCost(file, measured),
        post_error_points: unadjusted.length, post_error_lines: diffLines(unadjusted),
        exclusions: exclusions.length - exclusionOffset, unresolved_exclusions: unmatched.length };
    for (const edit of measured) {
        const [kind, a, b, c, d] = edit;
        const cost = mirrorCost(file, [edit]);
        points.push({ id: 'X' + String(points.length + 1).padStart(5, '0'), path: file, kind,
            original_line: (left[a] ?? before.length) + 1, current_line: (layout.positions[c] ?? after.length) + 1,
            removed: b - a, added: d - c, counted: !!cost.nonerror_points, counted_lines: cost.nonerror_lines,
            status: 'unreviewed', decision: null });
    }
    files.push(relevant);
    console.log(index + 1, file, relevant.nonerror_points, relevant.nonerror_lines, unmatched.length);
}

for (let offset = 0; offset < tracked.length; offset += 64) {
    const entries = tracked.slice(offset, offset + 64).map((file, i) => discover(file, offset + i));
    const need = entries.filter(Boolean);
    const blobs = readBlobs(SourceRoot, [...new Set(need.map(entry => entry.mapping[1]))]);
    for (const entry of need) measure(entry, blobs.get(entry.mapping[1]));
}
const position = new Map(tracked.map((file, index) => [file, index]));
unresolved.sort((left, right) => position.get(left.path) - position.get(right.path));

const counts = {};
for (const root of roots) {
    const selected = files.filter(row => row.path.startsWith(root + '/'));
    counts[root] = {
        files: selected.length,
        ...Object.fromEntries(['raw_points', 'raw_lines', 'post_error_points', 'post_error_lines'].map(key =>
            [key, selected.reduce((sum, row) => sum + (row[key] ?? 0), 0)])),
        coordinate_blocks: scaffolding.filter(row => component(row.path) === root).length,
        coordinate_lines: scaffolding.reduce((sum, row) => sum +
            (component(row.path) === root ? row.previous.length + row.current.length : 0), 0),
        exclusion_arms: selected.reduce((sum, row) => sum + row.exclusions, 0),
        byte_identical: selected.filter(row => row.byte_identical).length,
        nonerror_identical: selected.filter(row => row.lexical_points === 0).length,
        deletion_only_files: selected.filter(row => row.lexical_points && !row.nonerror_points).length,
        counted_files: selected.filter(row => row.nonerror_points > 0).length,
        lexical_points: selected.reduce((total, row) => total + row.lexical_points, 0),
        lexical_lines: selected.reduce((total, row) => total + row.lexical_lines, 0),
        added_lines: selected.reduce((total, row) => total + row.added_lines, 0),
        removed_lines: selected.reduce((total, row) => total + row.removed_lines, 0),
        nonerror_points: selected.reduce((total, row) => total + row.nonerror_points, 0),
        nonerror_lines: selected.reduce((total, row) => total + row.nonerror_lines, 0)
    };
}
const meta = new Set(metadata.map(row => row.path));
const summary = { head, pin,
    coordinates_sha256: sha(fs.readFileSync(new URL('./mirror-coordinates.mjs', import.meta.url))),
    accounting: 'xp-subset-v3: verified C2 coordinates recorded separately; ordered C1 subsequence first, raw alignment unchanged; nonerror scores local width only in src/non-mvdm; lexical retains both sides',
    matcher_sha256: sha(fs.readFileSync(new URL('./mirror-edit-blocks.mjs', import.meta.url))),
    script_sha256: sha(fs.readFileSync(new URL(import.meta.url))), input_ledger_sha256: sha(ledger),
    tracked: tracked.length, measured: files.length, metadata: metadata.length, unresolved: unresolved.length,
    missing_from_old: tracked.filter(file => !old.has(file) && !meta.has(file) && !file.startsWith('src/mvdm-guest/')).sort(),
    retired_from_head: [...retired],
    absent_from_tree: [...old.keys()].filter(file => !paths.has(file)).sort(), counts,
    status: unresolved.length ? 'unresolved masks remain counted' : 'lexical census complete; semantic review and decisions remain pending' };
for (const [name, data] of Object.entries({ files, points, exclusions, scaffolding, unresolved, metadata, nonexclusions, summary }))
    writeJson(path.join(output, name + '.json'), data);
console.log(JSON.stringify(summary, null, 2));
