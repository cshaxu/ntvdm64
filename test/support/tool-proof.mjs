import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import { guestMedia, testMedia } from './test-media.mjs';
import { cmake, ctest } from './cmake.mjs';
import { fingerprint, invalidateProof, ninja, backgroundFingerprint, inputProofKey, loadProof, saveProof } from './unit/proof.mjs';

// Opt in only audited infrastructure self-checks. The tests own their
// fixtures; no live guest, application, real batch or lock is certified.
const sys = name => path.join(process.env.SystemRoot, 'System32', name);
const peers = ['src/addon/test/host/inputs.mjs', 'src/addon/test/host/message-inputs.mjs'];
const extra = new Map([
    ['support/build-environments.test.mjs', [ctest]],
    ['support/delivery-cleanup.test.mjs', []],
    ['support/output-path.test.mjs', [...peers, 'assets/DOS.zip','assets/test/host/CARHOST.DLL',
        'assets/test/host/frontend-gui-boundary-test.exe', sys('cscript.exe'), sys('wbem/wbemprox.dll')]],
    ['support/sas-projection.test.mjs', [ninja,'src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c']],
    ['tools/build/verify-headless-run.mjs', [process.env.NTVDM_HEADLESS_RUN ||
        'assets/toolchains/headless-run/v2.0.0/headless-run.exe']],
    ['tools/build/verify-package-stage.mjs', [...peers, sys('attrib.exe')]],
    ['tools/build/verify-publication.mjs', ['assets/WINNT.zip','build/.ninja/build-tools/ntvdm-stage.exe']]
]);

function volume(root) {
    const {dev} = fs.statSync(root);
    const {type,bsize} = fs.statfsSync(root);
    return {root,dev,type,bsize};
}

async function dependencies() {
    const {env} = process;
    const paths = [process.execPath, cmake, env.ComSpec, sys('robocopy.exe'),
        'build/.ninja/fixtures-x64/suite-desktop.exe', 'test.ini', 'CMakeLists.txt',
        'tools/test.cmd','tools/build','tools/audit','test/support','test/tools/build',
        'test/integration/dos/register.mjs','test/integration/observation',
        'test/integration/setup','test/integration/prepare-guest-probe-copy.mjs',
        'test/environment-requirements.json'];
    const environment = Object.fromEntries(Object.keys(env).sort().filter(key =>
        /^(PATH|PATHEXT|SystemRoot|TEMP|TMP|TMPDIR|ComSpec|LIB|LIBPATH|INCLUDE|USERNAME|USERDOMAIN|PROCESSOR_ARCHITECTURE|VCToolsInstallDir|WindowsSdkDir|NODE_.*|VSCMD_.*|NTVDM_(ACTIVE_VS|TEST_COMPILER|TEST_TOOLCHAINS|UNIT_CPU_PROFILE|CMAKE_BIN|VSDEVCMD|HEADLESS_RUN|GATE_LIMIT)|CMAKE_.*|NINJA_.*)$/i.test(key)
    ).map(key => [key,env[key]]));
    return {environment,os:[os.release(),os.version(),os.machine(),os.userInfo().username],
        volumes:[process.cwd(),env.NTVDM_TEMP].map(volume), shared:await backgroundFingerprint(paths,[])};
}

export async function infrastructure() {
    const runtime = testMedia('WINNT');
    assert(fs.existsSync(path.join(runtime, 'system32/COMMAND.COM')));
    for (const {path:file} of guestMedia.test_files)
        assert(!fs.existsSync(path.join(runtime, file.slice(file.indexOf('/') + 1))), file);
    let shared, release;
    try { shared = await dependencies(); }
    catch (error) { console.warn('Unresolved common tool inputs', error.message); }
    return async (file, execute) => {
        const name = path.relative('test',file).replaceAll('\\','/');
        if (!extra.has(name)) return execute();
        let key;
        try {
            if (!shared) throw Error('Missing common inputs');
            const inputs = [...extra.get(name),file];
            if (name === 'support/delivery-cleanup.test.mjs')
                inputs.push(path.join(runtime,'product-system32-manifest.json'));
            const details = {...shared};
            if (name === 'tools/build/verify-package-stage.mjs' || name === 'tools/build/verify-publication.mjs')
                details.release = release ??= fingerprint(['assets/release']);
            key = inputProofKey('infrastructure/' + name, details, inputs);
        } catch (error) {
            invalidateProof('infrastructure/' + name);
            console.warn('Unresolved infrastructure inputs',name,error.message);
            return execute();
        }
        const result = loadProof(key);
        if (result?.name === name && Number.isSafeInteger(result.checks) && result.checks > 0) {
            console.log('REUSE', name, result.checks);
            return;
        }
        invalidateProof('infrastructure/' + name);
        const {checks} = await execute();
        saveProof(key,{name,checks});
        console.log('EXECUTE', name, checks);
    };
}
