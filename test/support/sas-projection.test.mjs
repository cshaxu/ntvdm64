import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import fs from 'node:fs';
import path from 'node:path';
import { test } from 'node:test';
import { cmake } from './cmake.mjs';
import { repo } from './fixture-process.mjs';

test('SAS test slices follow source edits without reconfiguring Ninja', t => {
    const root = fs.mkdtempSync(path.join(repo, 'build', 'sas-slices-'));
    t.after(() => fs.rmSync(root, { recursive: true, force: true }));
    const relative = 'src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c';
    const source = path.join(root, relative);
    fs.mkdirSync(path.dirname(source), { recursive: true });
    const original = fs.readFileSync(path.join(repo, relative), 'latin1');
    const change = text => fs.writeFileSync(source, text, 'latin1');
    change(original);
    const files = ['memory.inc', 'original_bios_width.h', 'guest-memory-coordination.c',
        'guest-memory-coordination-core.c'];
    fs.writeFileSync(path.join(root, 'CMakeLists.txt'), [
        'cmake_minimum_required(VERSION 3.25)',
        'project(slices NONE)',
        'set(NTVDM_REPO "${CMAKE_SOURCE_DIR}")',
        'include("' + repo.replaceAll('\\', '/') + '/tools/build/SourceProjection.cmake")',
        ...files.map(file => 'ntvdm_sas_projection(' + file + ')'),
        'add_custom_target(slices ALL DEPENDS ' + files.join(' ') + ')'
    ].join('\n'));
    const run = (...args) => execFileSync(cmake, args, { cwd: root, encoding: 'utf8', stdio: 'pipe' });
    run('-S', '.', '-B', 'out', '-G', 'Ninja');
    const build = () => run('--build', 'out');
    const output = file => path.join(root, 'out', file);
    const stamp = file => fs.statSync(output(file), { bigint: true }).mtimeNs;
    const graph = stamp('build.ninja');
    build();
    const initial = files.map(stamp);
    assert.match(build(), /no work to do/);
    const unrelated = original + '\n/* unrelated */\n';
    change(unrelated);
    build();
    assert.deepEqual(files.map(stamp), initial);
    assert.equal(fs.readFileSync(output('memory.sha256'), 'utf8').trim(),
        createHash('sha256').update(unrelated, 'latin1').digest('hex'));
    assert.match(build(), /no work to do/);
    const anchor = 'int ccpu_guest_memory_acquire(';
    change(original.replace(anchor, anchor + ' /* selected */'));
    build();
    for (const file of files.slice(2)) assert.match(fs.readFileSync(output(file), 'utf8'), /selected/);
    change(original.replace(anchor, ''));
    assert.throws(build, error => /Missing or ambiguous projection start/.test(error.stdout));
    change('\n' + original);
    fs.unlinkSync(output('original_bios_width.h'));
    build();
    assert.equal(stamp('build.ninja'), graph);
    assert.ok(fs.existsSync(output('original_bios_width.h')));
    const line = original.split(anchor)[0].split('\n').length + 1;
    assert.ok(fs.readFileSync(output(files[2]), 'utf8').includes('#line ' + line + ' '));
});
