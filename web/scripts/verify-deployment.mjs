import { readFile } from 'node:fs/promises';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';

const [deployment, reportPath] = process.argv.slice(2);
const report = JSON.parse(await readFile(reportPath, 'utf8'));
if (report.status !== 'passed') throw new Error('Deployment requires a passing validation report.');
for (const [file, expected] of Object.entries(report.files)) {
  const staged = execFileSync('git', ['-C', deployment, 'show', `:${file}`], { maxBuffer: 32 * 1024 * 1024 });
  const actual = createHash('sha256').update(staged).digest('hex');
  if (actual !== expected) throw new Error(`Git changed a validated file: ${file}. Inspect line-ending attributes before pushing.`);
}
console.log(`Verified ${Object.keys(report.files).length} staged deployment files match the tested bytes.`);
