import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

export const crtRejections = {
    'lib-win32-test-crt-compat-missing': /LNK2019/,
    'lib-win32-test-crt-compat-duplicate': /LNK2005/
};

export function verifyCrtCompat(wow, inspect) {
    const worker = path.join(path.dirname(wow), 'worker');
    const locator = path.join(wow, 'tests/crt/standalone-object.txt');
    const {result:file} = inspect('standalone', [locator], text => text.trim());
    const object = path.relative(wow, file).split(path.sep).join('/');
    inspect(['crt', fs.statSync(file, {bigint:true}).mtimeNs.toString()], [
        path.join(worker, 'build.ninja'), path.join(wow, 'build.ninja'),
        path.join(worker, 'ntvdm.exe.map'), path.join(wow, 'wow32.dll.map'),
        path.join(wow, 'CMakeFiles/rules.ninja'), path.join(wow, '.ninja_deps'), file
    ], (workerGraph, wowGraph, workerMap, wowMap) => {
        verifyCrtLinks(wow, object, workerGraph, wowGraph, workerMap, wowMap);
    });
}

function verifyCrtLinks(wow, object, workerGraph, wowGraph, workerMap, wowMap) {
    const ninja = mode => execFileSync('ninja', ['-C', wow, '-t', mode, object],
        { encoding: 'utf8', windowsHide: true, timeout: 30000 });
    const compile = ninja('commands'), headers = ninja('deps');
    assert(compile, 'Missing CRT compile command');
    assert.doesNotMatch(compile, /\/FI\s*"?.*?src[/\\]compat[/\\]/i);
    assert.match(headers, /\(VALID\)/);
    assert.doesNotMatch(headers, /src[/\\](?:compat|mvdm-host|non-mvdm)[/\\]/i);
    for (const tree of [workerGraph, wowGraph]) {
        const graph = tree.replaceAll('\\', '/');
        assert.match(graph, /src\/lib-win32\/crt-compat\/crt_compat\.c/i);
        assert.doesNotMatch(graph, /src\/ntvdm-exe\/win32\/crt_compat\.c/i);
        if (tree === workerGraph) assert.match(graph, /build ntvdm\.exe[^\r\n]*lib-crt-compat\.lib/i);
    }
    for (const map of [workerMap, wowMap])
        assert.match(map, /\s_lib_base_process_adjacent\s+[^\r\n]*\slib-base:process\.c\.obj\s*$/m);
    assert.match(workerMap, /^.*\s_sprintf\s+.*lib-crt-compat:crt_compat(?:\.c)?\.obj\s*$/m);
    assert.match(workerMap, /^.*\s_sscanf\s+.*lib-crt-compat:crt_compat(?:\.c)?\.obj\s*$/m);
    assert.match(wowMap, /^.*\s_sprintf\s+.*legacy_stdio_definitions:legacy_stdio_definitions\.obj\s*$/m);
}
