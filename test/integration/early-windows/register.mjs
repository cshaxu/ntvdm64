import { withScratchDirectory } from '../../support/fixture-process.mjs';
import { gateProgress } from '../../support/gate-budget.mjs';
import path from 'node:path';
import fs from 'node:fs';
import { invalidateProof } from '../../support/proof.mjs';
import { finishMedia } from './media.mjs';

export function register({ setupGate: gate, join, node, nodeExe, markCold, integration, sourceArgs, report }) {
    return join(['101', '203'].map(v => {
        const name = 'win' + v + '-ntdos';
        return gate(name, lease => withScratchDirectory('setup' + v, async work => {
            const ready = Promise.withResolvers(), media = Promise.withResolvers();
            const launch = (mode, options) => {
                if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',v,mode,'start ms',Date.now());
                return node(integration + 'early-windows/desktop.mjs', [
                    ...sourceArgs, '--version', v, '--work-root', work, '--mode', mode,
                    '--output-root', report(name + '-' + mode)
                ], { timeout: 300000, ...options });
            };
            function handoff(event, stage) {
                return gateProgress(event, () => {
                    if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',v,event,'received ms',Date.now());
                    stage.resolve();
                });
            }
            const inputs = handoff('media-ready', media);
            const reuse = gateProgress('scripts-reused', () => media.resolve(true));
            const desktop = handoff('installed', ready);
            const primary = lease(() => launch('install', {onOutput(data) {
                inputs.onOutput(data);
                reuse.onOutput(data);
                desktop.onOutput(data);
            }}), 'desktop');
            for (const stage of [media, ready])
                primary.then(() => stage.reject(Error('Missing installation handoff')), stage.reject);
            const [stdout] = await join([primary, ready.promise.then(() => lease(() => launch('deny'), 'deny')),
                media.promise.then(hit => hit ? console.log('REUSE','early-windows/scripts/' + v) : lease(async () => {
                    if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',v,'scripts start ms',Date.now());
                    const domain = 'early-windows/scripts/' + v;
                    const dir = path.join(work, 'r');
                    markCold('L3');
                    invalidateProof(domain);
                    console.log('EXECUTE',domain);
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
            await lease(() => finishMedia(v, work, nodeExe, stdout), 'media-check');
        }), { group: true });
    }));
}
