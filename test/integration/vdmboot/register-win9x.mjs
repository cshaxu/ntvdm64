import fs from 'node:fs';
import path from 'node:path';
import { budgets } from '../../../tools/build/TempPolicy.mjs';
import { repo } from '../../support/fixture-process.mjs';
import { workRoot } from '../../support/output-path.mjs';
import { verifyCabinetRejection } from '../tools/setup/cabinet.mjs';
import { requireBaseline } from '../../addon/win9x-drv/verify-baseline.mjs';
import { bootTools } from '../boot-media/register-shared.mjs';

const editions = ['95', '98', 'me'];
const editor = v => 'win' + v + '-vdmboot-windowed-editors';
const disk = v => path.join(workRoot, 'w' + v + 'c');
const system = v => path.join(disk(v), 'WINDOWS');

export function media(wants) {
    const selected = editions.filter(v => wants(editor(v)));
    const inputs = selected.length ? ['DOS', 'WIN32'] : [];
    if (selected.includes('95') && !fs.existsSync(disk('95'))) inputs.push('msdos622');
    return inputs;
}

function install95({ prepareTask, markCold, node, report, release, sourceArgs }, after) {
    markCold('L5');
    return prepareTask('L5', 'install-95', async () => {
        try {
            await node('test/integration/vdmboot/win9x-install.mjs', [
                ...sourceArgs, '--drive-root', disk('95'), '--boot-root', release,
                '--run-root', report('setup-95'), '--media-root', path.join(workRoot, 'fixtures/media/pwin95')
            ], {timeout: budgets.cold.L5, onOutput: process.env.NTVDM_TRACE_ENTRY ? chunk=>process.stdout.write(chunk) : undefined});
        } catch (error) {
            if (fs.existsSync(disk('95'))) fs.renameSync(disk('95'), report('failed-95'));
            throw error;
        }
    }, after);
}

export function register(context) {
    const { setupGate: gate, join, node, report, wants } = context;
    const editors = bootTools(context, 'vdmboot/win9x-editors');
    const readers = [];
    for (const v of editions) {
        const name = editor(v);
        if (!wants(name)) continue;
        const after = context.installations.get(name);
        const dependsOn = after ? [install95(context, after)] : [];
        editors(gate, v, disk(v), {dependsOn, resource:v === 'me' ? undefined : 'startup-capture'});
        readers.push(name);
    }
    if (!wants('patch-relocation-95')) return;
    requireBaseline();
    // The tools read live hives and shortcuts only after their guest writers have retired.
    gate('patch-relocation-95', lease => join([
        lease(() => node('test/addon/verify-integration.mjs', [
            '--output-root', report('addon-win9x')], {timeout:600000}), 'registry'),
        lease(() => node('test/integration/tools/win-path/verify-relocation.mjs', [
            'links9x', '--bin', path.join(context.release,'addon.tools'), '--out', report('relocate-links9x'),
            '--win95', system('95'), '--win98', system('98'), '--win-me', system('me')]), 'links'),
        lease(() => verifyCabinetRejection(repo, report('.')), 'cabinet-rejection')
    ]), { group: true, dependsOn: readers });
}
