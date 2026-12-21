import assert from 'node:assert/strict';
import test from 'node:test';
import { changedReferencePairs, lines, preferAncestry, referenceErrorPairs, sha, witnessedReferencePairs }
    from '../../../tools/audit/mirror-exclusion-proof.mjs';
import { coordinates } from '../../../tools/audit/mirror-coordinates.mjs';
import { editBlocks, matchingBlocks, mirrorCost } from '../../../tools/audit/mirror-edit-blocks.mjs';

const subset = 'src/non-mvdm/public/internal/shell/inc/pif.h';
const bytes = value => Buffer.from(value);

test('C2 compensation binds exact input and preserves nearby real adaptations', () => {
    const old = bytes('host();\n\n\n\nend();\n');
    const next = bytes('host();\n#line 5\nend();\n');
    const proof = { final_sha256: sha(next) };
    const check = (text, xp = 'xp();\n\n\n\nend();\n', prior = old) => {
        const source = lines(text);
        return coordinates(lines(bytes(xp)), source, [...source.keys()], [], proof, prior);
    };
    const result = check(next);
    assert.deepEqual(result.source, lines(old));
    assert.deepEqual(result.positions, [0, 1, 1, 1, 2]);
    assert.equal(result.changes.length, 1);
    assert.equal(check(bytes('host();\n#line 6\nend();\n')).changes.length, 0);
    assert.equal(check(bytes('host();\nend();\n')).changes.length, 0);
    assert.equal(check(next, '#line 5\nend();\n').changes.length, 0);
    assert.equal(check(next, 'xp();\n', bytes('other();\nend();\n')).changes.length, 0);
});

test('C2 retains verified prefix compensation while charging all later edits', () => {
    const prior = bytes('a\n\n\n\nb\nc\nd\n');
    const fixed = bytes('a\n#line 5\nb\nc\nd\n');
    const proof = { final_sha256: sha(fixed) };
    const check = text => {
        const source = lines(bytes(text));
        return coordinates(lines(prior), source, [...source.keys()], [], proof, prior, undefined, fixed);
    };
    const result = check('a\n#line 5\nb\nc\nnew\n#line 8\n');
    assert.deepEqual(result.source, lines(bytes('a\n\n\n\nb\nc\nnew\n#line 8\n')));
    assert.equal(result.changes.length, 1);
    assert.equal(check('a\n#line 6\nb\nc\nd\n').changes.length, 0);
    assert.equal(check('a\n#line 5\nb\nchanged\nd\n').changes.length, 0);
});

test('C2 replays only untouched gaps across independent product edits', () => {
    const prior = bytes('a\nb\nc\n\n\n\nd\ne\nf\ng\nh\n\n\n\ni\nj\n');
    const fixed = bytes('a\nb\nc\n#line 7\nd\ne\nf\ng\nh\n#line 15\ni\nj\n');
    const check = text => {
        const s = lines(bytes(text));
        return coordinates(lines(prior), s, [...s.keys()], [], {final_sha256: sha(fixed)}, prior, undefined, fixed);
    };
    const changed = fixed.toString().replace('f\n', 'product\n');
    assert.deepEqual(check(changed).source.join(''), prior.toString().replace('f\n', 'product\n'));
    assert.equal(check(changed.replace('i\n', 'edited\n')).changes.length, 1);
    assert.equal(check(changed.replace('#line 15', '#line 20')).changes.length, 1);
    assert.equal(check(changed.replace('product', 'product\nextra')).changes.length, 1);
    assert.equal(check('#ifdef X\n'+changed+'#endif\n').changes.length, 0);
});

test('C2 historical resets require an unchanged unique conditional context', () => {
    const old = '#if A\na\nb\n#line 42\nc\nd\n#endif\n';
    const check = text => {
        const source = lines(bytes(text));
        return coordinates([], source, [...source.keys()], [], undefined, undefined, { bytes: bytes(old) });
    };
    assert.equal(check(old).changes.length, 1);
    assert.equal(check(old.replace('A', 'B')).changes.length, 0);
    assert.equal(check(old + old).changes.length, 0);
    assert.equal(check(old.replace('42', '43')).changes.length, 0);
});

