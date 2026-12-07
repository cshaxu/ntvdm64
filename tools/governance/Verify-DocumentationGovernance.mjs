import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const rules = ['DOCUMENT.md', 'EXECUTION.md', 'ARCHITECTURE.md', 'CODING.md'];
const design = ['GOAL.md', 'ARCHITECTURE.md', 'CODING.md', 'UI.md', 'ROADMAP.md'];
const states = ['CURRENT.md', 'QUEUE.md', 'TODO.md'];
const directories = ['design', 'etc', 'history', 'proposals', 'rules', 'states'];
const titles = {
    'README.md': 'Documentation Guide',
    'rules/ARCHITECTURE.md': 'Architecture Rules',
    'rules/CODING.md': 'Coding Rules',
    'rules/DOCUMENT.md': 'Documentation Rules',
    'rules/EXECUTION.md': 'Execution Rules',
    'design/ARCHITECTURE.md': 'System Architecture',
    'design/CODING.md': 'Source Layout',
    'design/GOAL.md': 'Project Goal',
    'design/ROADMAP.md': 'Roadmap',
    'design/UI.md': 'Product UX',
    'states/CURRENT.md': 'Project Status',
    'states/QUEUE.md': 'Queue',
    'states/TODO.md': 'Debt Ledger'
};
const sections = {
    'README.md': ['Task Reading Set', 'Daily Operation', 'Governance Gate'],
    'rules/DOCUMENT.md': ['Fixed Topology', 'Authority Roles', 'Governance Gate'],
    'rules/EXECUTION.md': ['Request Lifecycle', 'MTSP And Td', 'Evidence, Verification, And Closure']
};
const fields = [
    'Identifier Mode', 'Admission And Approval', 'Objective', 'Non-goals',
    'Reference Baseline', 'Files And ABI Surface', 'Applicable Rules', 'Verification',
    'Expected Markers', 'Asset Needs', 'Reporting Requirements', 'Stop Conditions',
    'Exit Criteria', 'Original Owner Request', 'Similar-Issue Sweep'
];
const numericPacket = /\*\*Active:\s+M\d+ T(\d+) S(\d+)(?:\*\*|\s+—)/i;
const escape = text => text.replace(/[.*+?^$(){}|[\]\\]/g, '\\$&');
const read = file => fs.readFileSync(file, 'utf8').replace(/^\uFEFF/, '');
const entries = folder => fs.readdirSync(folder, { withFileTypes: true });
const isFile = file => fs.statSync(file, { throwIfNoEntry: false })?.isFile();

function requireRule(condition, message) {
    if (!condition) throw new Error(message);
}

function exactNames(actual, expected, label) {
    requireRule(actual.map(x => x.toLowerCase()).sort().join('\n') ===
        expected.map(x => x.toLowerCase()).sort().join('\n'), label + ' has an invalid path set.');
}

function* unfencedLines(text) {
    let fenced = false;
    for (const line of text.split(/\r?\n/)) {
        if (/^\s*\x60{3}/.test(line)) fenced = !fenced;
        else if (!fenced) yield line;
    }
}

function headings(text) {
    return [...unfencedLines(text)].flatMap(line => {
        const match = /^(#{1,6})[ \t]+(.+?)\s*$/.exec(line);
        return match ? [{ level: match[1].length, text: match[2] }] : [];
    });
}

function anchor(text) {
    return text.toLowerCase().replace(/[^a-z0-9 _-]/g, '').replace(/\s+/g, '-')
        .replace(/-+/g, '-').replace(/^-|-$/g, '');
}

function* links(text) {
    for (const line of unfencedLines(text)) {
        for (const [, destination] of line.matchAll(/\[[^\]]*\]\((<[^>]+>|[^)\s]+)(?:\s+[^)]*)?\)/g)) {
            const value = destination.replace(/^<|>$/g, '');
            if (value.trim()) yield value;
        }
    }
}

function linkTarget(source, destination) {
    const hash = destination.indexOf('#');
    const relative = hash === -1 ? destination : destination.slice(0, hash);
    return {
        file: relative ? path.resolve(path.dirname(source), relative) : source,
        fragment: hash === -1 ? '' : destination.slice(hash + 1)
    };
}

