import path from 'node:path';
import fs from 'node:fs';
import { withScratchDirectory } from '../../support/fixture-process.mjs';

export function register({ setupGate: gate, join, node, integration, sourceArgs, report }) {
    // Real installation and script contracts have separate media, outputs and leases.
    return join(['101', '203'].map(v => {
        const name = 'win' + v + '-ntdos';

        return gate(name, lease => join([
            lease(() => node(integration + 'early-windows/desktop.mjs', [
                ...sourceArgs, '--version', v, '--output-root', report(name)
            ], { timeout: 300000 }), 'desktop'),
            lease(() => withScratchDirectory('setup' + v, async scratch => {
                const dir = path.join(scratch, 'r');
                try {
                    await node(integration + 'early-windows/setup-contracts.mjs', [
                        '--version', v, '--build-root', dir
                    ]);
                    // Keep the verified scene results. Only a failure needs the mock media.
                    fs.renameSync(path.join(dir, 'result.json'), report(name + '-setup.json'));
                } catch (error) {
                    if (fs.existsSync(dir)) fs.renameSync(dir, report(name + '-setup'));
                    throw error;
                }
            }), 'scripts', 1, undefined, 1)
        ]), { group: true });
    }));
}
