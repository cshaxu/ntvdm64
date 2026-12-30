import path from 'node:path';
import { repo } from '../../support/fixture-process.mjs';

export const win16Image = name => path.join(repo, 'assets/test/win16', name.toUpperCase());