function verifyLinks(files, readText = read) {
    const anchors = new Map();
    for (const source of files) {
        for (const destination of links(readText(source))) {
            if (/^(?:[a-z][a-z0-9+.-]*:|\/\/)/i.test(destination)) continue;
            const { file, fragment } = linkTarget(source, destination);
            requireRule(fs.existsSync(file), 'Markdown link in ' + source + ' targets a missing path: ' + destination);
            if (fragment.trim()) {
                requireRule(/\.md$/i.test(file), 'Markdown anchor requires a Markdown target: ' + destination);
                if (!anchors.has(file)) anchors.set(file, new Set(headings(read(file)).map(item => anchor(item.text))));
                requireRule(anchors.get(file).has(fragment.toLowerCase()),
                    'Markdown link in ' + source + ' targets a missing anchor: ' + destination);
            }
        }
    }
}

function* markdownFiles(directory) {
    for (const entry of entries(directory)) {
        const file = path.join(directory, entry.name);
        if (entry.isDirectory()) yield* markdownFiles(file);
        else if (entry.isFile() && /\.md$/i.test(entry.name)) yield file;
    }
}

function git(root, ...args) {
    const result = spawnSync('git', ['-C', root, ...args], { encoding: 'utf8', maxBuffer: 16 * 1024 * 1024 });
    if (result.error) throw result.error;
    return result.status === 0 ? result.stdout : '';
}

function continuesIntermission(status, task, subtask) {
    const match = /^\*\*No active (?:numeric )?M\/T\/S packet\.\*\* T(\d+) S(\d+) is closed\b/im.exec(status);
    return !!match && task === Number(match[1]) && subtask === Number(match[2]) + 1 &&
        new RegExp('\\bT' + task + ' remains open\\.', 'i').test(status);
}

function closedStages(name, text) {
    const record = /^m\d+-t\d+-s(\d+)(?:-|\.)/i.exec(name);
    const sections = headings(text).flatMap(({ text: title }) => {
        const match = /^S(\d+) Closure Record$/i.exec(title);
        return match ? [Number(match[1])] : [];
    });
    return record ? [Number(record[1]), ...sections] : sections;
}

function verifyNumeric(root, status, history, packet) {
    const task = Number(packet[1]);
    const subtask = Number(packet[2]);
    const closed = history.flatMap(name => {
        const match = /^m\d+-t(\d+)-/i.exec(name);
        return match ? [Number(match[1])] : [];
    });
    const latest = Math.max(0, ...closed);
    const expected = latest + 1;
    const baseline = git(root, 'show', 'HEAD:docs/states/CURRENT.md');
    const prior = numericPacket.exec(baseline);
    let admitted = false;
    if (prior) {
        const priorTask = Number(prior[1]);
        const priorSubtask = Number(prior[2]);
        admitted = priorTask > latest && ((task === priorTask && subtask >= priorSubtask) ||
            (task === priorTask + 1 && subtask === 1));
    } else if (task > latest) {
        admitted = continuesIntermission(baseline, task, subtask);
    }
    const reservation = /^\| Parallel Task Reservation \| M\d+ T(\d+);/mi.exec(status);
    if (reservation && subtask === 1 && Number(reservation[1]) === expected && task === expected + 1) admitted = true;
    const reopened = task === latest;
    const preceding = reopened ? history.filter(name => new RegExp('^m\\d+-t' + task + '-', 'i').test(name))
        .flatMap(name => closedStages(name, read(path.join(root, 'docs/history', name)))) : [];
    requireRule(admitted || (reopened ? subtask > Math.max(0, ...preceding) : task === expected && subtask >= 1),
        'New numeric packet must allocate T' + expected + ' S1, or reopen T' + latest + ' at its next S.');
    const parallel = /^\| Parallel S Reservation \| M\d+ T(\d+) S(\d+); owner-authorized independent worktree; \[[^\]]+\]\(\.\.\/etc\/evidence\/[^)]+\.md\) \|$/mi.exec(status);
    if (parallel) {
        requireRule(Number(parallel[1]) === task && Number(parallel[2]) === subtask - 1 && isFile(path.join(root, '.git')),
            'Parallel S reservation requires an independent linked worktree and its immediately preceding S.');
    }
    for (let priorS = 1; priorS < subtask; priorS++) {
        if (parallel && Number(parallel[2]) === priorS) continue;
        const closure = new RegExp('^## S' + priorS + ' Closure Record\\r?\\n([\\s\\S]*?)(?=^## |(?![\\s\\S]))', 'mi').exec(status);
        requireRule(closure && /\]\(\.\.\/etc\/evidence\/[^)]+\.md\)/i.test(closure[1]),
            'Active T' + task + ' S' + subtask + ' requires a linked S' + priorS + ' closure record.');
    }
    requireRule(/^\|\s*Candidate Proposal\s*\|[^|]*\]\(\.\.\/proposals\/[^)]+\.md\)[^|]*\|\s*$/mi.test(status),
        'New numeric packet must link its candidate proposal.');
}

