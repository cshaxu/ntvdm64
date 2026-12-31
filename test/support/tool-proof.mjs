import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import { verifiedSupervisor } from '../../tools/build/headless-run.mjs';
import { guestMedia, testMedia } from './test-media.mjs';
import { cmake, ctest } from './cmake.mjs';
import { moduleClosure, toolIdentity, fingerprint, invalidateProof, ninja, inputProofKey, loadProof, saveProof } from './proof.mjs';

// Opt in only audited infrastructure self-checks. The tests own their
// fixtures; no live guest, application, real batch or lock is certified.
export const cleanupInputs = ['test.ini', 'tools/build/DeliveryRoot.cmake', 'tools/build/OutputPath.cmake',
    'tools/build/TempPolicy.cmake', 'tools/build/TempPolicy.mjs', 'tools/build/Test.cmake',
    'tools/build/DeliveryRetry.cmake', 'tools/build/DeliveryPackage.cmake', 'tools/build/TestSelection.cmake',
    'tools/build/Clear-BuildOutput.mjs', 'tools/audit/DeliveryEvidence.mjs',
    'tools/audit/DeliveryTiming.mjs'];

const sys = name => path.join(process.env.SystemRoot, 'System32', name);
const installed = new Set([ctest, ninja, sys('cscript.exe'), sys('wbem/wbemprox.dll'), sys('attrib.exe')]);
const extra = new Map([
    ['support/build-environments.test.mjs', [ctest, 'test/support/build-environment-fixture.cmd',
        'tools/build/msvc.cmd']],
    ['support/delivery-cleanup.test.mjs', cleanupInputs],
    ['support/output-path.test.mjs', ['test/support/output-rejections.cmake',
        'test/integration/observation/find-guest-copy-users.js', 'assets/DOS.zip','assets/test/host/CARHOST.DLL',
        'assets/test/host/frontend-gui-boundary-test.exe', sys('cscript.exe'), sys('wbem/wbemprox.dll')]],
    ['support/sas-projection.test.mjs', [ninja, 'tools/build/SourceProjection.cmake',
        'tools/build/SasProjection.cmake', 'src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c']],
    ['tools/build/verify-headless-run.mjs', ['tools/build/headless-run.mjs']],
    ['tools/build/verify-package-stage.mjs', [sys('attrib.exe')]],
    ['tools/build/verify-publication.mjs', [
        'test/tools/build/verify-delivery-package.cmake', 'tools/build/native/package-manifest.cmake',
        'tools/build/DeliveryPackage.cmake', 'assets/WINNT.zip','build/.ninja/build-tools/ntvdm-stage.exe']]
]);

function volume(root) {
    const {dev} = fs.statSync(root);
    const {type,bsize} = fs.statfsSync(root);
    return {root,dev,type,bsize};
}

function dependencies() {
    const view = new Map();
    const {env} = process;
    const tools = [cmake, env.ComSpec, sys('robocopy.exe')].map(toolIdentity);
    const paths = [
        'build/.ninja/fixtures-x64/suite-desktop.exe', 'test.ini',
        'tools/build/select-cmake.cmd', 'tools/build/guest-media.json', 'tools/build/TempPolicy.mjs', 'tools/build/TempPolicy.cmake',
        'tools/build/OutputPath.cmake', ...moduleClosure(['test/support/tool-catalog.mjs', import.meta.filename,
            'test/support/fixture-process.mjs'], undefined, view)];
    const environment = Object.fromEntries(Object.keys(env).sort().filter(key =>
        /^(PATH|PATHEXT|SystemRoot|TEMP|TMP|TMPDIR|ComSpec|LIB|LIBPATH|INCLUDE|USERNAME|USERDOMAIN|PROCESSOR_ARCHITECTURE|VCToolsInstallDir|WindowsSdkDir|NODE_.*|VSCMD_.*|NTVDM_(ACTIVE_VS|TEST_COMPILER|TEST_TOOLCHAINS|UNIT_CPU_PROFILE|CMAKE_BIN|VSDEVCMD|HEADLESS_RUN|GATE_LIMIT)|CMAKE_.*|NINJA_.*)$/i.test(key)
    ).map(key => [key,env[key]]));
    return {environment,os:[os.release(),os.version(),os.machine(),os.userInfo().username],
        volumes:[process.cwd(),env.NTVDM_TEMP].map(volume), tools, shared:fingerprint(paths, [], view)};
}

export function infrastructure(products) {
    const runtime = testMedia('WINNT');
    assert(fs.existsSync(path.join(runtime, 'system32/COMMAND.COM')));
    for (const {path:file} of guestMedia.test_files)
        assert(!fs.existsSync(path.join(runtime, file.slice(file.indexOf('/') + 1))), file);
    let shared, release;
    try { shared = dependencies(); }
    catch (error) { console.warn('Unresolved common tool inputs', error.message); }
    function pending(file, view) {
        const name = path.relative('test',file).replaceAll('\\','/');
        if (!extra.has(name)) return {file};
        let key;
        try {
            if (!shared) throw Error('Missing common inputs');
            const tools = [], roots = [];
            for (const p of extra.get(name)) {
                if (installed.has(p))
                    tools.push(toolIdentity(p));
                else roots.push(p);
            }
            const inputs = [...roots.filter(p => !p?.endsWith('.mjs')),
                ...moduleClosure([file, ...roots.filter(p => p?.endsWith('.mjs'))], undefined, view)];
            if (name === 'support/delivery-cleanup.test.mjs')
                inputs.push(path.join(runtime,'product-system32-manifest.json'));
            const details = {...shared, installed:tools};
            if (name === 'tools/build/verify-headless-run.mjs') details.supervisor = verifiedSupervisor();
            if (name === 'tools/build/verify-package-stage.mjs' || name === 'tools/build/verify-publication.mjs')
                details.release = release ??= fingerprint(['assets/release'], [], new Map(products));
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
        return {file, name, key};
    }
    return async (files, execute) => {
        const view = new Map();
        const work = files.map(file => pending(file, view)).filter(Boolean);
        if (!work.length) return;
        const counts = await execute(work.map(row => row.file));
        for (const {file, name, key} of work) {
            const checks = counts[file];
            assert(Number.isSafeInteger(checks) && checks > 0, 'Incomplete tool contract: ' + file);
            if (key) saveProof(key, {name, checks});
            console.log('EXECUTE', name ?? file, checks);
        }
    };
}
