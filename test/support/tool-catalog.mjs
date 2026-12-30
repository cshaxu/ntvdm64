import { Worker, workerData, parentPort } from 'node:worker_threads';
import { once } from 'node:events';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

export function toolCatalog(root, group) {
    const dir = path.join(root, 'test', group);
    const suffix = group === 'support' ? '.test.mjs' : '.mjs';
    const catalog = fs.readdirSync(dir, {recursive: true}).filter(name => name.endsWith(suffix))
        .sort().map(name => path.join(dir, name));
    const physical = catalog.filter(file => group === 'tools'
        ? path.dirname(file) === path.join(dir, 'build')
        : fs.readFileSync(file, 'utf8').startsWith('// @tool-integration'));
    assert(physical.length, 'Empty tool catalog: ' + group);
    return {physical, units: catalog.filter(file => !physical.includes(file))};
}

// Tool contracts use private Node globals but no runtime instance or GUI.
// The suite job and isolated desktop already contain their real child processes.
async function execute(file) {
    assert(process.env.NTVDM_SUITE_DESKTOP);
    const worker = new Worker(import.meta.filename, {
        workerData: { contract: file }, execArgv: []
    });
    let result;
    worker.once('message', value => { result = value; });
    const timeout = setTimeout(() => worker.terminate(), 300000);
    try {
        const [exit] = await once(worker, 'exit');
        assert(exit === 0 && result?.checks > 0, 'Incomplete tool contract: ' + file);
        if (process.env.NTVDM_TRACE_ENTRY) console.log('catalog', path.basename(file), 'ms', result.executionMs);
        return result;
    } finally {
        clearTimeout(timeout);
    }
}

if (workerData?.contract) {
    const { run } = await import('node:test');
    const start = performance.now();
    let checks = 0;
    for await (const {type, data} of run({files:[workerData.contract], isolation:'none'})) {
        if (type === 'test:fail') throw data.details.error;
        if (type !== 'test:pass') continue;
        assert.equal(path.resolve(data.file), workerData.contract);
        assert(!data.skip && !data.todo, data.name);
        if (process.env.NTVDM_TRACE_ENTRY) console.log('check', data.name, Math.round(data.details.duration_ms));
        ++checks;
    }
    parentPort.postMessage({checks, executionMs:Math.round(performance.now() - start)});
}

export async function checkTools(lease, priority, join) {
    const { infrastructure } = await import('./tool-proof.mjs');
    const certify = infrastructure();
    const tasks = ['support','tools'].flatMap(group =>
        toolCatalog(process.cwd(), group).physical.map(file => {
            const name = path.basename(file);
            const kind = /^\/\/ @tool-integration (\w+)/.exec(fs.readFileSync(file, 'utf8'))?.[1];
            return lease(() => certify(file, () => execute(file)), name, 1, null, priority[kind] ?? 0);
        }));
    await join(tasks);
}