function verifyStatus(root, file, history) {
    const status = read(file);
    const bytes = fs.statSync(file).size;
    requireRule(bytes <= 32768, 'docs/states/CURRENT.md exceeds its 32 KiB control-plane limit.');
    if (bytes > 16384) console.warn('docs/states/CURRENT.md exceeds its normal 16 KiB target.');
    for (const name of ['Current Work', 'Current Technical Baseline', 'Recent M0 Closures', 'Recent Governance']) {
        requireRule(status.toLowerCase().includes('## ' + name.toLowerCase()), 'states/CURRENT.md is missing ' + name);
    }
    const closure = /^## Recent M0 Closures\r?\n([\s\S]*?)(?=^## |(?![\s\S]))/mi.exec(status);
    const governance = /^## Recent Governance\r?\n([\s\S]*?)(?=^## |(?![\s\S]))/mi.exec(status);
    requireRule([...((closure?.[1] ?? '').matchAll(/^\|\s*T\d+\s*\|/gmi))].length <= 8, 'CURRENT.md may retain at most eight numeric task closure rows.');
    requireRule([...((governance?.[1] ?? '').matchAll(/^- \*\*M\d+ Td S\d+ P\d+:/gmi))].length <= 8, 'CURRENT.md may retain at most eight governance closure rows.');
    const active = /\*\*Active:\s+(?:M\d+\s+T\d+\s+S\d+|Td\s+S\d+\s+P\d+)\b/i.test(status);
    const intermission = /\*\*No active (?:numeric )?M\/T\/S packet\./i.test(status);
    requireRule(active !== intermission, 'states/CURRENT.md must identify one active packet or an explicit intermission.');
    const packetCount = [...status.matchAll(/^## Active Packet\s*$/gmi)].length;
    requireRule(packetCount === Number(active), 'states/CURRENT.md has the wrong number of Active Packet sections.');
    if (!active) return;
    for (const field of fields) {
        requireRule(new RegExp('^\\|\\s*' + escape(field) + '\\s*\\|\\s*\\S.+?\\|\\s*$', 'mi').test(status),
            'states/CURRENT.md active packet is missing a non-empty ' + field + ' row.');
    }
    const td = /\*\*Active:\s+Td\s+S(\d+)\s+P(\d+)\*\*/i.exec(status);
    if (td) {
        const prior = [...git(root, 'log', '--format=%s').matchAll(/^M\d+ Td S(\d+) P(\d+):/gmi)];
        const subtask = Number(td[1]);
        const part = Number(td[2]);
        const latest = Math.max(0, ...prior.map(match => Number(match[1])));
        const next = 1 + Math.max(0, ...prior.filter(match => Number(match[1]) === subtask).map(match => Number(match[2])));
        requireRule((subtask === latest && part === next) || (subtask === latest + 1 && part === 1),
            'Active Td identifier is not the next valid S/P allocation.');
    }
    const numeric = numericPacket.exec(status);
    if (numeric) verifyNumeric(root, status, history, numeric);
}

function verifyQueue(docs) {
    const queue = read(path.join(docs, 'states/QUEUE.md'));
    requireRule(!/\b[TSP]\d+\b/i.test(queue),
        'QUEUE.md must contain only unnumbered candidate packages.');
    const rows = [...queue.matchAll(/^\|\s*\d+\s*\|.*$/gm)].map(match => match[0]);
    for (const [index, row] of rows.entries()) {
        requireRule(new RegExp('^\\|\\s*' + (index + 1) + '\\s*\\|').test(row),
            'Queue candidate order must be consecutive and start at one.');
        requireRule(row.split('|').length === 5 &&
            /^\|\s*\d+\s*\|.+\|\s*\[[^\]]+\]\(\.\.\/proposals\/[^)]+\.md\)\s*\|\s*$/i.test(row),
            'Every Queue candidate row must have three columns and link one proposal file.');
    }
    for (const entry of entries(path.join(docs, 'proposals'))) {
        if (!entry.isFile() || !/^proposal-(?:wow16-single-process-lifecycle-recovery|cross-process-broker-closure|multiprocess-release-matrix)-001\.md$/i.test(entry.name)) continue;
        requireRule(queue.toLowerCase().includes(entry.name.toLowerCase()), 'Current proposal is not linked by Queue: ' + entry.name);
    }
}

