import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, writeJson } from '../../support/fixture-process.mjs';

export function taskCleanupInputs(inputs, out, parent = 'task-cleanup.COM') {
    const files = [
        [parent, 'S6PROBE.COM', 'E7C6398A4CE40639E6491B44B0FE47CD733A2E9CCFB24EBC155FCF060A9FE7A1'],
        ['D36N.COM', 'D36N.COM', '9A1574AD8A537D901C6A0C390682D2F60872BD678D6893013B1F934DD2AD4DAD'],
        ['D36L.COM', 'D36L.COM', '698DA97B3C254472F4C74CA17258FCED21AE04FC66657B66D9CBD0A131E2C5BD']
    ].map(([source, name, sha256]) => {
        const file = path.join(inputs, source);
        const copy = path.join(out, name);
        assert.equal(hashFile(file), sha256, 'DPMI probe identity mismatch: ' + source);
        fs.copyFileSync(file, copy, fs.constants.COPYFILE_EXCL);
        assert.equal(hashFile(copy), sha256);
        return { name, file, copy, sha256 };
    });
    writeJson(path.join(out, 'probe-inputs.json'), files);
    return files;
}

export function verifyTaskCleanupStage(runtime, files) {
    for (const { name, sha256 } of files) assert.equal(hashFile(path.join(runtime, 'tests', name)), sha256);
}

export function verifyTaskCleanup(text) {
    assert.match(text, /S36_DPMI_ALLOC_REALLOC_DATA_FREE_OK/);
    const liveOnExit = [...text.matchAll(/S36_DPMI_EXIT_WITH_LIVE_ALLOCATION/g)].length;
    assert.equal(liveOnExit, 4);
    assert.match(text, /S36_DPMI_TASK_EXIT_CAPACITY_RESTORED_OK/);
    assert.doesNotMatch(text, /S36_DPMI_(TASK_EXIT_)?FAIL/);
    return { liveOnExit, capacityRestored: true };
}
