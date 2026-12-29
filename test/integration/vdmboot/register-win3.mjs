import path from 'node:path';
import { bootTools } from './register-shared.mjs';
import { writeJson } from '../../support/fixture-process.mjs';

export function register(context) {
    const { setupGate: gate, prepareTask, join, node, integration, sourceArgs, report, wants, start, ms, desktop, release, bootDisk, sourceRuntime, observerArgs, WindowObserver } = context;
    const { editors, relocate, addonProfile } = bootTools(context, 'win3');
    // Only selected consumers request installation. Even a retry owns fresh images.
    const win3Versions = ['31', '30', '32'];
    const installs = new Map();
    const installLog = v => report('win' + v + '-install');
    const installed = v => path.join(installLog(v), 'installed');
    function install(v) {
        if (!installs.has(v)) installs.set(v, prepareTask('L4', 'install-' + v, async () => {
            const begin = performance.now();
            await node(integration + 'vdmboot/verify-win3.mjs', [
                ...sourceArgs, '--boot-root', release, '--version', v,
                '--dos-root', bootDisk('dos622'), '--run-root', installLog(v)
            ], { timeout: 600000 });
            writeJson(report('install-' + v + '.json'), { StartMs: Math.round(begin - start), ElapsedMs: ms(begin) });
        }));
        return installs.get(v);
    }
    // Register direct consumers of each installed tree before expanding
    // the mode matrix. All readers use private copies and depend only on
    // their installation. A ready mode can fill any spare slot.
    const consumers = [
        ...win3Versions.filter(v => wants('win' + v + '-vdmboot-windowed-editors')).map(v =>
            editors(gate, v, installed(v), { dependsOn: [install(v)] })),
        gate('dos-vdmboot', () => node(integration + 'vdmboot/verify-directory-boot.mjs', [
            '--system32-root', sourceRuntime, ...observerArgs, '--window-reader', WindowObserver,
            '--boot-root', release, '--dos-root', bootDisk('dos622'), '--dos330-root', bootDisk('dos330'),
            '--dos-family-root', bootDisk('dos'), '--run-root', report('dos-vdmboot')
        ], { timeout: 900000 })),
    ];
    const rows = [], modes = [];
    if (wants('win3-vdmboot-modes')) {
        for (const [v, mode] of [['30', 'r'], ['30', 's'], ['31', 's'], ['31', 's-vga'], ['32', 's']]) {
            const label = 'win' + v + '-' + mode;
            modes.push(prepareTask('L4', label, () => desktop.run(report('private-desktop.environment.txt'), async () => {
                const begin = performance.now();
                await node(integration + 'vdmboot/verify-win3.mjs', [
                    ...sourceArgs, '--boot-root', release, '--installed', installed(v), '--version', v, '--mode', mode,
                    '--run-root', report(label)
                ], { timeout: 300000 });
                rows.push({ Version: v, Mode: mode, StartMs: Math.round(begin - start), ElapsedMs: ms(begin) });
            }), [install(v)]));
        }
    }
    const relocation = [];
    if (wants('patch-relocation')) {
        relocation.push(
            prepareTask('L4', 'relocate-link', () => relocate('link')),
            prepareTask('L4', 'relocate-win30', () => relocate('win30', '--source',
                path.join(installed('30'), 'WINDOWS')), [install('30')]),
            prepareTask('L4', 'relocate-win31', async () => {
                await addonProfile('medium');
                await relocate('ini', '--grp', report('addon-medium/MAIN.GRP'));
            }, [install('31')])
        );
    }
    return join([
        ...consumers,
        gate('win3-vdmboot-modes', () => writeJson(report('win3-vdmboot-modes.json'),
            rows.sort((a, b) => a.StartMs - b.StartMs)), { dependsOn: modes }),
        gate('patch-relocation', () => writeJson(report('patch-relocation.json'), relocation),
            { dependsOn: relocation })
    ]);
}
