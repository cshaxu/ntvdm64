import path from 'node:path';
import { requireBaseline } from '../../addon/win9x-drv/verify-baseline.mjs';
import { bootTools } from '../boot-media/register-shared.mjs';
export const media = wants => ['95','98','me'].some(v => wants('win'+v+'-vdmboot-windowed-editors')) ? ['DOS','WIN32'] : [];

export function register(context) {
    const { setupGate: gate, join, node, report, bootDisk, systemFile } = context;
    const { editors, relocate } = bootTools(context, 'vdmboot/win9x-editors');
    if (context.wants('patch-relocation-95')) requireBaseline();
    const capture = {resource: 'startup-capture'};
    return join([
        editors(gate, 'me', bootDisk('me'), {}),
        editors(gate, '95', bootDisk('95'), capture),
        editors(gate, '98', bootDisk('98'), capture),
        gate('patch-relocation-95', lease => join([
            lease(() => node('test/addon/verify-integration.mjs', [
                '--output-root', report('addon-win9x')], {timeout:600000}), 'registry'),
            lease(() => relocate('links9x', '--win95', systemFile('95', ''),
                '--win98', systemFile('98', ''), '--win-me', systemFile('me', '')), 'links'),
            // Keep bulk CAB extraction out of time-sensitive startup recordings.
            lease(() => node('test/integration/boot-media/verify-win9x-media.mjs', [
                '--media-root', path.join(process.env.NTVDM_TEMP, 'fixtures/media'),
                '--run-root', report('addon-media-win9x')], {timeout:600000}), 'media', capture.resource)
        ]), { group: true })
    ]);
}