function verifyDocuments(root) {
    const docs = path.join(root, 'docs');
    requireRule(!fs.existsSync(path.join(root, 'tests')), 'Use the canonical test directory.');
    const debris = entries(root).filter(entry => entry.isFile() &&
        (/\.(obj|pdb|ilk|exp|lib|log)$/i.test(entry.name) || /^(report|stdout\.txt|stderr\.txt|report\.console\.txt)$/i.test(entry.name)));
    requireRule(!debris.length, 'Repository-root build/log debris: ' + debris.map(entry => entry.name).join(', '));
    for (const name of ['README.md', ...states.map(name => 'states/' + name)]) {
        const file = path.join(docs, name);
        requireRule(isFile(file) && read(file).length > 0, 'Missing or empty authority document: docs/' + name);
    }
    const list = entries(docs);
    exactNames(list.filter(entry => entry.isFile()).map(entry => entry.name), ['README.md'], 'docs/');
    exactNames(list.filter(entry => entry.isDirectory()).map(entry => entry.name), directories, 'docs/');
    for (const [directory, expected] of Object.entries({ rules, design, states })) {
        exactNames(entries(path.join(docs, directory)).filter(entry => entry.isFile()).map(entry => entry.name), expected, 'docs/' + directory);
    }
    for (const directory of ['rules', 'design', 'states', 'history']) {
        requireRule(!entries(path.join(docs, directory)).some(entry => entry.isDirectory()), 'docs/' + directory + '/ must not contain subdirectories.');
    }
    const history = entries(path.join(docs, 'history')).filter(entry => entry.isFile()).map(entry => entry.name);
    for (const name of history.filter(name => /\.md$/i.test(name))) {
        requireRule(/^m\d+-(?:t\d+|td)-.+\.md$/i.test(name), 'History record must use task-id and introduction naming: ' + name);
    }
    for (const [name, title] of Object.entries(titles)) {
        const all = headings(read(path.join(docs, name)));
        requireRule(all[0]?.level === 1 && all[0].text.toLowerCase() === title.toLowerCase() &&
            all.filter(item => item.level === 1).length === 1, 'docs/' + name + ' must begin with one title: ' + title);
        for (const section of sections[name] ?? []) {
            requireRule(all.some(item => item.level === 2 && item.text.toLowerCase() === section.toLowerCase()),
                'docs/' + name + ' is missing required section ' + section);
        }
    }
    verifyStatus(root, path.join(docs, 'states/CURRENT.md'), history);
    verifyQueue(docs);
    requireRule(/^\|\s*Priority\s*\|\s*Debt\s*\|\s*Admission path\s*\|\s*$/mi.test(read(path.join(docs, 'states/TODO.md'))),
        'TODO.md must retain the priority, debt, and admission-path table.');
    requireRule(/Migration Exception/i.test(read(path.join(docs, 'rules/DOCUMENT.md'))), 'DOCUMENT.md must define the controlled migration exception.');
    requireRule(isFile(path.join(docs, 'etc/operations/policy/source-policy.md')), 'Missing governance record: source-policy.md');

    const etc = path.join(docs, 'etc');
    const index = path.join(etc, 'README.md');
    requireRule(isFile(index), 'docs/etc/ must contain README.md index.');
    const indexed = new Set([...links(read(index))].filter(value => !/^[a-z][a-z0-9+.-]*:/i.test(value))
        .map(value => linkTarget(index, value).file.toLowerCase()));
    for (const file of markdownFiles(etc)) {
        requireRule(file === index || indexed.has(file.toLowerCase()), 'Supporting record is not indexed by docs/etc/README.md: ' + file);
    }
    const files = ['README.md', 'AGENTS.md', 'CONTRIBUTING.md'].map(name => path.join(root, name))
        .filter(isFile).concat([...markdownFiles(docs)]);
    const decoder = new TextDecoder('utf-8', { fatal: true });
    for (const file of files) {
        let content;
        try { content = decoder.decode(fs.readFileSync(file)); }
        catch { throw new Error('Documentation is not valid UTF-8: ' + file); }
        requireRule(!/[\u00e2\u00c3\ufffd]/i.test(content), 'Documentation contains encoding corruption: ' + file);
        const relative = path.relative(root, file).split(path.sep).join('/');
        if (/^docs\/(?:history|proposals)\//i.test(relative)) continue;
        for (const [value] of content.matchAll(/\b[a-z]:\\[^\s\x60"']+/gi)) {
            const usual = /^O:\\(?:winnt|repos\.external)(?:\\|$)/i.test(value);
            const evidence = /^docs\/etc\//i.test(relative);
            const legacy = /^O:\\ntvdm64(?:\\|$)/i.test(value) && (evidence || /^docs\/states\/CURRENT\.md$/i.test(relative));
            const guest = /^O:\\(?:w31|windows|tmp)(?:\\|$)/i.test(value) && evidence;
            requireRule(usual || legacy || guest, 'Unapproved local path in current authority: ' + file + ': ' + value);
        }
    }
    verifyLinks(files);
    requireRule(isFile(path.join(docs, 'etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t95-status-ledger-20260811.md.txt')), 'Missing archived M0 T95 status ledger.');
}

function selfTest(root) {
    const intermission = '**No active M/T/S packet.** T477 S1 is closed.\nT477 remains open.';
    assert(continuesIntermission(intermission, 477, 2));
    assert(continuesIntermission(intermission.replace('\n', ' '), 477, 2));
    for (const [task, subtask] of [[477, 1], [477, 3], [478, 2]]) {
        assert(!continuesIntermission(intermission, task, subtask));
    }
    assert(!continuesIntermission(intermission.replace('remains open', 'is closed'), 477, 2));
    assert(!continuesIntermission(intermission.replace('No active', 'Active'), 477, 2));
    assert.equal(headings('# Title\n\n## Kept').length, 2);
    assert.deepEqual(closedStages('m0-t492-closure.md',
        '# Title\n\n[S44 reference](s3-s44-test.json)\n\n## S5 Closure Record'), [5]);
    assert.deepEqual(closedStages('m0-t492-s5-delivery.md', '# Title'), [5]);
    assert.equal(anchor('A / B'), 'a-b');
    assert.throws(() => exactNames(['unexpected.md'], ['README.md'], 'self-test'));
    const fixture = path.join(root, 'docs/README.md');
    verifyLinks([fixture]);
    assert.throws(() => verifyLinks([fixture], () => '[bad](.missing-governance-self-test.md)'), /missing path/);
    assert.throws(() => verifyLinks([fixture], () => '[bad](#missing-governance-self-test)'), /missing anchor/);
    console.log('Documentation governance self-test passed.');
}

try {
    let root = fileURLToPath(new URL('../../', import.meta.url));
    let runSelfTest = false;
    const args = process.argv.slice(2);
    for (let i = 0; i < args.length; i++) {
        if (['--self-test', '-SelfTest'].includes(args[i])) runSelfTest = true;
        else if (['--repository-root', '-RepositoryRoot'].includes(args[i]) && args[i + 1]?.trim()) {
            root = path.resolve(args[++i]);
        } else {
            throw new Error('Usage: node Verify-DocumentationGovernance.mjs [--repository-root <path>] [--self-test]');
        }
    }
    if (runSelfTest) selfTest(root);
    verifyDocuments(root);
    console.log('Documentation governance verification passed.');
} catch (error) {
    console.error(error.message);
    process.exitCode = 1;
}
