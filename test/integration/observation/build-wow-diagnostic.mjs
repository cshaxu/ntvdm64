import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { cmdLine, fixtureOptions, freshEvidence, hashFile, repo, runOwned, writeJson } from '../../support/fixture-process.mjs';

const { Kind, BuildRoot, OutputRoot, ProviderBuildRoot } = fixtureOptions(['Kind'], ['BuildRoot', 'OutputRoot', 'ProviderBuildRoot']);
const observation = 'test/integration/observation/';
const wow = 'src/mvdm-host/wow32/';
const mapAndLibrary = [['WOW32.map', 'diagnostic.map'], ['WOW32.lib', 'diagnostic.lib']];
const attach = { copies: ['wow32.c', ...mapAndLibrary], inputs: [wow + 'wow32.c'],
    manifest: { source: 'Original selected WOW32 diagnostic copy', guestChanged: false } };
const startup = { copies: mapAndLibrary, objects: true };
const flavors = {
    'window-sizing': {},
    'callback-abort': {
        copies: ['WOW32.map', 'WOW32.lib'], objects: true,
        inputs: [observation + 'wow_callback_abort_provider.c', wow + 'wcall16.c'],
        manifest: { target: 'SHLPROBE', fault: 'actual CallBack16 resolver Preparation/Returned' }
    },
    'common-return': {
        copies: ['wow_user_task_lifecycle.c', 'wow_user_thunk_scope.c', ...mapAndLibrary],
        inputs: ['src/compat/wow_user_task_lifecycle.c', 'src/compat/wow_user_thunk_scope.c'],
        manifest: { source: 'Two project-owned exact copies with failure-only observation', guestChanged: false }
    },
    'attach-failure': { ...attach, manifest: { ...attach.manifest, failureMode: 'AttachFailure' } },
    'missing-init': { ...attach, copies: [...attach.copies, 'diagnostic.def'], manifest: { ...attach.manifest, failureMode: 'MissingInit' } },
    'message-transaction': {
        copies: ['WOW32.map', 'WOW32.lib', 'message_original_owner.c'], objects: true,
        inputs: [observation + 'wow_message_transaction_provider.c'],
        manifest: { target: 'MSGSEND', fault: 'original message callback BeforeCallback/AfterCallback', control: false }
    },
    'startup-failure': {
        ...startup, inputs: [observation + 'wow_startup_failure_provider.c'],
        manifest: { target: 'GENPROBE', fault: 'second original InitTask allocation' }
    },
    'shell-exception': {
        ...startup, inputs: [observation + 'wow_shell_exception_provider.c'],
        manifest: { target: 'SHLPROBE', fault: 'exception after original Shell callback return' }
    }
};
const kinds = Kind === 'all' ? Object.keys(flavors) : [Kind];
assert(kinds.every(kind => Object.hasOwn(flavors, kind)), 'Unknown WOW diagnostic build kind');
assert(Boolean(BuildRoot) !== Boolean(OutputRoot), 'Supply one of BuildRoot or OutputRoot');
const providerDefault = path.join(repo, 'build/.ninja/msvc-x86-release/wow32');
const provider = fs.realpathSync(ProviderBuildRoot ?? providerDefault);
const relative = path.relative(fs.realpathSync(path.join(repo, 'build')), provider);
assert(relative && !path.isAbsolute(relative) && relative.split(path.sep)[0] !== '..', 'Provider must be inside the worktree build tree');
assert(!kinds.includes('window-sizing') || provider.toLowerCase() === fs.realpathSync(providerDefault).toLowerCase(),
    'Window-sizing uses the canonical provider cache');
assert(fs.statSync(path.join(provider, 'CMakeCache.txt')).isFile(), 'Provider build cache required');
const normalImage = path.join(provider, 'wow32.dll');
const normal = hashFile(normalImage);
const output = freshEvidence('OutputRoot', ['--output-root', OutputRoot ?? BuildRoot]);
const results = [];
for (const kind of kinds) {
    const root = Kind === 'all' ? path.join(output, kind) : output;
    if (root !== output) fs.mkdirSync(root);
    const spec = flavors[kind];
    const builder = path.join(repo, 'tools/build-fixtures.cmd');
    const inputs = ['x86', 'wow-' + kind, ...(kind === 'window-sizing' ? [] : [provider])];
    const line = cmdLine(builder, inputs);
    const timeout = 180000;
    try {
        const built = await runOwned(process.env.ComSpec || 'cmd.exe', ['/d', '/v:off', '/s', '/c', line], {
            windowsVerbatimArguments: true, stdout: path.join(root, 'build.stdout'), stderr: path.join(root, 'build.stderr'), timeout
        });
        writeJson(path.join(root, 'build.owner.json'), { ...built, command: line, timeoutSeconds: timeout / 1000 });
        fs.writeFileSync(path.join(root, 'build.exit'), String(built.exit) + '\n');
        assert.equal(built.exit, 0, kind + ' diagnostic build failed');
        assert.equal(hashFile(normalImage), normal, 'Normal WOW provider changed');
        const cache = path.join(provider, 'diagnostics', kind);
        const copied = [];
        for (const item of ['WOW32.DLL', ...(spec.copies ?? [])]) {
            const [source, target] = typeof item === 'string' ? [item, item] : item;
            const destination = path.join(root, target);
            fs.copyFileSync(path.join(cache, source), destination, fs.constants.COPYFILE_EXCL);
            copied.push(destination);
        }
        const objects = spec.objects ? fs.readFileSync(path.join(cache, 'objects.txt'), 'utf8').split(/\r?\n/).filter(Boolean) : [];
        const hashes = [fileURLToPath(import.meta.url), path.join(provider, 'build.ninja'), normalImage,
            ...(spec.inputs ?? []).map(file => path.join(repo, file)), ...objects, ...copied]
            .map(file => ({ Path: file, Hash: hashFile(file) }));
        writeJson(path.join(root, 'inputs.json'), hashes);
        const sha256 = hashFile(copied[0]);
        const manifest = { kind: 'diagnostic-only', publishable: false, started: built.started, exit: 0, sha256,
            normalProvider: normal, diagnosticProvider: sha256, ...spec.manifest };
        writeJson(path.join(root, kind === 'window-sizing' ? 'manifest.json' : spec.objects ? 'diagnostic-manifest.json' : 'result.json'), manifest);
        fs.writeFileSync(path.join(root, 'exit.txt'), '0\n');
        results.push({ diagnostic: kind, sha256, normalProvider: normal, publishable: false, exit: 0 });
        console.log('PASS WOW diagnostic build ' + kind);
    } catch (error) {
        fs.writeFileSync(path.join(root, 'failure.txt'), error.stack + '\n');
        fs.writeFileSync(path.join(root, 'exit.txt'), '1\n');
        throw error;
    }
}
if (Kind === 'all') writeJson(path.join(output, 'result.json'), results);
