                                                         
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.join(HERE, '..');
const SHOW = Number((process.argv.find((a) => a.startsWith('--show=')) || '').split('=')[1] || 15);

const SKIP = new Set(['.git', 'tmp', 'node_modules', 'archive', 'oldlib']);
const corpus = [];
function walk(rel) {
  const p = path.join(ROOT, rel);
  if (!fs.existsSync(p)) return;
  for (const f of fs.readdirSync(p)) {
    if (SKIP.has(f)) continue;
    const fp = path.join(p, f);
    const st = fs.statSync(fp);
    if (st.isDirectory()) { walk(path.relative(ROOT, fp)); continue; }
    if (!/\.(fl|c|h|mjs|js|ps1)$/.test(f)) continue;
    try { corpus.push({ rel: path.relative(ROOT, fp).replace(/\\/g, '/'), text: fs.readFileSync(fp, 'utf8') }); } catch {            }
  }
}
for (const d of ['lib', 'src', 'apps', 'test', 'tools', 'boot']) walk(d);

const DEF = /^\s*(?:int_64|int|char\s*\*|struct\s+[A-Za-z_]\w*\s*\*?)\s+([A-Za-z_]\w*)\s*\(/;
const fns = [];
for (const f of corpus) {
  if (!f.rel.startsWith('lib/')) continue;
  f.text.split('\n').forEach((ln, i) => {
    const m = DEF.exec(ln);
    if (m) fns.push({ name: m[1], file: f.rel, line: i + 1 });
  });
}

const isTest = (rel) => rel.startsWith('test/');
const rows = fns.map((fn) => {
  const word = new RegExp(`\\b${fn.name}\\b`);
  let users = 0, tests = 0;
  for (const f of corpus) {
    if (f.rel === fn.file) continue;
    const n = (f.text.match(new RegExp(word.source, 'g')) || []).length;
    if (!n) continue;
    if (isTest(f.rel)) tests += n; else users += n;
  }
  return { ...fn, users, tests };
});

const orphan = rows.filter((r) => r.users === 0 && r.tests === 0);
const untested = rows.filter((r) => r.tests === 0);
const covered = rows.filter((r) => r.tests > 0);
const pct = (n) => `${((100 * n) / rows.length).toFixed(1)}%`;

console.log(`库函数 ${rows.length} 个（lib/*.fl，现扫）`);
console.log(`  有判据（test/ 下被引用）  ${String(covered.length).padStart(4)}  ${pct(covered.length).padStart(6)}`);
console.log(`  无判据                    ${String(untested.length).padStart(4)}  ${pct(untested.length).padStart(6)}`);
console.log(`  完全孤立（无人用无人测）  ${String(orphan.length).padStart(4)}  ${pct(orphan.length).padStart(6)}`);
console.log(`\n可理解度 = 判据覆盖率 = ${pct(covered.length)}（这是算出来的，不是写出来的）`);

console.log(`\n孤立函数 Top ${SHOW}（改动它们没有任何护栏，也没人在用）：`);
for (const r of orphan.slice(0, SHOW)) console.log(`  ${r.name.padEnd(28)} ${r.file}:${r.line}`);
