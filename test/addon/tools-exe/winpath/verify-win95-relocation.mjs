import assert from 'node:assert/strict';
import { toolFiles } from '../files.mjs';
import path from 'node:path';
import { fixtureOptions, repo } from '../../../support/fixture-process.mjs';
import { cliCases } from '../cli.mjs';

export async function winpath(argv, remaining, files = toolFiles(false)) {
    const { fs, freshEvidence } = files;
    const { OutputRoot, Tool } = fixtureOptions(['OutputRoot', 'Tool'], [], argv);
    const out = freshEvidence('OutputRoot', ['--output-root', path.resolve(repo, OutputRoot)]);
    const tool = fs.realpathSync(Tool);
    const input = path.join(out, 'text.input'), output = path.join(out, 'text.output');
    const text = ';!%&<>\r\n\r\npath=o:\\old\\SYSTEM\nother=O:\\OLDSUFFIX\r\n\xff\0o:\\OLD';
    fs.writeFileSync(input, text, 'latin1');
    const expected = Buffer.from(text.replace(/O:\\OLD/gi, 'Q:\\LongerRoot'), 'latin1');
    const missing = path.join(out, 'missing'), invalid = path.join(out, 'invalid-output');
    const commands = [
        {name:'literal-text', args:['replace-text', input, output, 'O:\\OLD', 'Q:\\LongerRoot'], code:0},
        {name:'missing-input', args:['replace-text', missing, invalid, 'O:\\OLD', 'Q:\\NEW'], code:1}
    ];
    function discover(name, text, code = 0, group = 'MAIN', cp, version = '31') {
        const fixture = path.join(out, name);
        fs.mkdirSync(fixture);
        fs.writeFileSync(path.join(fixture, group + '.GRP'), '');
        if (text) fs.writeFileSync(path.join(fixture, 'PROGMAN.INI'), text);
        const args = ['discover',version,fixture];
        if (cp) args.push('--codepage',cp);
        commands.push({name:'discover-' + name, args, code});
    }
    discover('fixture', '[Groups]\r\nGroup1=O:\\OLD\\MAIN.GRP\r\n');
    discover('comments', ';Group0=O:\\STALE\\MAIN.GRP\r[Groups]\nbroken\nGroup1=O:\\OLD\\MAIN.GRP\r\n');
    discover('quoted', ' Group1 = "O:\\OLD\\MAIN.GRP" \r\n\0Group3=O:\\OTHER\\MAIN.GRP');
    discover('repeat', 'A=O:\\OLD\\MAIN.GRP;note\nB=o:\\old\\MAIN.GRP');
    discover('conflict', 'A=O:\\OLD\\MAIN.GRP\nB=O:\\OTHER\\MAIN.GRP', 2);
    for (const [cp, name, bytes] of [['932', '\u30bd', '835c'], ['936', '\u6d4b\u8bd5', 'b2e2cad4']]) {
        const text = Buffer.concat([Buffer.from('Group=O:\\OLD\\'), Buffer.from(bytes, 'hex'), Buffer.from('.GRP')]);
        discover(cp, text, 0, name, cp);
    }
    discover('missing', null, 2);
    discover('bad-trail', Buffer.from('Group=O:\\OLD\x810\\MAIN.GRP', 'latin1'), 2, 'MAIN', '932');
    discover('bad-codepage', null, 64, 'MAIN', '65536');
    discover('win30', 'Group=O:\\OLD\\MAIN.GRP', 0, 'MAIN', '1252', '30');
    discover('win32', 'Group=O:\\OLD\\MAIN.GRP', 0, 'MAIN', '936', '32');
    await cliCases(tool, commands, remaining, 30000, files);
    assert.deepEqual(fs.readFileSync(output), expected);
    assert(!fs.existsSync(invalid));
    const preserve = {name:'preserve-output', args:['replace-text', missing, output, 'O:\\OLD', 'Q:\\NEW'], code:1};
    await cliCases(tool, [preserve], remaining, 30000, files);
    assert.deepEqual(fs.readFileSync(output), expected);
    const cases = [...commands, preserve].map(({name, args, code, result: {exit, stdout, stderr}}) => {
        assert.equal(exit, code, 'Unexpected tool result: ' + name + '\n' + stdout + stderr);
        if (!code && args[0] === 'discover') assert.match(stdout, /^OLD_ROOT=O:\\OLD\r?$/m);
        return {name, exit};
    });
    console.log('PASS WINPATH literal relocation, discovery and refusal controls');
    return { result: 'pass', cases };
}
