import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

export function verifyCrtCompat(wow, graphInput) {
    const worker = path.join(path.dirname(wow), 'worker');
    const read = file => fs.readFileSync(file, 'utf8');
    const native = path.join(wow, 'tests/crt');
    const object = path.relative(wow, read(path.join(native, 'standalone-object.txt')).trim()).split(path.sep).join('/');
    const ninja = mode => execFileSync('ninja', ['-C', wow, '-t', mode, object],
        { encoding: 'utf8', windowsHide: true, timeout: 30000 });
    const compile = ninja('commands'), headers = ninja('deps');
    assert(compile, 'Missing CRT compile command');
    assert.doesNotMatch(compile, /\/FI\s*"?.*?src[/\\]compat[/\\]/i);
    assert.match(headers, /\(VALID\)/);
    assert.doesNotMatch(headers, /src[/\\](?:compat|mvdm-host|non-mvdm)[/\\]/i);
    for (const tree of [worker, wow]) {
        const graph = graphInput(path.join(tree, 'build.ninja')).source.replaceAll('\\', '/');
        assert.match(graph, /src\/lib-win32\/crt-compat\/crt_compat\.c/i);
        assert.doesNotMatch(graph, /src\/ntvdm-exe\/win32\/crt_compat\.c/i);
        if (tree === worker) assert.match(graph, /build ntvdm\.exe[^\r\n]*lib-crt-compat\.lib/i);
    }
    const workerMap = read(path.join(worker, 'ntvdm.exe.map'));
    const wowMap = read(path.join(wow, 'wow32.dll.map'));
    for (const map of [workerMap, wowMap])
        assert.match(map, /\s_lib_base_process_adjacent\s+[^\r\n]*\slib-base:process\.c\.obj\s*$/m);
    assert.match(workerMap, /^.*\s_sprintf\s+.*lib-crt-compat:crt_compat(?:\.c)?\.obj\s*$/m);
    assert.match(workerMap, /^.*\s_sscanf\s+.*lib-crt-compat:crt_compat(?:\.c)?\.obj\s*$/m);
    assert.match(wowMap, /^.*\s_sprintf\s+.*legacy_stdio_definitions:legacy_stdio_definitions\.obj\s*$/m);
    return {
        'lib-win32-test-crt-compat-missing': /LNK2019/,
        'lib-win32-test-crt-compat-duplicate': /LNK2005/
    };
}
