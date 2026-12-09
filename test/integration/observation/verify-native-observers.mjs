import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const out = freshEvidence('OutputRoot');
const rows = [];
async function build(arch, target) {
    const result = await buildFixture([arch, target], { stdout: path.join(out, arch + '-' + target + '.build.log') });
    assert.equal(result.exit, 0, target + ' build failed');
    return path.join(repo, 'build/.ninja/fixtures-' + arch);
}
async function run(name, image, args, cwd, env, expectedExit = 0) {
    const stdout = path.join(cwd, name + '.stdout');
    const result = await runOwned(image, args, {
        cwd, stdout, stderr: path.join(cwd, name + '.stderr'), env: { ...process.env, ...env }, timeout: 60000
    });
    rows.push({ name, sha256: hashFile(image), ...result });
    writeJson(path.join(cwd, name + '.process.json'), result);
    assert.equal(result.exit, expectedExit, name + ' unexpected exit');
    return fs.readFileSync(stdout, 'utf8');
}
function make(root, name) {
    const directory = path.join(root, name);
    fs.mkdirSync(directory, { recursive: true });
    return directory;
}

for (const arch of ['x86', 'x64']) {
    const dir = make(out, arch);
    for (const [kind, variable, output, markers] of [
        ['console', 'WIN31_CONSOLE_TRACE', /CONSOLE_TRACE_ORIGINAL_PASS/, ['C-TRACE-WITNESS']],
        ['palette', 'WIN101_PALETTE_TRACE', /PALETTE_TRACE_ORIGINAL_PASS/, ['text-cache', 'get-next', 'io-operation-27', 'gdi-fallback']]
    ]) {
        const target = 'observer-' + kind;
        const cache = await build(arch, target);
        const trace = path.join(dir, kind + '.log');
        const result = await run(target, path.join(cache, target + '.exe'), [], dir, { [variable]: trace });
        assert.match(result, output);
        const log = fs.readFileSync(trace, 'utf8');
        for (const marker of markers) assert(log.includes(marker), 'Missing trace marker ' + marker);
    }
}

for (const variant of ['win101', 'win31']) {
    const target = 'observer-guard-' + variant;
    const cache = await build('x86', target);
    const directory = make(out, variant);
    const owned = make(directory, 'owned');
    const other = make(directory, 'other');
    const shadow = make(directory, 'owned-shadow');
    const outside = path.join(other, 'outside.txt');
    const sibling = path.join(shadow, 'shadow.txt');
    fs.writeFileSync(outside, 'x');
    fs.writeFileSync(sibling, 's');
    const env = { WIN101_GUARD_ROOT: owned, WIN101_GUARD_TARGET: '', WIN101_GUARD_STAGE: '', WIN101_GUARD_MEDIA: '' };
    const image = path.join(cache, target + '.exe');
    const args = [owned, other, shadow];
    assert.match(await run(target, image, args, owned, env), /PASS real guard/);
    const log = fs.readFileSync(path.join(owned, 'install-writes.txt'), 'utf16le');
    for (const marker of ['ALLOW create', 'ALLOW write', 'DENY create', 'ALLOW readonly-open-no-create', 'DENY set-info']) {
        assert(log.includes(marker), 'Missing install marker ' + marker);
    }
    await run(target + '-reject', image, args, directory, { ...env, WIN101_GUARD_TARGET: other }, 127);
    assert.equal(fs.readFileSync(outside, 'utf8'), 'x', 'External file changed');
    assert.equal(fs.readFileSync(sibling, 'utf8'), 's', 'Sibling file changed');
    for (const unexpected of ['missing.txt', 'escaped.txt']) assert(!fs.existsSync(path.join(other, unexpected)));
}

const consoleApi = path.join(await build('x64', 'console-api-late-contract'), 'console-api');
for (const variant of ['normal', 'fault']) {
    const directory = make(out, variant);
    for (let index = 0; index < 4; index++) {
        const runName = 'run' + index;
        const dir = make(directory, runName + '/build/M0-T436/S2');
        const trace = path.join(dir, 'trace.txt');
        const fault = variant === 'fault';
        await run(runName, path.join(consoleApi, 'ntcon.exe'),
            [path.join(consoleApi, variant, 'mouse-hook.dll'), trace, fault ? 'fail' : 'pass'], directory, {});
        const log = fs.readFileSync(trace, 'utf8');
        if (fault) {
            assert.match(log, /ATTACH_ERROR .*installed=0/);
            assert.doesNotMatch(log, /api=ATTACHED|api=SetConsole/);
        } else {
            for (const marker of ['api=ATTACHED', 'SetConsoleWindowInfo', 'SetConsoleScreenBufferSize',
                'SetConsoleCursorPosition', 'SetConsoleCursorInfo', 'WriteConsoleOutputW']) {
                assert(log.includes(marker), 'Missing Console API marker ' + marker);
            }
            assert(!log.includes('ATTACH_ERROR'), 'Normal observer failed to attach');
        }
    }
}
writeJson(path.join(out, 'result.json'), { rows });
console.log('PASS native observer trace, install write guards and late console API contracts');