test('an annotated outer else must not reuse an inner numeric anchor', () => {
    const xp = ['#else\n', '#else /* outer */\n'];
    assert.ok(preferAncestry(xp, [xp[1]], 0, [1, 2], [0, 1]));
    assert.ok(!preferAncestry(xp, [xp[0]], 0, [1, 2], [0, 1]));
});
const original = bytes('#if DBG\nfirst();\n#endif\n#if DBG\nsecond();\n#endif\n');
const reference = bytes('#line 4\n#if DBG\n#error excluded\n#endif\n');
const current = bytes('#if DBG\n#error excluded\n#endif\n');
const identity = { path: 'unit.c', original_sha256: sha(original), current_sha256: sha(reference) };
const record = { original_start: 5, original_end: 5, current_error: 3 };
const expected = new Map([[1, [3, 5]]]);

test('only strict C1 subsequences override a misleading repeated run', () => {
    const xp = lines(bytes('b\nc\na\nx\nb\ny\nc\n'));
    const local = lines(bytes('a\nb\nc\n'));
    const cost = rows => mirrorCost(subset, editBlocks(xp, rows, subset));
    assert.equal(cost(local).nonerror_lines, 0);
    assert.equal(cost(local).removed_lines, 4);
    assert.ok(cost([...local, 'c\n']).nonerror_lines);
    assert.ok(cost(['a\n', 'c\n', 'b\n']).nonerror_lines);
    assert.ok(cost(['a\n', 'b\n', 'c']).nonerror_lines);
    assert.ok(cost(['a\n', 'b\r\n', 'c\n']).nonerror_lines);
    assert.deepEqual(editBlocks(xp, local, 'src/mvdm-host/a.c'), editBlocks(xp, local));
    assert.ok(mirrorCost(subset, editBlocks(xp, local)).nonerror_lines);
});

test('XP subset charges local widths, including replacements with a net deletion', () => {
    const edits = editBlocks(['a', 'b', 'c', 'd', 'e', 'f'], ['x', 'c', 'e', 'f', 'y']);
    const lexical = { lexical_points: 3, lexical_lines: 5, added_lines: 2, removed_lines: 3 };
    assert.deepEqual(mirrorCost(subset, edits),
        { ...lexical, nonerror_points: 2, nonerror_lines: 2 });
    for (const root of ['mvdm-host', 'mvdm-guest'])
        assert.deepEqual(mirrorCost('src/' + root + '/a.c', edits),
            { ...lexical, nonerror_points: 3, nonerror_lines: 5 });
});

test('retained-branch omissions are recorded without charging a subset edit', () => {
    const edits = editBlocks(lines(original), lines(bytes('#if DBG\n#endif\n#if DBG\nsecond();\n#endif\n')));
    assert.deepEqual(mirrorCost(subset, edits), {
        lexical_points: 1, lexical_lines: 1, added_lines: 0, removed_lines: 1,
        nonerror_points: 0, nonerror_lines: 0
    });
});

test('subset replacements charge all new lines and only the exact C1 directory qualifies', () => {
    const edits = editBlocks(['old'], ['first', 'second']);
    assert.equal(mirrorCost(subset, edits).nonerror_lines, 2);
    assert.equal(mirrorCost(subset.replace('non-mvdm/', 'non-mvdm-other/'), edits).nonerror_lines, 3);
    assert.equal(mirrorCost(subset, []).lexical_points, 0);
});

test('repeat guard retains its original arm after numeric #line or blank changes', () => {
    assert.deepEqual(referenceErrorPairs(original, reference, current, identity, [record]), expected);
    assert.deepEqual(referenceErrorPairs(original, reference, bytes('\n' + current), identity, [record]), new Map([[2, [3, 5]]]));
    assert.notDeepEqual(lines(reference), lines(current));
});

test('identical source with no diagnostic anchor uses ordinary discovery', () => {
    const matched = { ...identity, current_sha256: sha(current) };
    const removed = { ...record, current_error: 2 };
    assert.deepEqual(changedReferencePairs(original, current, current, matched, [removed]), new Map());
    assert.throws(() => changedReferencePairs(original, current, bytes('\n' + current), matched, [removed]), /source proof/);
    assert.throws(() => changedReferencePairs(original, current, current, { ...matched, current_sha256: 'bad' }, [removed]), /hash/);
});

test('edits beyond blank lines and numeric #line cannot inherit proof', () => {
    for (const modified of [current + 'call();\n', current + '/* changed */\n', current + '#define X 1\n',
        String(current).replace('DBG', 'OTHER'), '#line 4 "different.c"\n' + current]) {
        assert.deepEqual(referenceErrorPairs(original, reference, bytes(modified), identity, [record]), new Map());
    }
});

