/* Run from an x86 MSVC development environment. Generated source/objects and
 * results are confined to the repository build root. No production rewrite. */
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const cp = require('node:child_process');
const root = path.resolve(__dirname, '../../..');
if (!process.argv[2] || (process.argv[3] && process.argv[3] !== 'guest'))
    throw new Error('Expected a build output directory for the guest coordinate diagnostic');
const output = path.resolve(root, process.argv[2]);
const relative = path.relative(path.join(root, 'build'), output);
if (!relative || relative.startsWith('..') || path.isAbsolute(relative))
    throw new Error('Expected a test-specific directory below repository build');
const sourcePath = path.join(root, 'src/mvdm-host/softpc.new/host/src/nt_mouse.c');
const bytes = fs.readFileSync(sourcePath);
const source = bytes.toString('utf8');
const names = ['TextScale', 'LimitCoordinates', 'EmulateCoordinates', 'mvdm_softpc_mouse_apply', 'mouse_reset', 'mouse_set_position'];
const owner = fs.readFileSync(path.join(root, 'src/mvdm-host/softpc.new/base/keymouse/mouse_io.c'), 'latin1');
const routes = [...owner.matchAll(/^GLOBAL void mouse_pointer_route_changed IFN1\(int,active\)\s*\{[\s\S]*?^\}/gm)];
if (routes.length !== 1) throw new Error('Ambiguous mouse route callback');
const bodies = names.map(name => {
    const prefix = name === 'mvdm_softpc_mouse_apply' ? '^static BOOL ' :
        name.startsWith('mouse_') ? '^GLOBAL void ' : '^void ';
    const signature = prefix + name + (name === 'mouse_set_position' ? ' IFN2' : '') + '\\([^;{]*\\)';
    const matches = [...source.matchAll(new RegExp(signature + '\\s*\\{[\\s\\S]*?^\\}', 'gm'))];
    if (matches.length !== 1) throw new Error('Ambiguous source boundary: ' + name);
    return matches[0][0];
});
fs.mkdirSync(output, { recursive: true });
const defaultMode = source.match(/^#define DEFAULT_VIDEO_MODE[ \t]+.*/m);
if (!defaultMode) throw new Error('Missing default mouse video mode');
fs.writeFileSync(path.join(output, 'original_mouse_guest_algorithms.h'), [defaultMode[0], routes[0][0], ...bodies].join('\r\n\r\n'));
// Diagnostic replacement of nt_mouse.obj: intercept calls, preserve the body.
fs.writeFileSync(path.join(output, 'mouse-coordinate-owner.c'),
    source.replace(bodies[2], bodies[2].replace('void EmulateCoordinates', 'void original_coordinates')));
const args = ['/nologo','/MT','/std:c11','/W4','/WX','/DCPU_40_STYLE', '/I' + output,
    '/Fe:' + path.join(output, 'coordinates.exe'),
    '/Fo:' + output + path.sep];
for (const define of ['WIN32', 'WINNT', 'CCPU', 'PROD', 'ANSI', 'V7VGA']) args.push('/D' + define);
for (const dir of ['src', 'src/compat/include', 'src/compat/include/generated/x86/prod',
    'src/mvdm-host/softpc.new/base/inc', 'src/mvdm-host/softpc.new/host/inc',
    'src/mvdm-host/softpc.new/base/ccpu386', 'src/mvdm-host/inc']) args.push('/I' + path.join(root, dir));
args.push(path.join(root, 'test/mvdm-host/softpc-new/host/src/relative_mouse_adapter_test.c'));
for (const name of ['mvdm_softpc_mouse_guest', 'mvdm_softpc_mouse_bridge', 'mvdm_softpc_mouse_input'])
    args.push(path.join(root, 'src/compat', name + '.c'));
const build = cp.spawnSync('cl.exe', args, { cwd: output, encoding: 'utf8' });
fs.writeFileSync(path.join(output, 'build.log'), (build.stdout || '') + (build.stderr || ''));
if (build.error || build.status !== 0) throw new Error(build.error || build.stdout || build.stderr);
const run = cp.spawnSync(path.join(output, 'coordinates.exe'), [], { cwd: output, encoding: 'utf8' });
fs.writeFileSync(path.join(output, 'test.log'), (run.stdout || '') + (run.stderr || ''));
const sha = value => crypto.createHash('sha256').update(value).digest('hex');
fs.writeFileSync(path.join(output, 'result.json'), JSON.stringify({
    source: path.relative(root, sourcePath), sourceSha256: sha(bytes),
    functions: names.map((name, i) => ({ name, sha256: sha(bodies[i]) })),
    scope: 'Original coordinates and relative mouse bridge with controlled memory and IRQ providers',
    architecture: 'x86 /MT; CCPU40 profile; no CPU execution', exitCode: run.status,
    stdout: run.stdout, stderr: run.stderr
}, null, 2));
process.stdout.write(run.stdout || '');
if (run.error || run.status !== 0) throw new Error(run.error || run.stderr || 'Test failed');
