import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

export function toolCatalog(root, group) {
    const dir = path.join(root, 'test', group);
    const suffix = group === 'support' ? '.test.mjs' : '.mjs';
    const catalog = fs.readdirSync(dir, {recursive: true}).filter(name => name.endsWith(suffix))
        .sort().map(name => path.join(dir, name));
    const physical = [], units = [];
    for (const file of catalog) {
        const build = group === 'tools' && path.dirname(file) === path.join(dir, 'build');
        if (!build && group === 'tools') { units.push(file); continue; }
        const marker = fs.readFileSync(file, 'utf8').split(/\r?\n/, 1)[0];
        if (build || marker.startsWith('// @tool-integration'))
            physical.push({ file, shared: marker === '// @tool-integration shared' });
        else units.push(file);
    }
    assert(physical.length, 'Empty tool catalog: ' + group);
    return {physical, units};
}

// CMake and the DOS launcher cannot share inheritable pipes. Run independent
// process-neutral fixtures serially in one child, never on a coordinator thread.
async function execute(files) {
    assert(process.env.NTVDM_SUITE_DESKTOP);
    const { runOwned } = await import('./fixture-process.mjs');
    let result;
    const {exit,pid,stdout,stderr} = await runOwned(process.execPath, [import.meta.filename, ...files], {
        env: { ...process.env, NTVDM_TEST_TIER: 'L1' }, timeout: 300000, onMessage: value => { result = value; }
    });
    if (stdout) process.stdout.write(stdout);
    if (stderr) process.stderr.write(stderr);
    assert(exit === 0 && result?.pid === pid && pid !== process.pid, 'Tool child failed: ' + files);
    assert.deepEqual(Object.keys(result.checks).sort(), [...files].sort());
    return result.checks;
}

if (import.meta.main) {
    assert(process.env.NTVDM_SUITE_DESKTOP && process.send && process.argv.length > 2);
    const files = process.argv.splice(2);
    const { run } = await import('node:test');
    const checks = {};
    for await (const {type, data} of run({files, isolation:'none', concurrency:1})) {
        if (type === 'test:fail') throw data.details.error;
        if (type !== 'test:pass') continue;
        const file = path.resolve(data.file);
        assert(files.includes(file) && !data.skip && !data.todo, data.name);
        if (process.env.NTVDM_TRACE_ENTRY) console.log('check', data.name, Math.round(data.details.duration_ms));
        checks[file] = (checks[file] ?? 0) + 1;
    }
    process.send({checks, pid:process.pid});
}

export async function checkTools(lease, join, products) {
    const { infrastructure, certify } = await import('./tool-proof.mjs');
    const batches = new Map();
    await lease(async () => {
        const pending = infrastructure(products);
        for (const group of ['support','tools']) for (const {file, shared} of toolCatalog(process.cwd(), group).physical) {
            const input = pending(file);
            if (!input) continue;
            const key = shared ? 'shared' : file;
            if (!batches.has(key)) batches.set(key, []);
            batches.get(key).push(input);
        }
    }, 'tool-inputs');
    // Admit pending batches with more fixture inputs first. No additional reads.
    const count = work => work.reduce((n, item) => n + (item.inputs ?? 0), 0);
    const ready = [...batches.values()].sort((a,b) => count(b) - count(a));
    await join(ready.map(work =>
        lease(() => certify(work, execute), work.map(({file}) => path.basename(file)).join('+'))));
}
