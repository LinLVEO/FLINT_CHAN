                                                    
import fs from 'node:fs';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.join(HERE, '..');
const q = process.argv.slice(2).join(' ').trim();

if (!q) {
  console.log('用法: node tools\\问.mjs <符号或文件名>');
  console.log('例: node tools\\问.mjs gui_combo ｜ node tools\\问.mjs flgui_win32');
  process.exit(2);
}

function grepAll(pat, dirs) {
  const out = [];
  const skip = new Set(['.git', 'tmp', 'node_modules', 'archive']);
  const walk = (rel) => {
    const p = path.join(ROOT, rel);
    if (!fs.existsSync(p)) return;
    for (const f of fs.readdirSync(p)) {
      if (skip.has(f)) continue;
      const fp = path.join(p, f);
      const st = fs.statSync(fp);
      if (st.isDirectory()) { walk(path.relative(ROOT, fp)); continue; }
      if (!/\.(fl|c|h|mjs|js|ps1|json)$/.test(f)) continue;
      let txt;
      try { txt = fs.readFileSync(fp, 'utf8'); } catch { continue; }
      txt.split('\n').forEach((ln, i) => {
        if (ln.includes(pat)) out.push({ file: path.relative(ROOT, fp).replace(/\\/g, '/'), line: i + 1, text: ln.trim() });
      });
    }
  };
  for (const d of dirs) walk(d);
  return out;
}

const hits = grepAll(q, ['lib', 'src', 'apps', 'test', 'tools', 'boot']);

const DEF = /^\s*(?:int_64|int|char\s*\*|struct\s+[A-Za-z_]\w*\s*\*?)\s+([A-Za-z_]\w*)\s*\(/;
const defs = hits.filter((h) => {
  const m = DEF.exec(h.text);
  return m && m[1] === q;
});
const calls = hits.filter((h) => !defs.includes(h) && new RegExp(`\\b${q}\\s*\\(`).test(h.text));
const tests = hits.filter((h) => /^test\//.test(h.file));
const others = hits.filter((h) => !defs.includes(h) && !calls.includes(h) && !tests.includes(h));

const rel = (f) => f.replace('lib/', '').replace('src/', '').replace('apps/', 'apps/');
console.log(`审问「${q}」—— 全仓命中 ${hits.length} 处（现算，无缓存）\n`);

if (defs.length) {
  console.log('【定义】');
  for (const d of defs) console.log(`  ${d.file}:${d.line}  ${d.text}`);
} else {
  console.log('【定义】(未找到函数定义，可能不是库函数)');
}

if (calls.length) {
  const byFile = {};
  for (const c of calls) byFile[c.file] = (byFile[c.file] || 0) + 1;
  console.log(`\n【调用方】${calls.length} 处 / ${Object.keys(byFile).length} 个文件`);
  Object.entries(byFile).sort((a, b) => b[1] - a[1]).slice(0, 8).forEach(([f, n]) => console.log(`  ${String(n).padStart(3)}  ${f}`));
} else {
  console.log('\n【调用方】0 处 —— 没人调它（死代码或纯导出口）');
}

if (tests.length) {
  console.log(`\n【判据】${tests.length} 处引用`);
  tests.slice(0, 6).forEach((t) => console.log(`  ${t.file}:${t.line}`));
} else {
  console.log('\n【判据】0 处 —— 没有探针/门守它，改动无护栏');
}

if (others.length) {
  console.log(`\n【其他引用】${others.length} 处`);
  others.slice(0, 5).forEach((o) => console.log(`  ${o.file}:${o.line}  ${o.text.slice(0, 80)}`));
}
