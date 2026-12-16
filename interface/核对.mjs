                                     
  
                                               
                                                                      
                                                                         
                                                           
  
      
                                      
                                               

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(HERE, '..');
const CAP = path.join(HERE, 'capabilities.json');
const SERVER = path.join(ROOT, 'editor', 'server.js');
const AS_JSON = process.argv.includes('--json');

function die(msg) {
  if (AS_JSON) console.log(JSON.stringify({ ok: false, error: msg }));
  else console.log('核对失败：' + msg);
  process.exit(1);
}

let cap;
try {
  cap = JSON.parse(fs.readFileSync(CAP, 'utf8'));
} catch (e) {
  die('读不到 / 解析不了 capabilities.json：' + e.message);
}

                        
const seen = new Set();
const bad = [];
for (const area of ['editor', 'debugger']) {
  for (const it of cap[area] || []) {
    if (!it.id || !it.method || !it.path || !it.status) bad.push('缺字段: ' + JSON.stringify(it).slice(0, 80));
    if (seen.has(it.id)) bad.push('id 重复: ' + it.id);
    seen.add(it.id);
    if (!['implemented', 'required', 'deferred'].includes(it.status)) bad.push('状态非法: ' + it.id + '=' + it.status);
    if (!it.path.startsWith('/')) bad.push('path 必须以 / 开头: ' + it.id);
  }
}
if (bad.length) die(bad.join('；'));

                                  
let serverSrc = '';
try {
  serverSrc = fs.readFileSync(SERVER, 'utf8');
} catch (e) {
  die('读不到 editor\\server.js：' + e.message);
}
const missing = [];
for (const it of cap.editor.filter(x => x.status === 'implemented')) {
                                                   
  if (it.path.includes('<')) continue;
  if (!serverSrc.includes('"' + it.path + '"')) missing.push(it.id + ' ' + it.method + ' ' + it.path);
}

                                                             
const DBG_SERVER = path.join(ROOT, 'debugger', 'server.mjs');
let dbgSrc = null;
try { dbgSrc = fs.readFileSync(DBG_SERVER, 'utf8'); } catch { dbgSrc = null; }
const dbgMissing = [];
for (const it of cap.debugger.filter(x => x.status === 'implemented')) {
  if (it.path.includes('<')) continue;                              
  if (dbgSrc === null) { dbgMissing.push(it.id + ' ' + it.method + ' ' + it.path + '（debugger\\server.mjs 不存在）'); continue; }
  if (!dbgSrc.includes('"' + it.path + '"') && !dbgSrc.includes("'" + it.path + "'")) {
    dbgMissing.push(it.id + ' ' + it.method + ' ' + it.path);
  }
}

const count = (arr) => ({
  implemented: arr.filter(x => x.status === 'implemented').length,
  required: arr.filter(x => x.status === 'required').length,
  deferred: arr.filter(x => x.status === 'deferred').length,
});
const ed = count(cap.editor);
const dbg = count(cap.debugger);
const pre = count(cap.compilerPrereqs || []);

const out = {
  ok: missing.length === 0 && dbgMissing.length === 0,
  version: cap.version,
  editor: { ...ed, missing },
  debugger: { ...dbg, missing: dbgMissing },
  compilerPrereqs: pre,
  events: cap.events,
};

if (AS_JSON) {
  console.log(JSON.stringify(out, null, 2));
} else {
  console.log('官方工具接口契约 v' + cap.version + '（' + cap.updated + '）');
  console.log('  编辑器  ：已实现 ' + ed.implemented + ' ／ 待实现 ' + ed.required + ' ／ 明确不做 ' + ed.deferred);
  console.log('  调试器  ：已实现 ' + dbg.implemented + ' ／ 待实现 ' + dbg.required + ' ／ 明确不做 ' + dbg.deferred);
  console.log('  编译器侧前置：已补 ' + pre.implemented + ' ／ 待补 ' + pre.required);
  if (missing.length) {
    console.log('  ✗ 声明为 implemented 但源码里找不到：');
    for (const m of missing) console.log('      ' + m);
  } else {
    console.log('  ✓ 所有 implemented 条目都能在 editor\\server.js 里找到对应路由');
  }
  if (dbgMissing.length) {
    console.log('  ✗ 声明为 implemented 但 debugger\\server.mjs 里找不到：');
    for (const m of dbgMissing) console.log('      ' + m);
  } else {
    console.log('  ✓ 所有 implemented 条目都能在 debugger\\server.mjs 里找到对应路由');
  }
  console.log('  提示：required 不是失败，是"还必须做"的清单（见同目录两份 .md）。');
}
process.exit(out.ok ? 0 : 1);
