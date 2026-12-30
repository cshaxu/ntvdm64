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

// Only this process starts the suite's Node children. A contract's CMake
// pipes must never be inherited by concurrent DOS launches on another thread.
async function execute(file) {
    assert(process.env.NTVDM_SUITE_DESKTOP);
    const { runOwned } = await import('./fixture-process.mjs');
    let result;
    const {exit,pid,stdout,stderr} = await runOwned(process.execPath, [import.meta.filename, file], {
        env: { ...process.env }, timeout: 300000, onMessage: value => { result = value; }
    });
    if (stdout) process.stdout.write(stdout);
    if (stderr) process.stderr.write(stderr);
    assert(exit === 0 && result?.checks > 0, 'Incomplete tool contract: ' + file);
    assert(pid !== process.pid && result.pid === pid, 'Expected a dedicated tool process: ' + file);
    return result;
}

if (import.meta.main) {
    assert(process.env.NTVDM_SUITE_DESKTOP && process.send && process.argv.length === 3);
    const contract = process.argv.pop();
    const { run } = await import('node:test');
    const start = performance.now();
    let checks = 0;
    for await (const {type, data} of run({files:[contract], isolation:'none'})) {
        if (type === 'test:fail') throw data.details.error;
        if (type !== 'test:pass') continue;
        assert.equal(path.resolve(data.file), contract);
        assert(!data.skip && !data.todo, data.name);
        if (process.env.NTVDM_TRACE_ENTRY) console.log('check', data.name, Math.round(data.details.duration_ms));
        ++checks;
    }
    if (process.env.NTVDM_TRACE_ENTRY) console.log('catalog', path.basename(contract), 'ms', Math.round(performance.now() - start));
    process.send({checks, pid:process.pid});
}

export async function checkTools(lease, priority, join) {
    const { infrastructure } = await import('./tool-proof.mjs');
    let certify;
    await lease(async () => { certify = await infrastructure(); }, 'tool-inputs', 1, null, priority.pair);
    const tasks = ['support','tools'].flatMap(group =>
        toolCatalog(process.cwd(), group).physical.map(file => {
            const name = path.basename(file);
            const kind = /^\/\/ @tool-integration (\w+)/.exec(fs.readFileSync(file, 'utf8'))?.[1];
            return lease(() => certify(file, () => execute(file)), name, 1, null, priority[kind] ?? 0);
        }));
    await join(tasks);
}
