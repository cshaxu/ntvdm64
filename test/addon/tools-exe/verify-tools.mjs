import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { hashFile, repo } from '../../support/fixture-process.mjs';
import { toolFiles, toolSession } from './files.mjs';
import { winlogo } from './winlogo/verify.mjs';
import { locale } from './locale/verify.mjs';
import { cab } from './cab/verify.mjs';
import { formats } from './verify-formats.mjs';
import { iniChecks } from './ini/verify.mjs';
import { registry } from './reg/verify-layout.mjs';
import { utilities } from './verify-patch-utilities.mjs';
import { winpath } from './winpath/verify-win95-relocation.mjs';

export async function verifyAddonTools(samples, signal, pipe) {
    const images = new Map();
    function provider(id) {
        if (!images.has(id)) {
            const file = exe(id), module = path.resolve(path.dirname(file), '..', id + '-vector.dll');
            assert(fs.statSync(file).isFile() && fs.statSync(module).isFile(), 'Missing tool input: ' + id);
            images.set(id, pipe ? null : {id, sha256:hashFile(file), moduleSha256:hashFile(module)});
        }
        return images.get(id);
    }
    const cases = [];
    const session = toolSession(signal);
    const exe = name => path.join(repo, 'build/.ninja/addon', name, name + '.exe');
    async function verify(name, providers, check, args, outputOption) {
        const inputs = providers.map(provider);
        const reportRoot = path.join(samples, name);
        const started = performance.now();
        // The group deadline also bounds per-vector watchdogs in the test drivers.
        function remaining(limit = 90000) {
            const left = Math.ceil(90000 - (performance.now() - started));
            assert(left > 0, name + ' group timeout');
            return Math.min(limit, left);
        }
        let details;
        try {
            details = await check(outputOption ? [...args, outputOption, reportRoot] : args, remaining, toolFiles(true, session));
            remaining();
        } catch (cause) {
            throw new Error('Addon unit failed: ' + reportRoot, {cause});
        }
        cases.push({ name, component: 'addon', architecture: 'x64', passed: true, details,
            images: providers.map(id => id + '.exe'), elapsedMs: Math.round(performance.now() - started),
            inputs: pipe ? undefined : inputs });
    }

    try {
        await verify('winlogo', ['winlogo'], winlogo, ['--tool', exe('winlogo')], '--output');
        await verify('locale', ['locale'], locale, ['--tool', exe('locale')]);
        await verify('cab', ['cab'], cab, ['--cab', exe('cab')], '--output');
        for (const name of ['grp', 'lnk', 'pif'])
            await verify(name, [name], formats, [name, '--tool', exe(name)], '--out');
        for (const [suite, providers] of Object.entries({ 'pif-root': ['pif'], 'pif-hash': ['pif', 'hash'], szdd: ['szdd'] })) {
            await verify(suite, providers, utilities,
                ['--suite', suite, '--pif', exe('pif'), '--hash', exe('hash'), '--szdd', exe('szdd')], '--build-root');
        }
        await verify('ini', ['ini'], iniChecks, ['--tool', exe('ini')], '--out');
        await verify('reg-shared-values', ['reg'], registry,
            ['shared', '--reg', exe('reg')], '--out');
        await verify('reg-creg', ['reg'], registry,
            ['creg', '--reg', exe('reg')], '--out');
        await verify('winpath', ['winpath'], winpath,
            ['--tool', exe('winpath')], '--output-root');
    } finally { await session.close(); }
    return cases;
}
