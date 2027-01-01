import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import { guestMedia, testMedia } from './test-media.mjs';
import { moduleClosure, fingerprint, invalidateProof, inputProofKey, loadProof, saveProof } from './proof.mjs';

// Opt in only audited infrastructure self-checks. The tests own their
// fixtures; no live guest, application, real batch or lock is certified.
export const cleanupInputs = ['test.ini', 'tools/build/DeliveryRoot.cmake', 'tools/build/OutputPath.cmake',
    'tools/build/TempPolicy.cmake', 'tools/build/TempPolicy.mjs', 'tools/build/Test.cmake',
    'tools/build/DeliveryRetry.cmake', 'tools/build/DeliveryPackage.cmake', 'tools/build/TestSelection.cmake',
    'tools/build/Clear-BuildOutput.mjs', 'tools/audit/DeliveryEvidence.mjs',
    'tools/audit/DeliveryTiming.mjs', 'test/support/output-path.mjs'];

const extra = new Map([
    ['support/build-environments.test.mjs', ['test/support/build-environment-fixture.cmd',
        'tools/build/msvc.cmd']],
    ['support/delivery-cleanup.test.mjs', cleanupInputs],
    ['support/output-path.test.mjs', ['test/support/output-rejections.cmake', 'tools/audit/SuiteDeadline.mjs',
        'tools/audit/DeliveryTiming.mjs', 'tools/build/TempPolicy.mjs', 'build/.ninja/fixtures-x64/suite-desktop.exe',
        'test/integration/observation/find-guest-copy-users.js', 'assets/DOS.zip','assets/test/host/CARHOST.DLL',
        'assets/test/host/frontend-gui-boundary-test.exe']],
    ['support/sas-projection.test.mjs', ['tools/build/ChildGraph.cmake', 'tools/build/SourceProjection.cmake',
        'tools/build/SasProjection.cmake', 'src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c']],
    ['tools/build/verify-package-stage.mjs', []],
    ['tools/build/verify-publication.mjs', [
        'test/tools/build/verify-delivery-package.cmake', 'tools/build/native/package-manifest.cmake',
        'tools/build/DeliveryPackage.cmake', 'assets/WINNT.zip','build/.ninja/build-tools/ntvdm-stage.exe']]
]);

function volume(root) {
    const {dev} = fs.statSync(root);
    const {type,bsize} = fs.statfsSync(root);
    return {root,dev,type,bsize};
}

function dependencies(view) {
    const {env} = process;
    const paths = [
        'build/.ninja/fixtures-x64/suite-desktop.exe', 'test.ini',
        'tools/build/select-cmake.cmd', 'tools/build/guest-media.json', 'tools/build/TempPolicy.mjs', 'tools/build/TempPolicy.cmake',
        'tools/build/OutputPath.cmake', ...moduleClosure(['test/support/tool-catalog.mjs', import.meta.filename,
            'test/support/fixture-process.mjs'], undefined, view)];
    const environment = Object.fromEntries(Object.keys(env).sort().filter(key =>
        /^(PATH|PATHEXT|SystemRoot|TEMP|TMP|TMPDIR|ComSpec|LIB|LIBPATH|INCLUDE|USERNAME|USERDOMAIN|PROCESSOR_ARCHITECTURE|VCToolsInstallDir|WindowsSdkDir|NODE_.*|VSCMD_.*|NTVDM_(ACTIVE_VS|TEST_COMPILER|TEST_TOOLCHAINS|UNIT_CPU_PROFILE|CMAKE_BIN|VSDEVCMD|HEADLESS_RUN|GATE_LIMIT)|CMAKE_.*|NINJA_.*)$/i.test(key)
    ).map(key => [key,env[key]]));
    return {environment,os:[os.release(),os.version(),os.machine(),os.userInfo().username],
        volumes:[process.cwd(),env.NTVDM_TEMP].map(volume), shared:fingerprint(paths, [], view)};
}

export function infrastructure(products) {
    const runtime = testMedia('WINNT');
    assert(fs.existsSync(path.join(runtime, 'system32/COMMAND.COM')));
    for (const {path:file} of guestMedia.test_files)
        assert(!fs.existsSync(path.join(runtime, file.slice(file.indexOf('/') + 1))), file);
    let shared, release;
    const view = new Map(products);
    try { shared = dependencies(view); }
    catch (error) { console.warn('Unresolved common tool inputs', error.message); }
    function pending(file) {
        const name = path.relative('test',file).replaceAll('\\','/');
        const roots = extra.get(name);
        if (!roots) return {file};
        let key;
        try {
            if (!shared) throw Error('Missing common inputs');
            const inputs = [...roots.filter(p => !p?.endsWith('.mjs')),
                ...moduleClosure([file, ...roots.filter(p => p?.endsWith('.mjs'))], undefined, view)];
            if (name === 'support/delivery-cleanup.test.mjs')
                inputs.push(path.join(runtime,'product-system32-manifest.json'));
            const details = {...shared};
            if (name === 'tools/build/verify-package-stage.mjs' || name === 'tools/build/verify-publication.mjs')
                details.release = release ??= fingerprint(['assets/release'], [], view);
            key = inputProofKey('infrastructure/' + name, details, inputs, view);
        } catch (error) {
            invalidateProof('infrastructure/' + name);
            console.warn('Unresolved infrastructure inputs',name,error.message);
            return {file};
        }
        const result = loadProof(key);
        if (result?.name === name && Number.isSafeInteger(result.checks) && result.checks > 0) {
            console.log('REUSE', name, result.checks);
            return;
        }
        invalidateProof('infrastructure/' + name);
        return {file, name, key, inputs: roots.length};
    }
    return pending;
}

export async function certify(work, execute) {
    const counts = await execute(work.map(row => row.file));
    for (const {file, name, key} of work) {
        const checks = counts[file];
        assert(Number.isSafeInteger(checks) && checks > 0, 'Incomplete tool contract: ' + file);
        if (key) saveProof(key, {name, checks});
        console.log('EXECUTE', name ?? file, checks);
    }
}
