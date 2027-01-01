import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { freshEvidence, hashFile, repo } from '../../support/fixture-process.mjs';
import { inspectPhysicalRuntimeStage, removePhysicalRuntimeStage, stagePhysicalRuntime } from './runtime-package.mjs';

const evidence = freshEvidence('OutputRoot');
const observer = fs.realpathSync(path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe'));
const input = path.join(evidence, 'run16.exe');
fs.copyFileSync(path.join(repo, 'assets/release/core/run16.exe'), input, fs.constants.COPYFILE_EXCL);
const expected = hashFile(input);
const stage = stagePhysicalRuntime(evidence, { runtimeImages: ['run16.exe'] });
const fixture = path.join(stage.root, 'run16.exe');
try {
    assert.equal(inspectPhysicalRuntimeStage(stage.root).source, stage.source);
    assert.equal(hashFile(fixture), expected);
    fs.unlinkSync(fixture);
    assert.throws(() => inspectPhysicalRuntimeStage(stage.root));
    fs.writeFileSync(fixture, 'changed');
    assert.throws(() => removePhysicalRuntimeStage(stage, observer), /binary identity changed/);
    assert.equal(fs.readFileSync(fixture, 'utf8'), 'changed');
    assert.equal(hashFile(input), expected);
} finally {
    fs.copyFileSync(input, fixture);
    removePhysicalRuntimeStage(stage, observer);
}
console.log('PASS missing and modified stage images refused before cleanup, source unchanged');
