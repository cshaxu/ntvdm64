import fs from 'node:fs';
import path from 'node:path';

export function bootTools({ node, integration, sourceArgs, report, release, build, log }, script) {
    function editors(gate, v, source, options) {
        const name = 'win' + v + '-vdmboot-windowed-editors';
        const run = () => node(integration + 'vdmboot/' + script + '-editors.mjs', [
            ...sourceArgs, '--install-source', source, '--output-root', report(name), '--editor-version', v,
            '--vdmboot-root', release, '--driver-image', path.join(release, 'MLTITASK.386'),
            '--instance-driver', path.join(release, 'INSIGNIA.386'),
            '--frontend-mouse-probe-root', path.join(build, '.ninja/fixtures-x64/mouse-tools')
        ], { timeout: 900000 });
        return gate(name, async release => {
            if (!options?.resource) return run();
            // The capture device is free as soon as startup has a durable receipt.
            const receipt = report(name + '/runtime/continuity.json');
            function ready(stat) {
                if (stat.size) {
                    fs.unwatchFile(receipt, ready);
                    release();
                }
            }
            fs.watchFile(receipt, { interval: 250 }, ready);
            try { return await run(); }
            finally { fs.unwatchFile(receipt, ready); }
        }, options);
    }

    const relocate = (kind, ...args) => node(integration + 'tools/win-path/verify-relocation.mjs', [
        kind, '--bin', release, '--out', report('relocate-' + kind), ...args
    ]);
    const addonProfile = (profile, installed) => node('test/addon/verify-integration.mjs', [
        '--profile', profile, '--output-root', report('addon-' + profile),
        ...(profile === 'medium' ? ['--installed-root', installed] : []),
        ...(profile.startsWith('media-') ? ['--media-root', path.join(process.env.NTVDM_TEMP, 'fixtures/media')] : [])
    ], { timeout: 600000 });
    return { editors, relocate, addonProfile };
}
