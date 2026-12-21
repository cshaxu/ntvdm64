import { createHash } from 'node:crypto';

export const sha = bytes => createHash('sha256').update(bytes).digest('hex');
export const lines = bytes => bytes.toString('latin1').match(/[^\n]*\n|[^\n]+$/g) ?? [];
export const isError = line => /^[\t\n\v\f\r ]*#[\t\n\v\f\r ]*error\b/.test(line);
export const isLine = line => /^[\t\n\v\f\r ]*#[\t\n\v\f\r ]*line\b/.test(line);
const whitespace = /[\t\n\v\f\r ]/g;
export const blank = line => line.replace(whitespace, '') === '';
export const guard = line => line.replace(/\/\*.*?\*\/|\/\/.*/g, '').replace(whitespace, '');

const guardAliases = new Map([
    ['#ifdefined(_X86_)&&!defined(CCPU)', '#ifdef_X86_'],
    ['#ifdefined(MONITOR)&&!defined(CPU_40_STYLE)', '#ifdefMONITOR'],
    ['#if!defined(i386)&&!defined(WOW_X86_GENERIC_CALL)', '#ifndefi386']
]);
export function pairedGuard(line) {
    // Alias equivalence pairs branches only. The raw guard change still counts.
    const name = guard(line);
    return (guardAliases.get(name) ?? name).replaceAll('&&!defined(MVDM_STANDALONE_SAS_VIDEO)', '');
}