test('wrong identities are refused', () => {
    for (const key of ['original_sha256', 'current_sha256'])
        assert.throws(() => referenceErrorPairs(original, reference, current, { ...identity, [key]: '0'.repeat(64) }, [record]), /hash/);
});

test('invalid spans, duplicate exclusions and substituted guards are refused', () => {
    for (const changes of [{ current_error: 2 }, { original_end: 4 }, { original_start: 3 },
        { original_start: 2, original_end: 2 }])
        assert.throws(() => referenceErrorPairs(original, reference, current, identity, [{ ...record, ...changes }]));
    assert.throws(() => referenceErrorPairs(original, reference, current, identity, [record, record]), /Duplicate/);
});

test('original diagnostics cannot be exclusions', () => {
    const modified = bytes(String(original).replace('second();', '#error original diagnostic'));
    assert.throws(() => referenceErrorPairs(modified, reference, current,
        { ...identity, original_sha256: sha(modified) }, [record]), /excludable/);
});

test('changed original guards cannot inherit proof', () => {
    const modified = bytes(String(original).replace('DBG\nsecond', 'OTHER\nsecond'));
    assert.throws(() => referenceErrorPairs(modified, reference, current,
        { ...identity, original_sha256: sha(modified) }, [record]), /guard mismatch/);
});

test('a reference arm with active code is not an error-only shell', () => {
    const modified = bytes(String(reference).replace('#error excluded', '#error excluded\ncode();'));
    assert.throws(() => referenceErrorPairs(original, modified, modified,
        { ...identity, current_sha256: sha(modified) }, [record]), /unique arm/);
});

test('immutable witnesses survive multiple generations and reject altered ancestry', () => {
    const commit = 'a'.repeat(40);
    const saved = { ...record, current_error: 2, proof: 'verified prior census/source ' + commit + ';' };
    const matched = { ...identity, current_sha256: sha(current) };
    const load = (revision, file) => {
        assert.deepEqual([revision, file], [commit, 'unit.c']);
        return reference;
    };
    const verify = (candidate, records, previous = current, id = matched) =>
        witnessedReferencePairs(original, previous, candidate, id, records, load);

    const [pairs, witnesses] = verify(current, [saved]);
    assert.deepEqual(pairs, expected);
    assert.throws(() => verify(current, [{ ...saved, proof: 'verified prior census/source bad;' }]), /proof/);
    saved.witness = witnesses.get(1);
    const later = bytes('\n' + current);
    const [moved, again] = verify(later, [saved]);
    assert.deepEqual(moved, new Map([[2, [3, 5]]]));
    assert.deepEqual(again.get(2), saved.witness);
    for (const changes of [{ original_start: 2, original_end: 2 }, { current_error: 3 },
        { witness: { ...saved.witness, sha256: '0'.repeat(64) } },
        { witness: { ...saved.witness, error: 2 } }, { witness: { ...saved.witness, commit: 'b'.repeat(40) } }])
        assert.throws(() => verify(later, [{ ...saved, ...changes }]));
    const changed = bytes(current + 'call();\n');
    assert.throws(() => verify(changed, [saved], changed, { ...matched, current_sha256: sha(changed) }), /semantic mismatch/);
    assert.deepEqual(verify(changed, [saved]), [new Map(), new Map()]);
});

test('line matcher preserves repeats, ordered ties, replacement widths and EOF', () => {
    assert.deepEqual(matchingBlocks([...('bac')], [...('abac')]), [[0, 1, 3], [3, 4, 0]]);
    assert.deepEqual(matchingBlocks([...('x y')], [...('y x')]), [[0, 2, 1], [3, 3, 0]]);
    assert.deepEqual(editBlocks(['aa\r\n', 'bb\n', 'cc'], ['aa\n', 'bb\n', 'cc\n']),
        [['replace', 0, 1, 0, 1], ['replace', 2, 3, 2, 3]]);
    assert.deepEqual(editBlocks([], ['x\n']), [['insert', 0, 0, 0, 1]]);
    assert.deepEqual(matchingBlocks(Array(300).fill('repeat'), Array(299).fill('repeat')),
        [[0, 0, 299], [300, 299, 0]]);
});
