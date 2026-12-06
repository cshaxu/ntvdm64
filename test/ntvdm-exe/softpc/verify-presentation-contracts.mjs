import assert from 'node:assert/strict';
import path from 'node:path';
import { buildFixture, freshEvidence, repo, runOwned } from '../../observation/fixture-process.mjs';

const options = new Map();
const args = process.argv.slice(2);
for (let i = 0; i < args.length; i += 2) {
    const option = args[i].toLowerCase().replace(/^-+/, '').replaceAll('-', '');
    assert(['outputroot', 'kind'].includes(option) && args[i + 1] && !options.has(option), 'Invalid option: ' + args[i]);
    options.set(option, args[i + 1]);
}
const kind = (options.get('kind') ?? 'all').toLowerCase();
assert(['all', 'font', 'startup'].includes(kind), 'Expected --kind all, font or startup');
assert(options.has('outputroot'), 'Expected --output-root <fresh-build-path>');
const output = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, options.get('outputroot'))]);
const build = await buildFixture(['x86', 'presentation-contract-' + kind], {
    stdout: path.join(output, 'build.log'), stderr: path.join(output, 'build.err')
});
assert.equal(build.exit, 0, 'Presentation fixture build failed');
for (const contract of kind === 'all' ? ['font', 'startup'] : [kind]) {
    for (const testCase of ['fixed', 'regression-control']) {
        const name = contract + '-' + testCase;
        const result = await runOwned(path.join(repo, 'build/.ninja/fixtures-x86', 'presentation-' + name + '.exe'), [], {
            cwd: output, stdout: path.join(output, name + '.txt'), stderr: path.join(output, name + '.err'), timeout: 10000
        });
        assert.equal(result.exit, testCase === 'fixed' ? 0 : 1, 'Unexpected ' + name + ' exit');
        console.log('PASS ' + contract + ' ' + testCase + ' expected exit=' + result.exit);
    }
}
