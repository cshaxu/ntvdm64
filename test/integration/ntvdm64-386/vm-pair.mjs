import { bindFields } from '../../../tools/build/stage-dos.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, buildOwnedPath, hashFile, repo, runOwned } from '../../support/fixture-process.mjs';
import { shortPattern } from '../../support/output-path.mjs';

const roles = ['A', 'B'];
const signature = 0x4e544d56;
const binder = path.join(repo, 'build/.ninja/fixtures-x64/win31-probe-paths.exe');

async function run(file, args, label) {
    const result = await runOwned(file, args, { timeout: 30000 });
    assert.equal(result.exit, 0, label + ' failed. ' + result.stdout + result.stderr);
}

// IDEDIT.COM emits VMID, two native continuations and three BIOS text grids.
function readGrid(data, role) {
    const u16 = offset => data.readUInt16LE(offset);
    const u32 = offset => data.readUInt32LE(offset);
    assert(data.length === 100 && data.toString('ascii', 0, 4) === 'VMID', 'Invalid VM identity witness: ' + role);
    const vm = u32(8), generation = data.readBigUInt64LE(12);
    assert(u32(4) === signature && vm && generation, 'VM identity failed: ' + role);
    assert.deepEqual([u16(20) & 1, u16(22) & 1, u32(24)], [0, 1, 1], 'API carry flags and negative result: ' + role);
    assert(u32(36), 'Missing callback: ' + role);
    assert.deepEqual([u16(40), u16(42)], [160, 0], 'Callback count and errors: ' + role);
    assert.deepEqual([u16(44), u16(46), u16(48), u16(50)], [3, 0, 1, 0], 'Counted completion and cross-VM wait: ' + role);
    assert.deepEqual([data.readBigUInt64LE(52), data.readBigUInt64LE(60), u16(68), u16(70)],
        [0n, 0n, 0xffff, 0], 'Retail witness used diagnostic notification: ' + role);
    assert.deepEqual([u16(72), u16(74)], [2, 0], 'Detached BOP continuation state failed: ' + role);
    assert.deepEqual([76, 84, 92].map(i => [data[i], data[i+4]+1, u16(i+6), data[i+1]]),
        [[80, 25, 16, 0], [80, 50, 8, 0], [80, 25, 16, 0]], 'Guest BIOS round trip ' + role);
    assert.deepEqual([u16(86), u16(94)], [0x1901, 0x0c01], 'Guest cursor ' + role);
    return { vm, generation };
}

function verifyGrid({ dest, task, win, patch, addon }) {
    assert.match(fs.realpathSync(dest), new RegExp('^' + shortPattern + '\\\\[0-9a-f]\\\\E$', 'i'));
    buildOwnedPath(task);
    assert.equal(hashFile(path.join(win, 'SYSTEM', 'MLTITASK.386')), hashFile(addon('MLTITASK.386')), 'Driver changed during grid');
    const api = fs.readFileSync(patch('VMLOAD.BIN'));
    assert(api.length >= 12 && api.readUInt32LE(4) === signature && api.readUInt32LE(8), 'VxD API identity did not pass');
    const [a, b] = roles.map(role => readGrid(fs.readFileSync(patch(role + '.BIN')), role));
    assert(a.vm !== b.vm && a.generation !== b.generation, 'Distinct live VM identities not proved');
    console.log('PASS two concurrent DOS VMs, negative API and 320 callback checks');
    console.log('PASS production 54:08 AH=0/AH=1 in both DOS VMs');
}

// Real production continuations retire before the editor VMs start.
export async function prepareEditorGrid(session) {
    const { pkg, dest, win, patch } = session;
    const image = path.join(win, 'VMGRID.EXE');
    const template = path.join(repo, 'assets/test/dos/IDEDIT.COM');
    const search = [path.join(pkg, 'system32'), path.join(process.env.SystemRoot, 'System32'), process.env.SystemRoot].join(';');
    const command = patch('ORDER.EXE') + ' T481-' + path.basename(dest) + ' A visible-roundtrip ' + patch('RESIZE') + '\r';
    fs.copyFileSync(path.join(repo, 'assets/test/host/ORDER.EXE'), patch('ORDER.EXE'), fs.constants.COPYFILE_EXCL);
    assert.equal((await buildFixture(['x64', 'win31-probe-paths'], {})).exit, 0, 'Identity binder unavailable');
    for (const role of roles) {
        const directory = patch('V' + role);
        fs.mkdirSync(directory);
        const program = patch(role + '.COM');
        await run(binder, ['--identity', template, program, '@VM_IDENTITY_RESULT@', patch(role + '.BIN'),
            '@VM_PAIR_READY@', patch('PAIR.KEY'), '@VM_ROLE@', role, '--env', 'ROLE=' + role,
            '--env', 'ROUND=0', '--env', 'PATH=' + search, '@VM_ORDER_COMMAND@', command, '@VM_DIRECTORY@', directory],
            'bind-' + role);
        await run(path.join(repo, 'assets/release/addon.tools/PIF.EXE'), ['create', patch(role + '.PIF'), '--title', 'VM identity ' + role,
            '--program', program, '--directory', directory, '--arguments', '', '--config', '', '--autoexec', '',
            '--close-on-exit', '--w386-flags', '0x21002', '--min-memory', '128', '--max-memory', '640'], 'pif-' + role);
    }
    const grid = fs.readFileSync(path.join(repo, 'assets/test/win16/GRID31.EXE'));
    bindFields(grid, {
        VM_API_PATH: patch('VMLOAD.BIN'), VM_A_PATH: patch('A.BIN'), VM_B_PATH: patch('B.BIN'),
        W31_BOOT_PATH: patch('IGBOOT.BIN'), W31_READY_PATH: patch('IGREADY.BIN'),
        VM_AUDIO: path.join(dest, 'PLAY31.EXE'), VM_RESIZE_A: patch('A.PIF'), VM_RESIZE_B: patch('B.PIF')
    });
    fs.writeFileSync(image, grid, {flag:'wx'});
    return () => verifyGrid(session);
}
