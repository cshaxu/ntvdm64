import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

function* markdownFiles(directory) {
    for (const entry of fs.readdirSync(directory, { withFileTypes: true })) {
        const source = path.join(directory, entry.name);
        if (entry.isDirectory()) {
            yield* markdownFiles(source);
        } else if (entry.isFile() && /\.md$/i.test(entry.name)) {
            yield source;
        }
    }
}

function checkLinks(repositoryRoot) {
    const links = /(?<!!)\[[^\]]*\]\(([^)\s]+)(?:\s+"[^"]*")?\)/g;
    const broken = [];
    for (const source of markdownFiles(path.join(repositoryRoot, 'docs'))) {
        const lines = fs.readFileSync(source, 'utf8').split(/\r\n|\n|\r/);
        for (const [index, line] of lines.entries()) {
            for (const [, target] of line.matchAll(links)) {
                if (/^(?:#|[a-z][a-z0-9+.-]*:|\/\/)/i.test(target)) {
                    continue;
                }
                const [reference] = target.split(/[?#]/, 1);
                if (reference && !fs.existsSync(path.resolve(path.dirname(source), reference))) {
                    const relative = path.relative(repositoryRoot, source).split(path.sep).join('/');
                    broken.push(`${relative}:${index + 1} -> ${target}`);
                }
            }
        }
    }
    return broken;
}

const args = process.argv.slice(2);
if (args.length && (args.length !== 2 || !['--repository-root', '-RepositoryRoot'].includes(args[0]) || !args[1].trim())) {
    console.error('Usage: node Test-DocumentationRelativeLinks.mjs [--repository-root <path>]');
    process.exitCode = 2;
} else {
    try {
        const repositoryRoot = args.length
            ? path.resolve(args[1])
            : fileURLToPath(new URL('../../', import.meta.url));
        const broken = checkLinks(repositoryRoot);
        if (broken.length) {
            for (const failure of broken) {
                console.error(failure);
            }
            console.error(`Documentation relative-link verification failed: ${broken.length} broken link(s).`);
            process.exitCode = 1;
        } else {
            console.log('Documentation relative-link verification passed.');
        }
    } catch (error) {
        console.error(error.message);
        process.exitCode = 1;
    }
}
