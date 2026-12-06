import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { buildFixture, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../observation/fixture-process.mjs';
import { saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

const { PackageRoot, BuildRoot, Case, Fixture, Game, Observer } = fixtureOptions(
    ['PackageRoot', 'BuildRoot', 'Case'], ['Fixture', 'Game', 'Observer']);
assert(['game', 'candidate', 'negative'].includes(Case), 'Unknown carrier case');
assert(Case === 'game' ? Game && !Fixture : Fixture && !Game, 'Supply the case-specific Game or Fixture input');
const out = freshEvidence('BuildRoot', ['--build-root', path.resolve(repo, BuildRoot)]);
const cache = path.join(repo, 'build/.ninja/fixtures-x64');
const observer = fs.realpathSync(Observer ?? path.join(cache, 'console-startup-observer.exe'));
const game = Case === 'game' ? fs.realpathSync(Game) : undefined;
let fixture;
if (game) {
    const built = await buildFixture(['x64', 'ntvwm-carrier-game'], { stdout: path.join(out, 'compile.txt') });
    assert.equal(built.exit, 0, 'Carrier game probe build failed');
    fixture = path.join(out, 'probe.exe');
    fs.copyFileSync(path.join(cache, 'ntvwm-carrier-game.exe'), fixture, fs.constants.COPYFILE_EXCL);
} else fixture = fs.realpathSync(Fixture);

await withPhysicalRuntimeStage(PackageRoot, observer, async (root, binary) => {
    saveRuntimeManifest(root, path.join(out, 'runtime-manifest.json'));
    const launcher = path.join(binary, 'run16.exe');
    const workerHash = hashFile(path.join(binary, 'ntvwm.exe'));
    const input = { fixtureSha256: hashFile(fixture), workerHash };
    const report = path.join(out, game ? 'observer.txt' : 'request-summary.txt');
    const stagedGame = path.join(root, 'mysmb64.exe');
    if (game) {
        fs.copyFileSync(game, stagedGame, fs.constants.COPYFILE_EXCL);
        input.gameSha256 = hashFile(game);
        assert.equal(hashFile(stagedGame), input.gameSha256);
    }
    writeJson(path.join(out, 'inputs.json'), input);
    const args = game ? [launcher, stagedGame, report] : ['product', launcher, path.join(out, 'request'), Case];
    const result = await runOwned(fixture, args, { cwd: root, timeout: 70000,
        stdout: path.join(out, 'stdout.txt'), stderr: path.join(out, 'stderr.txt') });
    writeJson(path.join(out, 'owner.json'), { ...result, args, workerHash });
    assert.equal(result.exit, 0, 'Carrier fixture failed');
    const text = fs.readFileSync(report, 'utf8');
    if (game) assert.match(text, /exit=0 hidden=1/);
    else assert.match(text, Case === 'negative' ? /PASS product negative: two direct requests, exit=7,/
        : /PASS product guard\/reuse: two direct requests, exit=37,/);
    assert.equal(hashFile(fixture), input.fixtureSha256);
    if (game) assert.equal(hashFile(game), input.gameSha256);
    writeJson(path.join(out, 'result.json'), { case: Case, exit: result.exit, witness: text.trim(), ...input });
}, { retireOwnedUsers: true });
console.log('PASS carrier ' + Case);
