import assert from 'node:assert/strict';
import path from 'node:path';
import { fixtureOptions, freshEvidence, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { withDosProbeSession } from '../dos/probe-session.mjs';
import { observer } from './observe-private-dos.mjs';
import { runPrivateDos } from './run-dos.mjs';

const { PackageRoot, ProbeRoot, OutputRoot } = fixtureOptions(['PackageRoot', 'ProbeRoot', 'OutputRoot']);
const root = freshEvidence('OutputRoot', ['--output-root', OutputRoot]);
const cases = {
    mapped: { RequireBootCleanup: true, PathBatch: true, NativeLaunchCheck: true, NativeLaunchHostPathControl: true },
    missing: { InvalidTarget: true },
    added: { AddedDriveCheck: true },
    search: { PifSearchCheck: true },
    quoted: { PifSearchCheck: true, InvalidSearchItem: true, SearchPif: path.join(root, 'search', 'DRVSRCH.PIF') },
    command: { MapRuntimeDrive: true, RuntimeBootFiles: true }
};
const inputs = { PackageRoot, ProbeRoot, SkipBuild: true };
await withDosProbeSession(PackageRoot, observer, async session => {
    for (const [name, options] of Object.entries(cases))
        await runPrivateDos({ ...inputs, OutputRoot: path.join(root, name), ...options }, session);
});
// Cancellation stages the management client beside the runtime binaries.
for (const name of ['cancel', 'workerLost'])
    await runPrivateDos({ ...inputs, OutputRoot: path.join(root, name), SubstCheck: true,
        RequireBootCleanup: true, CancelOnReady: true, ForceKill: name === 'workerLost' });
const pair = await runOwned(process.execPath, ['test/integration/private-drives/run-worker-pair.mjs',
    '--package-root', PackageRoot, '--probe-root', ProbeRoot, '--output-root', path.join(root, 'pair')], {
    stdout: path.join(root, 'pair.stdout'), stderr: path.join(root, 'pair.stderr'), timeout: 180000
});
writeJson(path.join(root, 'pair.json'), pair);
assert.equal(pair.exit, 0, 'Mapped DOS worker isolation failed');
