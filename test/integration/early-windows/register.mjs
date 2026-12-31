import { withScratchDirectory } from '../../support/fixture-process.mjs';
import { gateProgress } from '../../support/gate-budget.mjs';
import path from 'node:path';
import fs from 'node:fs';
import os from 'node:os';
import { moduleClosure, toolIdentity, inputProofKey, loadProof, invalidateProof, saveProof } from '../../support/proof.mjs';

// Only the synthetic RUN16 fixture is reusable. The primary lease extracts
// fresh media and supplies the exact sample before it patches the real kit.
function scriptKey(domain, v, work, sample, nodeExe) {
    const {env} = process;
    const system = path.join(env.SystemRoot, 'System32');
    const environment = Object.fromEntries(Object.keys(env).sort().filter(k =>
        /^(ComSpec|SystemRoot|WinDir|Path|PathExt|TEMP|TMP|TMPDIR|RUN16|COPYCMD|NoDefaultCurrentDirectoryInExePath|NODE_.*)$/i.test(k)
    ).map(k => [k, env[k]]));
    const {type,bsize} = fs.statfsSync(work);
    const view = new Map();
    const tools = [nodeExe, env.ComSpec, path.join(system,'fc.exe'), path.join(system,'where.exe')];
    return inputProofKey(domain, [v,work,process.cwd(),os.version(),os.release(),os.userInfo().username,
        fs.statSync(work).dev,type,bsize,environment,tools.map(toolIdentity)], [
        ...moduleClosure([import.meta.filename, path.join(import.meta.dirname,'setup-contracts.mjs'),
            path.join(import.meta.dirname,'media.mjs')], [], view),
        'test.ini', 'tools/audit/Invoke-ProductVerification.mjs',
        'tools/win'+v+'-setup', 'tools/common/ph16hlpr.cmd','assets/setups/ewin'+v+'.zip',
        ...['MOUSE.DRV','PEHOOK16.EXE','PIF.EXE','HASH.EXE','INI.EXE','SETVER.EXE'].map(f=>'assets/release/'+f),
        ...sample
    ], view);
}

export function register({ setupGate: gate, join, node, nodeExe, markCold, integration, sourceArgs, report }) {
    return join(['101', '203'].map(v => {
        const name = 'win' + v + '-ntdos';
        return gate(name, lease => withScratchDirectory('setup' + v, async work => {
            const ready = Promise.withResolvers(), media = Promise.withResolvers();
            const launch = (mode, options) => {
                if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',v,mode,'start ms',Date.now());
                return node(integration + 'early-windows/desktop.mjs', [
                    ...sourceArgs, '--version', v, '--work-root', work, '--mode', mode,
                    '--output-root', report(name + '-' + mode)
                ], { timeout: 300000, ...options });
            };
            function handoff(event, stage) {
                return gateProgress(event, () => {
                    if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',v,event,'received ms',Date.now());
                    stage.resolve();
                });
            }
            const inputs = handoff('media-ready', media);
            const desktop = handoff('installed', ready);
            const primary = lease(() => launch('install', {onOutput(data) {
                inputs.onOutput(data);
                desktop.onOutput(data);
            }}), 'desktop');
            for (const stage of [media, ready])
                primary.then(() => stage.reject(Error('Missing installation handoff')), stage.reject);
            await join([primary, ready.promise.then(() => lease(() => launch('deny'), 'deny')),
                media.promise.then(() => lease(async () => {
                    if (process.env.NTVDM_TRACE_ENTRY) console.log('handoff',v,'scripts start ms',Date.now());
                    const domain = 'early-windows/scripts/' + v;
                    const dir = path.join(work, 'r');
                    const mediaRoot = path.join(work, 'm');
                    const sample = fs.readdirSync(mediaRoot).sort().map(f => path.join(mediaRoot,f));
                    const keyForInputs = () => {
                        try { return scriptKey(domain, v, work, sample, nodeExe); }
                        catch (error) { console.warn('Unresolved script inputs', v, error.message); }
                    };
                    const key = keyForInputs();
                    if (key && loadProof(key) === v) return console.log('REUSE',domain);
                    markCold('L3');
                    invalidateProof(domain);
                    console.log('EXECUTE',domain);
                    try {
                        await node(integration + 'early-windows/setup-contracts.mjs', [
                            '--version', v, '--build-root', dir
                        ]);
                        if (key && key === keyForInputs()) saveProof(key, v);
                    } catch (error) {
                        if (fs.existsSync(dir)) fs.renameSync(dir, report(name + '-setup'));
                        throw error;
                    }
                }, 'scripts'))
            ]);
        }), { group: true });
    }));
}
