                                                   
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.join(HERE, '..');
const FILTER = process.argv[2] || '';

const SCAN = [
  { dir: 'lib', ext: '.fl', re: /^\s*include\s+"([^"]+)"/ },
  { dir: 'apps', ext: '.fl', re: /^\s*include\s+"([^"]+)"/ },
  { dir: 'src', ext: '.c', re: /^\s*#include\s+"([^"]+)"/ },
  { dir: 'src', ext: '.h', re: /^\s*#include\s+"([^"]+)"/ },
];

const nodes = new Map();                                
function collect(dir, ext, re) {
  const base = path.join(ROOT, dir);
  if (!fs.existsSync(base)) return;
  const stack = [base];
  while (stack.length) {
    const cur = stack.pop();
    for (const f of fs.readdirSync(cur)) {
      if (f === 'tmp' || f === 'node_modules' || f === 'oldlib') continue;
      const fp = path.join(cur, f);
      const st = fs.statSync(fp);
      if (st.isDirectory()) { stack.push(fp); continue; }
      if (!f.endsWith(ext)) continue;
      const rel = path.relative(ROOT, fp).replace(/\\/g, '/');
      const txt = fs.readFileSync(fp, 'utf8');
      const deps = new Set();
      for (const ln of txt.split('\n')) {
        const m = re.exec(ln);
        if (m) deps.add(m[1]);
      }
      nodes.set(rel, { deps, loc: txt.split('\n').length });
    }
  }
}
for (const s of SCAN) collect(s.dir, s.ext, s.re);

const inDeg = new Map();
for (const [rel, n] of nodes) {
  for (const d of n.deps) {
    const key = d.replace(/\\/g, '/');
    inDeg.set(key, (inDeg.get(key) || 0) + 1);
  }
}
const basename = (p) => p.split('/').pop();
const byBase = new Map();
for (const [rel] of nodes) byBase.set(basename(rel), rel);

const rows = [...nodes.entries()].map(([rel, n]) => ({
  rel, loc: n.loc,
  indeg: inDeg.get(rel) || inDeg.get(basename(rel)) || 0,
  deps: [...n.deps],
}));

const want = rows.filter((r) => !FILTER || r.rel.includes(FILTER));

console.log(`结构投影：${rows.length} 个文件（lib/apps/src，扫 include 现算）\n`);
console.log('=== 分层（入度 = 被几个文件 include；越高越底层）===');
for (const r of want.sort((a, b) => b.indeg - a.indeg || a.rel.localeCompare(b.rel)).slice(0, FILTER ? 99 : 18)) {
  console.log(`  ${String(r.indeg).padStart(2)} ← ${r.rel}  (${r.loc} 行)`);
}
if (FILTER) {
  console.log('\n=== 依赖 ===');
  for (const r of want) console.log(`  ${r.rel} → ${r.deps.join(', ') || '(无)'}`);
}
const cyc = [];
const seen = new Set(), stack = new Set();
function dfs(rel, trail) {
  if (stack.has(rel)) { cyc.push([...trail, rel].join(' → ')); return; }
  if (seen.has(rel)) return;
  seen.add(rel); stack.add(rel);
  const n = nodes.get(rel);
  if (n) for (const d of n.deps) {
    const target = nodes.has(d) ? d : byBase.get(basename(d));
    if (target) dfs(target, [...trail, rel]);
  }
  stack.delete(rel);
}
for (const rel of nodes.keys()) dfs(rel, []);
console.log(`\n=== 循环依赖：${cyc.length ? cyc.length + ' 处（结构病）' : '0 处'} ===`);
for (const c of cyc.slice(0, 5)) console.log('  ' + c);
