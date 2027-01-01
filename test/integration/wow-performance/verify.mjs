import assert from 'node:assert/strict';
import { spawnSync } from '../../support/integration-process.mjs';
import fs from 'node:fs';
import path from 'node:path';
import { copyTestMedia, prepareTestMedia } from '../../support/test-media.mjs';
import { setTimeout as delay } from 'node:timers/promises';
import { buildOwnedPath, fixtureOptions, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';
import { runtimePackageUsers, saveRuntimeManifest, withPhysicalRuntimeStage } from '../observation/runtime-package.mjs';
import { pixelCosts } from './pixel-cost.mjs';

const switches = new Set();
const args = process.argv.slice(2).filter(arg => {
    const key = arg.toLowerCase();
    if (!['--visible', '-visible', '--no-capture', '-nocapture', '--pixels'].includes(key)) return true;
    switches.add(key.replaceAll('-', ''));
    return false;
});
const { Case, Tag = Case ? 'first' : 'acceptance', Rounds = '1', PackageRoot, BuildRoot, Opening,
    Observer = path.join(repo, 'build/.ninja/fixtures-x64/console-startup-observer.exe') } =
    fixtureOptions(['PackageRoot', 'BuildRoot'], ['Case', 'Tag', 'Rounds', 'Observer', 'Opening'], args);
const pixels = switches.delete('pixels');
if (pixels) assert(['post','settled'].includes(Opening), 'Pixel diagnostics require post or settled');
if (Opening) assert(Case === 'sol' && !switches.size && ['post','settled','delay','sample','pre'].includes(Opening));
const cases = ['sol', 'custom', 'scores'];
assert(!Case || cases.includes(Case), 'Select sol, custom, or scores');
assert(/^[a-z0-9_-]+$/i.test(Tag), 'Expected a single safe tag');
assert(/^\d+$/.test(Rounds) && Number(Rounds) >= 1 && Number(Rounds) <= 32, 'Expected 1 to 32 rounds');
const root = fs.realpathSync(BuildRoot);
assert.equal(buildOwnedPath(root).toLowerCase(), root.toLowerCase(), 'Performance build must be build-owned');
const observer = fs.realpathSync(Observer);
const timeline = fs.realpathSync(path.join(root, 'timeline-probe.exe'));
const packageRoot = fs.realpathSync(PackageRoot);
if (pixels) {
    buildOwnedPath(packageRoot);
    assert.equal(fs.readFileSync(path.join(packageRoot, '../prepared.txt'), 'utf8').trim(),
        'CMD diagnostic inputs prepared; not a published package.');
    assert(!fs.existsSync(path.join(packageRoot, 'product-system32-manifest.json')), 'Expected diagnostic package');
    assert(fs.statSync(path.join(packageRoot, 'system32/WOW32.DLL.map')).size > 0);
}
const visible = !Case || switches.has('visible');
assert(visible || Number(Rounds) <= 12, 'Private timeline supports up to 12 rounds');
const chosen = Case ? [Case] : cases;
const outputs = chosen.map(item => path.join(root, 'acceptance-' + item + '-' + Tag));
assert(outputs.every(out => !fs.existsSync(out)), 'Use a fresh output tag');
const runs = [];
for (const [index, item] of chosen.entries()) {
    const out = outputs[index];
    fs.mkdirSync(out);
    if (!index) prepareTestMedia(['WIN16'], out);
    const at = name => path.join(out, name);
    let error;
    try {
        const checked = spawnSync(observer, ['--environment-check', visible ? '2' : '1', at('environment.txt')],
            { timeout: 10000 });
        if (checked.error) throw checked.error;
        assert.notEqual(checked.status, 42, 'ENVIRONMENT_BLOCKED: ' + at('environment.txt'));
        assert.equal(checked.status, 0, 'Performance environment preflight failed');
        fs.mkdirSync(at('frames'));
        await withPhysicalRuntimeStage(packageRoot, observer, (stage, bin) => replay(item, at, stage, bin), {
            retireOwnedUsers: true
        });
        if (pixels) writeJson(at('pixel-cost.json'),
            pixelCosts(fs.readFileSync(at('pixels.bin')),fs.readFileSync(at('probe.txt'),'utf8')));
    } catch (failure) {
        error = failure;
        fs.writeFileSync(at('error.txt'), (error.stack ?? String(error)) + '\n');
    }
    const exit = Number(Boolean(error));
    fs.writeFileSync(at('exit.txt'), String(exit) + '\n');
    runs.push({ case: item, exit, output: out });
    if (!Case) writeJson(path.join(root, 'runs-' + Tag + '.json'), runs);
    if (error) throw error;
}

async function replay(item, at, stage, bin) {
    fs.writeFileSync(at('runtime.txt'), stage + '\n');
    if (pixels) {
        const wow = path.join(bin, 'WOW32.DLL');
        const identity = hashFile(path.join(bin, 'ntsrv.exe'));
        assert.equal(identity, hashFile(path.join(packageRoot, 'system32/ntsrv.exe')), 'Diagnostic NTSRV changed');
        const sha256 = hashFile(wow);
        assert.equal(sha256, hashFile(path.join(packageRoot, 'system32/WOW32.DLL')));
        writeJson(at('diagnostic.json'), { packageRoot, identity, sha256, Opening });
    } else saveRuntimeManifest(stage, at('manifest.json'));
    const name = item === 'sol' ? 'SOL.EXE' : 'WINMINE.EXE';
    copyTestMedia('WIN16', stage, [name]);
    const env = Object.fromEntries(Object.entries(process.env).filter(([name]) =>
        !/^(?:PATH|TEMP|TMP|RESEARCH_.*_RVA|RESEARCH_VISIBLE|RESEARCH_NO_CAPTURE|MVDM_OBSERVER_PRIVATE_DESKTOP|MVDM_WOW_WINDOW_TRACE_PATH|MVDM_WOW_DIALOG_PROCEDURE_TRACE_PATH|MVDM_WOW_DIALOG_CREATE_TRACE_PATH|MVDM_WOW_CALLPROC_TRACE_PATH|MVDM_SOL_SAMPLE_PC)$/i.test(name)));
    Object.assign(env, {
        TEMP: stage, TMP: stage, PATH: bin + ';' + process.env.PATH,
        RESEARCH_ENTRY_DEMAND: at('entry-demand.txt'), MVDM_WOW_SOL_OPTIONS_NO_DEBUG: '1',
        MVDM_WOW_SOL_DIALOG_WAIT_MS: '30000', RESEARCH_GEOMETRY: '1', MVDM_SOL_PROFILE_CLOCK: '1',
        RESEARCH_CASE: item, RESEARCH_ROUNDS: Rounds, RESEARCH_FRAMES: at('frames'), RESEARCH_TRACE: at('trace.txt')
    });
    for (const key of Object.keys(env)) if (/^(RESEARCH_OPENING|WOW_PIXEL_FILE)$/i.test(key)) delete env[key];
    if (pixels) env.WOW_PIXEL_FILE = at('pixels.bin');
    if (Opening) {
        env.RESEARCH_OPENING = Opening;
        if (Opening === 'sample' || Opening === 'pre') env.MVDM_SOL_SAMPLE_PC = '1';
    }
    if (switches.has('nocapture')) env.RESEARCH_NO_CAPTURE = '1';
    if (!visible) {
        await probe([stage, at('probe.txt')]);
        if (pixels) assert(fs.statSync(at('pixels.bin')).size > 0, 'Empty pixel trace');
        return;
    }
    env.RESEARCH_VISIBLE = '1';
    const guest = path.join(stage, name);
    assert(fs.statSync(guest).isFile(), 'Missing staged Win16 program');
    const observable = path.join(bin, 'ntvdm.exe');
    const cancel = new AbortController();
    let stopped = false;
    const running = runOwned(observer, [path.join(bin, 'run16.exe'), stage, at('observer.txt'), '--wait', guest,
        '--observation-timeout-ms', '180000'], {
        env, cwd: stage, stdout: at('observer.stdout'), timeout: 185000, signal: cancel.signal
    }).then(receipt => ({ receipt }), error => ({ error })).finally(() => { stopped = true; });
    try {
        const deadline = Date.now() + 15000;
        let worker;
        while (!worker && !stopped && Date.now() < deadline) {
            const rows = runtimePackageUsers(observer, stage).split(/\r?\n/).map(line => line.split('\t'))
                .filter(([, image]) => image?.toLowerCase() === observable.toLowerCase());
            assert(rows.length <= 1, 'Expected one owned performance worker');
            worker = rows[0]?.[0];
            if (!worker) await delay(50);
        }
        assert(worker, 'Owned performance worker not found');
        await probe(['attach-pid', worker, at('probe.txt'), Rounds]);
        const launcher = await Promise.race([running, delay(20000, null, { ref: false })]);
        assert(launcher, 'Launcher failed to finish');
        if (launcher.error) throw launcher.error;
        fs.writeFileSync(at('observer-exit.txt'), String(launcher.receipt.exit) + '\n');
        assert.equal(launcher.receipt.exit, 0, 'Observer failed');
    } finally {
        if (!stopped) cancel.abort();
        await running;
    }

    async function probe(command) {
        const receipt = await runOwned(timeline, command, { env, cwd: root, stdout: at('probe.stdout'), timeout: 180000 });
        fs.writeFileSync(at('probe-exit.txt'), String(receipt.exit) + '\n');
        assert.equal(receipt.exit, 0, 'Timeline probe failed');
        if (Opening) {
            const log = fs.readFileSync(at('probe.txt'), 'utf8');
            assert.equal(log.split('OPENING children=13').length - 1,
                Number(Rounds), 'Opening requires the detail build and complete SOL controls');
            assert.equal(log.split('TIMELINE phase=main_settled ').length - 1, Number(Opening === 'settled'));
        }
    }
}
