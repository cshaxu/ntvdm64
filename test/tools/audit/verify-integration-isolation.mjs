import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import { snapshot } from '../../support/unit/component-snapshot.mjs';

// Enumerate independently so a missing source in the shared inventory fails closed.
test('integration scripts launch helpers only through isolated test support', () => {
    const root = path.resolve(import.meta.dirname, '../../integration');
    const scripts = fs.readdirSync(root, { recursive: true });
    const reportFile = /\.(?:input-|frame\.txt|txt\.screen)|basic\.screen|windowed-prompt\.txt|['"]select-['"]\s*\+.*\.txt/iu;
    for (const name of ['allow.input-2.txt', 'install.txt.screen', 'basic.screen'])
        assert.match(name, reportFile);
    for (const name of ['input.dat', 'WINDOWS.INI', 'select.txt'])
        assert.doesNotMatch(name, reportFile);
    const dispatcher = '../../tools/audit/Invoke-ProductVerification.mjs';
    for (const file of [...scripts, dispatcher, '../support/fixture-process.mjs']) {
        if (!/\.(?:[ch]|[cm]?js)$/i.test(file)) continue;
        const source = snapshot.get(path.posix.join('test/integration', file.replaceAll('\\','/')));
        assert.equal(typeof source, 'string', file);
        // LOGO.BMP is an explicit WINLOGO conversion output, never a screenshot.
        const code = file.replaceAll('\\','/') === 'dos/tools.mjs' ? source.replace("'LOGO.BMP'", '') : source;
        assert.doesNotMatch(code, /\.(?:bmp\b|png\b|ppm\b|dib\.bin|cells['"]|cells\x60)|frames\.json|pixels\.bin['"]\s*,\s*(?:actual|frame)/i, file);
        if (!/\.[cm]?js$/i.test(file)) continue;
        const relative = file.replaceAll('\\','/');
        if (/^(?:observation|early-windows|l4|ntvdm64-386|vdmboot)\//.test(relative))
            assert.doesNotMatch(code, reportFile, file);
        if (relative === 'dos/user-shell.mjs')
            assert.doesNotMatch(code, /\.console\.txt/i, file);
        if (relative.startsWith('win16/'))
            assert.doesNotMatch(code, /(?:custom|(?:calc-)?launcher|native)\.txt|\.launch['"]|out\([^)]*\+\s*['"]\.txt/i, file);
        if (['boot-media/register-shared.mjs','ntvdm64-386/windowed-editors.mjs','vdmboot/win9x-editors.mjs'].includes(relative))
            assert.doesNotMatch(code, /levels\.(?:log|err)|audio-ready\.txt|(?:continuity|process|boot-timings|fullscreen|audio-inputs|editor-result)\.json/i, file);
        const owner = file.split(path.sep)[0];
        for (const [, specifier] of source.matchAll(/(?:from\s+|import\s*\(?\s*)['"](\.[^'"]+)['"]/g)) {
            const target = path.relative(root, path.resolve(root, path.dirname(file), specifier)).split(path.sep)[0];
            if (['dos', 'win16', 'early-windows', 'l4', 'vdmboot'].includes(target))
                assert.equal(owner, target, file + ' imports private ' + target + ' scenario');
        }
        if (['dos', 'win16', 'early-windows', 'l4'].includes(owner)) {
            assert.doesNotMatch(source, /\b(?:stdout|stderr)\s*:\s*(?!['"]pipe['"])|\.bmp\.gz|starts\.json/, file);
            if (file.replaceAll('\\','/') !== 'l4/image.mjs')
                assert.doesNotMatch(source, /\bwriteJson\s*\(|(?:copyFile|writeFile|mkdir)Sync\([^\n]*(?:\.json|\.stdout|\.stderr|\.log)['"]/, file);
        }
        if (owner === 'win16') assert.doesNotMatch(source, /--trace-json|\bcheckCarrier\b/, file + ' must leave NTVWM tracing to L1');
        assert.doesNotMatch(source, /['"`](?:node:)?child_process['"`]/, file + ' must use integration-process.mjs');
        assert.doesNotMatch(source, /windowsHide\s*:/, file + ' must use the shared startup policy');
        assert.doesNotMatch(source, /MVDM_OBSERVER_(?:PRIVATE_DESKTOP|OWN_JOB|STARTUP_SHOW)['"]?\s*(?::|=(?!=))/,
            file + ' must use the shared observer settings');
    }
});
