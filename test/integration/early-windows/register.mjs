import { withCaseDirectory } from '../observation/stage-package.mjs';
import { gateProgress } from '../../support/gate-budget.mjs';
import path from 'node:path';
import fs from 'node:fs';
import { withScratchDirectory } from '../../support/fixture-process.mjs';

export function register({ setupGate: gate, join, node, integration, sourceArgs, sourceRuntime, report }) {
    // Real installation and script contracts have separate media, outputs and leases.
    return join(['101', '203'].map(v => {
        const name = 'win' + v + '-ntdos';

        return gate(name, lease => join([
            withCaseDirectory(sourceRuntime, {}, async work => {
                const ready = Promise.withResolvers();
                const launch = (mode, options) => node(integration + 'early-windows/desktop.mjs', [
                    ...sourceArgs, '--version', v, '--work-root', work, '--mode', mode,
                    '--output-root', report(name + '-' + mode)
                ], { timeout: 300000, ...options });
                const primary = lease(() => launch('install', gateProgress('deny-ready', ready.resolve)), 'desktop');
                primary.then(() => ready.reject(Error('Missing installation handoff')), ready.reject);
                await join([primary, ready.promise.then(() =>
                    lease(() => launch('deny'), 'deny'))]);
            }),
            lease(() => withScratchDirectory('setup' + v, async scratch => {
                const dir = path.join(scratch, 'r');
                try {
                    await node(integration + 'early-windows/setup-contracts.mjs', [
                        '--version', v, '--build-root', dir
                    ]);
                } catch (error) {
                    if (fs.existsSync(dir)) fs.renameSync(dir, report(name + '-setup'));
                    throw error;
                }
            }), 'scripts', 1, undefined, 1)
        ]), { group: true });
    }));
}
