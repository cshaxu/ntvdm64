import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';
import { verifyCabinetRejection } from '../tools/setup/cabinet.mjs';
import { requireBaseline } from '../../addon/win9x-drv/verify-baseline.mjs';
import { bootTools } from '../boot-media/register-shared.mjs';
export const media = wants => ['95','98','me'].some(v => wants('win'+v+'-vdmboot-windowed-editors')) ? ['DOS','WIN32'] : [];

export function register(context) {
    const { setupGate: gate, join, node, report, bootDisk, systemFile } = context;
    const editors = bootTools(context, 'vdmboot/win9x-editors');
    if (context.wants('patch-relocation-95')) requireBaseline();
    const capture = {resource: 'startup-capture'};
    return join([
        editors(gate, 'me', bootDisk('me'), {}),
        editors(gate, '95', bootDisk('95'), capture),
        editors(gate, '98', bootDisk('98'), capture),
        gate('patch-relocation-95', lease => join([
            lease(() => node('test/addon/verify-integration.mjs', [
                '--output-root', report('addon-win9x')], {timeout:600000}), 'registry'),
            lease(() => node('test/integration/tools/win-path/verify-relocation.mjs', [
                'links9x', '--bin', path.join(context.release,'addon.tools'), '--out', report('relocate-links9x'), '--win95', systemFile('95', ''),
                '--win98', systemFile('98', ''), '--win-me', systemFile('me', '')]), 'links'),
            // Keep bulk CAB extraction out of time-sensitive startup recordings.
            lease(() => verifyCabinetRejection(repo, report('.')), 'cabinet-rejection', capture.resource)
                .then(() => join(['pwin95','pwin98','pwinme'].map(edition => lease(() =>
                    node('test/integration/boot-media/verify-win9x-media.mjs', [
                        '--media-root', path.join(process.env.NTVDM_TEMP, 'fixtures/media', edition),
                        '--run-root', report('addon-media-' + edition)], {timeout:600000}), edition))))
        ]), { group: true })
    ]);
}
