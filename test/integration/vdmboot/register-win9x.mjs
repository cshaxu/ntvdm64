import { bootTools } from '../boot-media/register-shared.mjs';
export const media = wants => ['95','98','me'].some(v => wants('win'+v+'-vdmboot-windowed-editors')) ? ['DOS'] : [];

export function register(context) {
    const { setupGate: gate, join, node, bootDisk, systemFile } = context;
    const { editors, relocate, addonProfile } = bootTools(context, 'vdmboot/win9x-editors');
    const capture = {resource: 'startup-capture'};
    return join([
        editors(gate, 'me', bootDisk('me'), capture),
        editors(gate, '95', bootDisk('95'), capture),
        editors(gate, '98', bootDisk('98'), capture),
        gate('patch-relocation-95', lease => join([
            lease(() => addonProfile('win9x'), 'registry'),
            lease(() => relocate('links9x', '--win95', systemFile('95', ''),
                '--win98', systemFile('98', ''), '--win-me', systemFile('me', '')), 'links'),
            lease(() => node('test/addon/win9x-drv/verify-baseline.mjs', []), 'baseline'),
            // Keep bulk CAB extraction out of time-sensitive startup recordings.
            lease(() => addonProfile('media-win9x'), 'media', 1, capture.resource)
        ]), { group: true })
    ]);
}
