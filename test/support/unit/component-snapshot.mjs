import fs from 'node:fs';
import path from 'node:path';
import { componentSources } from '../../../tools/audit/verify-component-symmetry.mjs';

export const snapshot = await componentSources();
export const integrationRoot = path.resolve(import.meta.dirname, '../../integration');
export const scripts = fs.readdirSync(integrationRoot, {recursive:true})
    .filter(file => /\.(?:[ch]|[cm]?js)$/i.test(file)).sort();
