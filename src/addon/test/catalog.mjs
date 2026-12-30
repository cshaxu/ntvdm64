import path from 'node:path';
import fs from 'node:fs';
import observation from './dos/observation/inputs.mjs';
import windows from './win16/ntvdm64-386/inputs.mjs';
import probes from './win16/probes.mjs';
import { inputs as host } from './host/inputs.mjs';

const root = import.meta.dirname;
export const inputs = { ...host, ...observation, ...windows, ...probes };
for (const dir of ['dos', 'dos/vdmboot']) {
    for (const name of fs.readdirSync(path.join(root, dir)).filter(name => name.endsWith('.asm')))
        inputs[name.slice(0, -4).toUpperCase() + '.COM'] = [dir + '/' + name, '-I', root + '/' + dir + '/'];
}

export function imagePath(name) {
    if (name.startsWith('host/')) return name;
    return (name.endsWith('.COM') ? 'dos/' : 'win16/') + name;
}
