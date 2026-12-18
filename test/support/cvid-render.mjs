import { cmake } from './cmake.mjs';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../../', import.meta.url));

export function renderCvid(variant, out) {
    execFileSync(cmake, ['-DINPUT=src/mvdm-templates/' + variant + '/cvidc',
        '-DOUTPUT=' + out, '-P', 'tools/mvdm-templates/render.cmake'], { cwd: root });
}

export function temporaryCvid(variant, cleanup) {
    const build = path.join(root, 'build');
    fs.mkdirSync(build, { recursive: true });
    const out = fs.mkdtempSync(path.join(build, 'cvid-render-'));
    cleanup(() => fs.rmSync(out, { recursive: true, force: true }));
    renderCvid(variant, out);
    return out;
}
