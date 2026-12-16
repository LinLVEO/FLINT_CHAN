                                                   
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.join(HERE, '..');
const argv = process.argv.slice(2);
const flags = argv.filter((a) => a.startsWith('--'));
const pos = argv.filter((a) => !a.startsWith('--'));
const val = (n) => { const i = argv.indexOf(n); return i >= 0 ? argv[i + 1] : ''; };
const COUNT = flags.includes('--count');
const FILTER = pos[0] || val('--filter') || '';
const FILEF = val('--file');

const RE = /^\s*(int_64|int|char\s*\*|struct\s+[A-Za-z_]\w*\s*\*?)\s+([A-Za-z_]\w*)\s*\(([^)]*)\)\s*\{/;

const files = fs.readdirSync(path.join(ROOT, 'lib')).filter((f) => f.endsWith('.fl')).sort();
const rows = [];
for (const f of files) {
  if (FILEF && !f.includes(FILEF)) continue;
  const lines = fs.readFileSync(path.join(ROOT, 'lib', f), 'utf8').split('\n');
  lines.forEach((ln, i) => {
    const m = RE.exec(ln);
    if (!m) return;
    rows.push({ file: 'lib/' + f, line: i + 1, ret: m[1].replace(/\s+/g, ' '), name: m[2], args: m[3].trim(), sig: `${m[1].replace(/\s+/g, ' ')} ${m[2]}(${m[3].trim()})` });
  });
}

const hit = FILTER ? rows.filter((r) => r.sig.includes(FILTER)) : rows;

if (COUNT) {
  const byPrefix = {};
  for (const r of rows) {
    const p = r.name.split('_')[0];
    byPrefix[p] = (byPrefix[p] || 0) + 1;
  }
  const top = Object.entries(byPrefix).sort((a, b) => b[1] - a[1]).slice(0, 15);
  console.log(`库文件 ${files.length} 个 ｜ 顶层函数 ${rows.length} 个`);
  console.log('按前缀：' + top.map(([k, v]) => `${k}_* ${v}`).join(' ｜ '));
  process.exit(0);
}

for (const r of hit) console.log(`${r.file}:${r.line}\t${r.sig}`);
console.log(`\n-- ${hit.length} 个函数${FILTER ? `（过滤 "${FILTER}"）` : ''} / 全库 ${rows.length} 个 · 扫自 ${files.length} 个 .fl（现算，无缓存）`);