export function arms(bytes) {
    const source = lines(bytes);
    const stack = [], counts = new Map(), branches = new Map();
    for (const [index, line] of source.entries()) {
        const directive = line.match(/^[\t\n\v\f\r ]*#[\t\n\v\f\r ]*(ifdef|ifndef|if|elif|else|endif)\b(.*)/);
        if (!directive) continue;
        const [, op, tail] = directive;
        const token = op + tail.replace(/\/\*.*?\*\//g, '').replace(whitespace, '');
        const identity = JSON.stringify([...stack.map(frame => frame.key), token]);
        if (op === 'if' || op === 'ifdef' || op === 'ifndef') {
            const occurrence = counts.get(identity) ?? 0;
            counts.set(identity, occurrence + 1);
            stack.push({ key: [token, occurrence, 0], start: index });
        } else if (stack.length) {
            const frame = stack.at(-1);
            branches.set(JSON.stringify(stack.map(item => item.key)), [frame.start, index]);
            if (op === 'endif') stack.pop();
            else {
                ++frame.key[2];
                frame.start = index;
            }
        }
    }
    return [source, branches];
}

export function logicalLines(source) {
    let lineNumber = 1;
    return source.map(line => {
        const result = lineNumber;
        const marker = line.match(/^[\t\n\v\f\r ]*#[\t\n\v\f\r ]*line[\t\n\v\f\r ]+(\d+)/);
        lineNumber = marker ? Number(marker[1]) : lineNumber + 1;
        return result;
    });
}

export function branchBody(source, start, end) {
    const body = [];
    for (let index = start + 1; index < end; ++index) {
        if (!blank(source[index]) && !isLine(source[index])) body.push(index);
    }
    return body;
}

export function guardAnchors(source, branches, current, start, end, error, logical) {
    return [...branches.values()].filter(([a, b]) => pairedGuard(source[a]) === pairedGuard(current[start]) &&
        (a + 1 === logical[start] || b + 1 === logical[end] || a + 2 === logical[error]));
}

// A skipped #line can give two sibling #else directives the same apparent
// anchor. Prefer the enclosing identity when its annotated guard agrees.
export function preferAncestry(source, current, start, pair, anchor) {
    return pair && current[start] === source[pair[0]] && current[start] !== source[anchor[0]];
}

function verifyIdentity(original, reference, identity) {
    if (sha(original) !== identity.original_sha256 || sha(reference) !== identity.current_sha256)
        throw Error('Reference original/source hash mismatch: ' + identity.path);
}

function retained(bytes) {
    return lines(bytes).map((value, index) => [index, value]).filter(([, value]) =>
        !blank(value) && !/^[ \t]*#[ \t]*line[ \t]+[0-9]+[ \t]*(?:\r?\n)?$/.test(value));
}
const equivalent = (left, right) => left.length === right.length && left.every(([, value], i) => value === right[i][1]);
const samePair = (first, second) => first && second && first[0] === second[0] && first[1] === second[1];

function containingError(source, branches, error) {
    const matches = [...branches].filter(([, [start, end]]) =>
        start < error && error < end && branchBody(source, start, end).every(line => line === error));
    if (matches.length !== 1) throw Error('Reference #error body has no unique arm');
    return matches[0];
}

function insertExclusion(result, error, pair) {
    if (result.has(error)) throw Error('Duplicate reference exclusion');
    result.set(error, pair);
}

export function referenceErrorPairs(original, reference, current, identity, records) {
    verifyIdentity(original, reference, identity);
    const before = retained(reference), after = retained(current);
    if (!equivalent(before, after)) return new Map();
    const positions = new Map(before.map(([index], i) => [index, after[i][0]]));
    const [originalText, originalArms] = arms(original);
    const [referenceText, referenceArms] = arms(reference);
    const [currentText, currentArms] = arms(current);
    const logical = logicalLines(referenceText);
    const result = new Map();
    for (const record of records) {
        const error = record.current_error - 1;
        if (!positions.has(error) || !isError(referenceText[error]))
            throw Error('Reference does not identify a retained #error');
        const moved = positions.get(error);
        const pair = [record.original_start - 2, record.original_end];
        if (![...originalArms.values()].some(arm => samePair(arm, pair)) ||
            originalText.slice(pair[0] + 1, pair[1]).some(isError))
            throw Error('Reference is not an excludable original arm');
        const [key, [start, end]] = containingError(referenceText, referenceArms, error);
        const [, [currentStart]] = containingError(currentText, currentArms, moved);
        const sourceGuard = pairedGuard(originalText[pair[0]]);
        if (pairedGuard(referenceText[start]) !== sourceGuard || pairedGuard(currentText[currentStart]) !== sourceGuard)
            throw Error('Reference conditional guard mismatch');

        let proven = originalArms.get(key);
        const anchors = guardAnchors(originalText, originalArms, referenceText, start, end, error, logical);
        if (anchors.length === 1) proven = anchors[0];
        else if ([...originalArms.values()].filter(([a]) => pairedGuard(originalText[a]) === sourceGuard).length !== 1)
            throw Error('Reference source cannot disambiguate repeated original guard');
        if (!samePair(proven, pair)) throw Error('Reference record disagrees with its source proof');
        insertExclusion(result, moved, pair);
    }
    return result;
}

export function changedReferencePairs(original, reference, current, identity, records) {
    verifyIdentity(original, reference, identity);
    return reference.equals(current) ? new Map() : referenceErrorPairs(original, reference, current, identity, records);
}

export function witnessedReferencePairs(original, reference, current, identity, records, load) {
    verifyIdentity(original, reference, identity);
    const plain = [], pairs = new Map(), witnesses = new Map(), revisions = new Map();
    const referencePositions = retained(reference);
    for (const record of records) {
        const proof = record.proof ?? '';
        const legacy = proof.match(/verified prior census\/source ([0-9a-f]{40});/);
        const witness = record.witness;
        if (!witness && !legacy) {
            if (proof.includes('verified prior census/source ')) throw Error('Invalid immutable witness proof');
            plain.push(record);
            continue;
        }
        const commit = witness ? witness.commit : legacy[1];
        if (!/^[0-9a-f]{40}$/.test(commit)) throw Error('Invalid immutable witness commit');
        if (!revisions.has(commit)) {
            const source = load(commit, identity.path);
            const positions = retained(source);
            if (!equivalent(positions, referencePositions)) throw Error('Witness/reference semantic mismatch');
            revisions.set(commit, { source, positions, sha256: sha(source),
                index: new Map(referencePositions.map(([key], i) => [key, positions[i][0]])), records: [] });
        }
        const group = revisions.get(commit);
        if (witness && (witness.sha256 !== group.sha256 || witness.original_sha256 !== identity.original_sha256))
            throw Error('Immutable witness hash mismatch');
        const error = group.index.get(record.current_error - 1);
        if (error === undefined || (witness && witness.error !== error + 1)) throw Error('Witness error position mismatch');
        group.records.push({ ...record, current_error: error + 1 });
    }

    for (const [commit, group] of revisions) {
        const sourceIdentity = { ...identity, current_sha256: group.sha256 };
        referenceErrorPairs(original, group.source, reference, sourceIdentity, group.records);
        const inherited = referenceErrorPairs(original, group.source, current, sourceIdentity, group.records);
        if (!inherited.size) continue;
        const reverse = new Map(retained(current).map(([key], index) => [key, group.positions[index][0]]));
        for (const [error, pair] of inherited) {
            insertExclusion(pairs, error, pair);
            witnesses.set(error, { commit, sha256: group.sha256, original_sha256: identity.original_sha256,
                error: reverse.get(error) + 1 });
        }
    }
    for (const [error, pair] of changedReferencePairs(original, reference, current, identity, plain))
        insertExclusion(pairs, error, pair);
    return [pairs, witnesses];
}
