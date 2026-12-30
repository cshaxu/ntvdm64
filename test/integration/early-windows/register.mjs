import { withScratchDirectory } from '../../support/fixture-process.mjs';
import { gateProgress } from '../../support/gate-budget.mjs';
import path from 'node:path';
import fs from 'node:fs';
export function register({ setupGate: gate, join, node, integration, sourceArgs, report }) {
    return join(['101', '203'].map(v => {
        const name = 'win' + v + '-ntdos';
        return gate(name, lease => withScratchDirectory('setup' + v, async work => {
            const ready = Promise.withResolvers(), media = Promise.withResolvers();
            const launch = (mode, options) => node(integration + 'early-windows/desktop.mjs', [
                ...sourceArgs, '--version', v, '--work-root', work, '--mode', mode,
                '--output-root', report(name + '-' + mode)
            ], { timeout: 300000, ...options });
            const inputs = gateProgress('media-ready', media.resolve);
            const desktop = gateProgress('installed', ready.resolve);
            const primary = lease(() => launch('install', {onOutput(data) {
                inputs.onOutput(data);
                desktop.onOutput(data);
            }}), 'desktop');
            for (const stage of [media, ready])
                primary.then(() => stage.reject(Error('Missing installation handoff')), stage.reject);
            await join([primary, ready.promise.then(() => lease(() => launch('deny'), 'deny')),
                media.promise.then(() => lease(async () => {
                    const dir = path.join(work, 'r');
                    try {
                        await node(integration + 'early-windows/setup-contracts.mjs', [
                            '--version', v, '--build-root', dir
                        ]);
                    } catch (error) {
                        if (fs.existsSync(dir)) fs.renameSync(dir, report(name + '-setup'));
                        throw error;
                    }
                }, 'scripts'))
            ]);
        }), { group: true });
    }));
}
