import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { repo } from '../fixture-process.mjs';

export function ctestPlan({ tests, backtraceGraph: { files, nodes } }, includesOwner) {
    const seen = new Set(), owners = new Map(), registrations = new Map();
    const selected = [];
    for (const test of tests) {
        const { name, backtrace } = test;
        assert(typeof name === 'string' && name && !/[\r\n]/.test(name) && !seen.has(name),
            'Invalid or duplicate CTest registration: ' + name);
        seen.add(name);
        // Both upstream corpora register via test/lib/support/register.cmake.
        // Recover the owning CMakeLists instead of charging KVM cases to Lib.
        let node = nodes[backtrace];
        while (node.parent !== undefined && /[\\/]test[\\/]lib[\\/]support[\\/]register\.cmake$/.test(files[node.file]))
            node = nodes[node.parent];
        const source = files[node.file];
        if (!owners.has(source)) {
            const [root, owner] = path.relative(repo, source).split(path.sep);
            assert(root === 'test' && owner && fs.existsSync(path.join(repo, 'src', owner)),
                'CTest case without a production component: ' + name);
            owners.set(source, includesOwner(owner) ? owner : null);
        }
        const owner = owners.get(source);
        if (!owner) continue;
        assert(test.command?.length, 'Missing CTest command: ' + name);
        registrations.set(name, owner);
        selected.push(test);
    }
    assert(selected.length, 'No CTest registrations selected');
    return { tests: selected, registrations };
}

// Match the JUnit dialect written by the pinned CTest. Case order varies with -j.
export function reconcileCTest(xml, architecture, registrations) {
    const suite = /^\s*(?:<\?xml[^>]*>\s*)?<testsuite\s[^>]*\btests="(\d+)"[^>]*>([\s\S]*)<\/testsuite>\s*$/.exec(xml);
    assert(suite && Number(suite[1]) === registrations.size, 'Invalid CTest suite or count');
    const pending = new Map(registrations);
    const cases = [];
    const pattern = /\s*<testcase name="([^"]+)"[^>]* time="(\d+(?:\.\d+)?(?:e[+-]?\d+)?)" status="([^"]+)">([\s\S]*?)<\/testcase>/gy;
    let offset = 0;
    for (const match of suite[2].matchAll(pattern)) {
        const [, name, seconds, status, body] = match;
        const component = pending.get(name);
        assert(component, 'Unexpected or duplicate CTest case: ' + name);
        assert(!/<testcase\b/.test(body), 'Malformed CTest case: ' + name);
        pending.delete(name);
        offset = match.index + match[0].length;
        const elapsedMs = Math.round(Number(seconds) * 1000);
        assert(Number.isSafeInteger(elapsedMs), 'Invalid CTest time: ' + name);
        cases.push({ architecture, component, name, elapsedMs,
            passed: status === 'run' && !/<(?:failure|error|skipped)\b/.test(body) });
    }
    assert(!pending.size && !suite[2].slice(offset).trim(), 'Incomplete or malformed CTest timing receipt');
    if (cases.every(row => row.passed)) {
        const header = xml.slice(xml.indexOf('<testsuite'), xml.indexOf('>', xml.indexOf('<testsuite')));
        assert(!/\b(?:failures|errors|disabled|skipped)="(?!0")/.test(header), 'Contradictory CTest counts');
    }
    return cases;
}
