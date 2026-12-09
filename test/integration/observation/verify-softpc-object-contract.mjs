import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { buildUnitTargets } from '../../support/unit/unit-targets.mjs';

const { BuildRoot, Contract = 'qevnt' } = fixtureOptions(['BuildRoot'], ['Contract']);
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const worker = path.join(repo, 'build/.ninja/msvc-x86-release/worker');
const driver = path.join(worker, 'run-ninja-parallel.cmd');
const softpc = path.join(repo, 'src/mvdm-host/softpc.new');
const ccpu = ['base/ccpu386/in.c', 'base/ccpu386/out.c'];
const io = ['support/ios', 'ccpu/in', 'ccpu/out'];
const configuration = {
    qevnt: { directory: 'softpc.new/base/system', sources: ['base/system/qevnt.c', 'host/inc/host_qev.h'], objects: ['system/qevnt'] },
    ios: { directory: 'softpc.new/base/support', sources: ['base/support/ios.c', 'host/inc/insignia.h', 'base/inc/base_def.h', 'base/inc/ios.h',
        'base/ccpu386/in.h', 'base/ccpu386/out.h', ...ccpu], objects: io },
    gfi: { directory: 'softpc.new/base/disks', sources: ['base/disks/gfi.c', 'host/inc/insignia.h', 'base/inc/xt.h', 'base/inc/bios.h',
        'base/inc/config.h', 'base/inc/gfi.h', 'base/disks/gfi_mpty.c'], objects: ['disks/gfi', 'disks/gfi_mpty'] },
    keycode: { directory: 'softpc.new/host/src', sources: ['host/src/nt_keycd.c', 'host/inc/insignia.h', 'base/inc/keyboard.h', 'host/src/nt_input.c'],
        objects: ['host/nt_keycd', 'host/nt_input'] },
    nls: { directory: 'softpc.new/host/src', sources: ['host/src/nt_nls.c', 'host/inc/host_rrr.h', 'host/inc/nt_uis.h', 'obj.vdm/resource.rc'],
        objects: ['host/nt_nls'], other: [path.join(worker, 'generated/softpc-embedded-roms.rc'),
            path.join(worker, 'obj/host/softpc-resource.res')] },
    umb: { directory: 'softpc.new/host/src', sources: ['host/src/nt_umb.c', 'host/inc/insignia.h', 'host/inc/host_def.h', 'base/inc/sas.h', 'base/inc/umb.h'],
        objects: ['host/nt_umb'], other: [path.join(repo, 'src/compat/include/generated/x86/prod/sas4gen.h')] },
    vdd: { directory: 'softpc.new/host/src', sources: ['host/src/nt_vdd.c', 'host/inc/insignia.h', 'host/inc/host_def.h', 'host/inc/nt_vddp.h',
        'base/inc/ios.h', 'base/inc/dma.h', 'base/support/ios.c', ...ccpu], objects: ['host/nt_vdd', ...io],
        other: [path.join(repo, 'src/non-mvdm/public/sdk/inc/nt_vdd.h')] },
    niddb: { directory: 'softpc.new/base/bios', sources: ['base/bios/virtual.c', 'base/inc/virtual.h', 'base/inc/sas.h'], objects: ['bios/virtual'] }
};
const names = Contract === 'all' ? Object.keys(configuration) : [Contract];
assert(names.every(name => Object.hasOwn(configuration, name)), 'Unknown object contract');
const receipt = { result: 'running', contracts: [], scope: 'Cached original objects with controlled host fixtures' };
const runTime = 30000;
try {
    const result = await buildUnitTargets('x86', 'worker',
        names.map(name => name + '-object-contract.exe'), path.join(out, 'build'));
    assert.equal(result.exit, 0, 'Native SoftPC fixture build failed');
    for (const name of names) {
        const configured = configuration[name];
        const root = names.length > 1 ? path.join(out, name) : out;
        if (root !== out) fs.mkdirSync(root);
        const base = name + '-object-contract.exe';
        const exe = path.join(root, base);
        fs.copyFileSync(path.join(worker, base), exe, fs.constants.COPYFILE_EXCL);
        const files = [fileURLToPath(import.meta.url), driver, path.join(worker, 'build.ninja'),
            path.join(repo, 'test/mvdm-host', configured.directory, name + '_object_contract_fixture.c'),
            ...configured.sources.map(file => path.join(softpc, file)),
            ...configured.objects.map(file => path.join(worker, 'obj', file + '.obj')), ...(configured.other ?? [])];
        const hashes = files.map(hashFile);
        const runs = [];
        async function scored(label, image, args, timeout, command = false) {
            const stdout = path.join(root, label + '.stdout.txt');
            const stderr = path.join(root, label + '.stderr.txt');
            const result = await runOwned(image, args, { cwd: command ? repo : root, timeout, stdout, stderr,
                windowsVerbatimArguments: command });
            runs.push({ kind: label, ...result });
            return { exit: result.exit, text: fs.readFileSync(stdout, 'utf8') + fs.readFileSync(stderr, 'utf8') };
        }
        const command = cmdLine(driver, ['softpc-' + name + '-negative']);
        const negative = await scored('negative-abi', process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', command], 120000, true);
        assert.notEqual(negative.exit, 0, name + ': wrong-width ABI compiled');
        assert.match(negative.text, /C2118/, name + ': wrong-width ABI rejection differs');
        const fixture = await scored('run', exe, [], runTime);
        assert.equal(fixture.exit, 0, name + ': original-object contract failed');
        const marker = fixture.text.match(new RegExp(name.toUpperCase() + '_OBJECT_CONTRACT checks=(\\d+) failures=0 callbacks=(\\d+)'));
        assert(marker, 'Original-object witness absent: ' + name);
        if (name === 'niddb') {
            assert.match(fixture.text, /^NIDDB_THREE_VM_REUSE active=1 reused=1 callbacks=3 cleanup=1\r?$/m);
            for (const mode of ['stale', 'out-of-range', 'active-stale']) {
                const invalid = await scored(mode, exe, ['--' + mode], runTime);
                assert.equal(invalid.exit >>> 0, 0xc0000420, mode + ': explicit fixture termination seam not reached');
            }
        }
        assert.deepEqual(files.map(hashFile), hashes, 'Inputs changed for ' + name);
        receipt.contracts.push({ name, checks: Number(marker[1]), callbacks: Number(marker[2]), fixtureSha256: hashFile(exe),
            inputs: Object.fromEntries(files.map((file, i) => [file, hashes[i]])), runs });
        console.log('PASS SoftPC ' + name + ' object contract');
    }
    receipt.result = 'pass';
} catch (error) {
    receipt.result = 'fail';
    receipt.error = error.message;
    throw error;
} finally {
    writeJson(path.join(out, 'result.json'), receipt);
}
