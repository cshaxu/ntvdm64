import fs from 'node:fs';
import path from 'node:path';
import { bootTools } from './register-shared.mjs';
import assert from 'node:assert/strict';
import { win3Archive } from './verify-media.mjs';
import { checkedPath, identity } from '../../support/output-path.mjs';
import { withScratchDirectory, writeJson } from '../../support/fixture-process.mjs';

export function register(context) {
    const { setupGate: gate, prepareTask, join, node, integration, sourceArgs, report, wants, start, ms, desktop, release, bootDisk, sourceRuntime, observerArgs, WindowObserver } = context;
    const { editors, relocate, addonProfile } = bootTools(context, 'win3');
    // Only selected consumers request installation. Even a retry owns fresh images.
    const editorsSelected = ['30', '31', '32']
        .filter(v => wants('win' + v + '-vdmboot-windowed-editors'))
        .map(v => ({v, bytes: fs.statSync(win3Archive(v)).size}))
        .sort((a,b) => b.bytes - a.bytes);
    const installs = new Map();
    const installLog = v => report('win' + v + '-install');
    const installed = v => path.join(installLog(v), 'installed');
    function install(v) {
        if (installs.has(v)) return installs.get(v);
        const tree = installed(v);
        let owner;
        installs.set(v, prepareTask('L4', 'install-' + v, async () => {
            assert(!fs.existsSync(tree));
            const begin = performance.now();
            await node(integration + 'vdmboot/verify-win3.mjs', [
                ...sourceArgs, '--boot-root', release, '--version', v,
                '--dos-root', bootDisk('dos622'), '--run-root', installLog(v)
            ], { timeout: 600000 });
            owner = identity(checkedPath(tree));
            writeJson(report('install-' + v + '.json'), { StartMs: Math.round(begin - start), ElapsedMs: ms(begin) });
        }, [], () => withScratchDirectory('release-win' + v, dir => {
            // Return only this fresh installation to the scratch cleaner. All
            // install receipts, screen captures and settings stay in the report.
            assert.equal(identity(checkedPath(tree)), owner);
            fs.renameSync(tree, path.join(dir, 'C'));
        })));
        return installs.get(v);
    }
    // Register direct consumers of each installed tree before expanding
    // the mode matrix. All readers use private copies and depend only on
    // their installation. A ready mode can fill any spare slot.
    const consumers = [
        ...editorsSelected.map(({v}) =>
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
            prepareTask('L4', 'relocate-win31', () => addonProfile('medium'), [install('31')]),
            prepareTask('L4', 'relocate-ini', () => relocate('ini', '--grp',
                path.join(installed('31'), 'WINDOWS', 'MAIN.GRP')), [install('31')])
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
