import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

const normalize = name => name.replaceAll('\\', '/').replaceAll('$:', ':');
const sourcePath = /\.(?:c|cpp|cxx|asm)$/i;
const words = value => value.trim().split(/\s+/).filter(Boolean);

export function readGraph(root) {
    const graph = new Map();
    for (const line of fs.readFileSync(path.join(root, 'build.ninja'), 'utf8').split(/\r?\n/)) {
        const match = /^build (.+?):\s+(\S+)(?:\s+(.*))?$/.exec(line);
        if (!match) continue;
        const [, outputs, rule, dependencies = ''] = match;
        const explicit = dependencies.split(/\s+\|\|?\s+/)[0];
        const implicit = /\s\|\s+(.*?)(?:\s+\|\|\s|$)/.exec(dependencies);
        const inputs = words(explicit);
        if (rule === 'CUSTOM_COMMAND' && implicit) {
            inputs.push(...words(implicit[1]).filter(item => /\.(?:obj|lib)$/i.test(item)));
        }
        const primary = words(outputs.split(/\s+\|\s+/)[0]).map(normalize);
        const image = primary.some(item => /\.(?:exe|dll)$/i.test(item));
        const normalizedInputs = inputs.map(normalize);
        for (const output of primary) {
            // A co-produced import library is not the image's implementation.
            // Ninja can name a phony diagnostic alias and a linked image
            // differently by case, even on a case-insensitive volume.
            graph.set(output, image && /\.lib$/i.test(output) ? [] : normalizedInputs);
        }
    }
    return graph;
}

export function graphNodes(graph, target, stopAtSource = false) {
    assert(graph.has(target), 'Missing graph target: ' + target);
    const pending = [target];
    const seen = new Set();
    while (pending.length) {
        const node = pending.pop();
        if (seen.has(node)) continue;
        seen.add(node);
        if (!stopAtSource || !sourcePath.test(node)) pending.push(...(graph.get(node) ?? []));
    }
    return [...seen];
}

export function graphSources(graph, target) {
    const sources = graphNodes(graph, target, true).filter(node => sourcePath.test(node));
    assert(sources.length, 'No source providers reached: ' + target);
    return sources.sort();
}

export function compilerDependencies(root, graph, product, source) {
    const suffix = '/' + source.toLowerCase();
    const objects = graphNodes(graph, product).filter(node => /\.obj$/i.test(node) &&
        graph.get(node)?.some(input => input.toLowerCase().endsWith(suffix)));
    assert.equal(objects.length, 1, 'Expected one production compiler for ' + source);
    const result = spawnSync('ninja', ['-C', root, '-t', 'deps', objects[0]], { encoding: 'utf8', windowsHide: true });
    if (result.error) throw result.error;
    assert(result.status === 0 && /#deps \d+.*\(VALID\)/.test(result.stdout),
        'Missing compiler dependency data for ' + objects[0]);
    return normalize(result.stdout);
}

export function buildRoots(required, optional = []) {
    const args = process.argv.slice(2);
    const roots = {};
    for (let index = 0; index < args.length; index += 2) {
        const key = [...required, ...optional].find(name => '-' + name.toLowerCase() === args[index].toLowerCase());
        assert(key && args[index + 1] && !roots[key], 'Invalid argument: ' + args[index]);
        roots[key] = path.resolve(args[index + 1]);
    }
    for (const name of required) assert(roots[name], 'Required argument: -' + name);
    return roots;
}
