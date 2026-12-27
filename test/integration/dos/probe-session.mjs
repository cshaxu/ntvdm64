import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { checkedPath } from '../../support/output-path.mjs';
import { resetPackage } from '../observation/stage-package.mjs';
import { retirePhysicalRuntimeUsers,
    withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';

// Only cases with an immutable system profile can share a package. Each case
// still starts its own processes and gets fresh inputs and guest output.
export function withDosProbeSession(source, observer, run) {
    return withPhysicalRuntimeStage(source, observer, (root, binary) => {
        const tests = path.join(root, 'tests');
        let first = true;
        return run(async (files, execute) => {
            if (!first) {
                retirePhysicalRuntimeUsers({ root, source }, observer, true);
                resetPackage(root);
            }
            first = false;
            fs.mkdirSync(tests, { recursive: true });
            for (const file of files) {
                checkedPath(file, { buildOnly: true, cache: true });
                assert(fs.lstatSync(file).isFile(), 'Expected a regular DOS probe');
                fs.copyFileSync(file, path.join(tests, path.basename(file)), fs.constants.COPYFILE_EXCL);
            }
            return execute(root, binary);
        }, binary);
    }, { retireOwnedUsers: true });
}
