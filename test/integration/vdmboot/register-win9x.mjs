import { bootTools } from './register-shared.mjs';
export function register(context) {
    const { setupGate: gate, join, node, bootDisk, systemFile } = context;
    const { editors, relocate, addonProfile } = bootTools(context, 'win9x');
    const capture = {resource: 'startup-capture'};
    return join([
        editors(gate, 'me', bootDisk('me'), capture),
        editors(gate, '95', bootDisk('95')),
        editors(gate, '98', bootDisk('98'), capture),
        gate('patch-relocation-95', async () => {
            for (const profile of ['win9x', 'media-win9x']) await addonProfile(profile);
            await relocate('multisz', '--system', systemFile('95', 'SYSTEM.DAT'));
            await relocate('links9x', '--win95', systemFile('95', ''), '--win98', systemFile('98', ''), '--win-me', systemFile('me', ''));
            await node('test/addon/win9x-drv/verify-baseline.mjs', []);
        })
    ]);
}
