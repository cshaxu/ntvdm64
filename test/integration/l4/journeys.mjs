import { dos622, familyMedia } from '../boot-media/kernels.mjs';

export const kernels = new Map([
    ['330', {
        'IO.SYS': '72409F20FE41E7DE729E5961DB8D634D85D69E3682ACE37317D0C5078A9000BF',
        'MSDOS.SYS': '09CD823F8817C87406FBFC3AAB49E39421E3EA90F815FF6D934A586AEEB56DCB',
        'COMMAND.COM': '1619D4E38E14CA649818A7BE9C15D181964FF8D59693CB5A7D98FFDE9A1811A7'
    }],
    ['622', dos622],
    ...familyMedia.map(([, label, hashes]) => [label.slice(1), hashes])
]);

// Share only the runtime package. Each version boots its own writable disk.
export const remounts = ['330', '710'];
export const dosCases = {
    remount: remounts,
    applications: familyMedia.map(([, label]) => label.slice(1)).filter(v => !remounts.includes(v)),
    ownership: ['622'],
    recovery: ['recovery'],
    policy: ['policy'],
    dosonly: ['dosonly']
};
export const dosJourneys = Object.keys(dosCases);
