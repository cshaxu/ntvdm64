import { familyMedia } from '../boot-media/kernels.mjs';

// Share only the runtime package. Each version boots its own writable disk.
export const remounts = ['330', '710'];
export const dosCases = {
    remount: remounts,
    applications: familyMedia.map(([, label]) => label.slice(1)).filter(v => !remounts.includes(v)),
    ownership: ['622'],
    recovery: ['recovery'],
    policy: ['policy']
};
export const dosJourneys = Object.keys(dosCases);
