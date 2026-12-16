import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { spawnSync } from 'node:child_process';

const LAB = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const BITMAP = path.join(LAB, 'test', '位图.json');
const PS = path.join(LAB, 'test', '位图.ps1');
const GATE = path.join(LAB, 'test', '门审.ps1');
const AUDIT = path.join(LAB, 'tmp', 'mh_audit.json');
const LOCKS = path.join(LAB, 'tmp', 'mh_locks');
const ZONE_ROOTS = { core: 'src/ boot/', sub: 'lib/', project: 'apps/ games/' };
const CORE_DIRS = ['src', 'boot'];
const BAD_NAME = new Set(['if', 'for', 'while', 'switch', 'return', 'sizeof', 'do', 'else', 'case', 'break', 'continue', 'defined', 'api', 'struct', 'enum', 'typedef', 'union']);
const BAD_PREFIX = /\b(if|for|while|switch|return|sizeof|else|case|do)\b/;

const norm = (s) => String(s || '').replace(/\\/g, '/').replace(/^\.\//, '').replace(/^[A-Za-z]:\/FLINT-lab\//i, '').toLowerCase();
const bitmap = () => JSON.parse(fs.readFileSync(BITMAP, 'utf8'));
const isSpecial = (e) => e && e.kind === 'special';

function walkGaps(dir, zone, covered, out) {
  if (!fs.existsSync(dir)) return;
  for (const ent of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, ent.name);
    if (ent.isDirectory()) { walkGaps(full, zone, covered, out); continue; }
    if (!/\.(fl|c|h)$/.test(ent.name)) continue;
    const rel = path.relative(LAB, full).replace(/\\/g, '/');
    if (/\/(samples|node_modules|archive|tmp)\//.test(rel.toLowerCase())) continue;
    if (!covered.has(rel.toLowerCase())) out.push({ zone, file: rel });
  }
}

function gapList(zone) {
  const covered = new Set(bitmap().条目.map((e) => norm(e.file)));
  const out = [];
  const dirs = { core: ['src', 'boot'], sub: ['lib'], project: ['apps', 'games'] };
  for (const z of Object.keys(dirs)) {
    if (zone && z !== zone) continue;
    for (const d of dirs[z]) walkGaps(path.join(LAB, d), z, covered, out);
  }
  return out.sort((a, b) => a.zone === b.zone ? a.file.localeCompare(b.file) : a.zone.localeCompare(b.zone));
}

function mhProcessAlive(pid) {
  if (!pid) return false;
  try { process.kill(pid, 0); return true; }
  catch (e) { return e && e.code === 'EPERM'; }
}

function mhLocks() {
  const out = [];
  if (!fs.existsSync(LOCKS)) return out;
  for (const f of fs.readdirSync(LOCKS)) {
    if (!f.endsWith('.json')) continue;
    try {
      const info = JSON.parse(fs.readFileSync(path.join(LOCKS, f), 'utf8'));
      if (mhProcessAlive(info.pid)) out.push(info);
    } catch { }
  }
  return out;
}

function mhAudit() {
  try { return JSON.parse(fs.readFileSync(AUDIT, 'utf8')); } catch { return null; }
}

function mhHealth(j) {
  const es = j.条目 || [];
  const st = j.状态 || {};
  const towers = [...new Set(es.filter((e) => !isSpecial(e)).map((e) => e.tower))];
  const counts = { green: 0, red: 0, fault: 0, unknown: 0 };
  let latest = null;
  for (const tw of towers) {
    let best = null;
    for (const e of es) {
      if (e.tower !== tw || isSpecial(e)) continue;
      const h = st[e.id] && st[e.id].health;
      if (h && h.verdict && h.verdict !== 'unknown' && h.at && (!best || h.at > best.at)) best = { ...h, tower: tw };
    }
    if (!best) { counts.unknown++; continue; }
    counts[best.verdict] = (counts[best.verdict] || 0) + 1;
    if (!latest || best.at > latest.at) latest = best;
  }
  const occupy = [];
  const seenOcc = new Set();
  for (const [id, v] of Object.entries(st)) {
    if (v && v.occupy && v.occupy.by) {
      const e = es.find((x) => x.id === id);
      const tower = e ? e.tower : id;
      const key = tower + '|' + v.occupy.by + '|' + v.occupy.since;
      if (seenOcc.has(key)) continue;
      seenOcc.add(key);
      occupy.push({ id, tower, by: v.occupy.by, since: v.occupy.since });
    }
  }
  return { counts, latest, occupy, towers: towers.length };
}

function mhSummary(j) {
  const out = [];
  const h = mhHealth(j);
  out.push(`health: green=${h.counts.green} red=${h.counts.red} fault=${h.counts.fault} unknown=${h.counts.unknown} / towers=${h.towers}` + (h.latest ? `  latest=${h.latest.tower} ${h.latest.verdict} @${h.latest.at}` : ''));
  const locks = mhLocks();
  out.push(locks.length ? ('busy: ' + locks.map((l) => `${l.name}=${l.op} by ${l.by} pid ${l.pid} since ${l.since}`).join(' | ')) : 'busy: none');
  if (h.occupy.length) out.push('occupy: ' + h.occupy.map((o) => `${o.tower} by ${o.by} since ${o.since}`).join(' | '));
  const a = mhAudit();
  out.push(a ? `last audit: ${a.verdict} @${a.at} bits=${a.bits} towers=${a.towers} gaps=${a.gaps}` : 'last audit: no record (run test/位图.ps1)');
  return out;
}

function moduleFiles() {
  const out = [];
  for (const d of CORE_DIRS) {
    const p = path.join(LAB, d);
    if (!fs.existsSync(p)) continue;
    for (const f of fs.readdirSync(p)) if (/\.(c|fl)$/.test(f)) out.push(d + '/' + f);
  }
  const lp = path.join(LAB, 'lib');
  if (fs.existsSync(lp)) for (const f of fs.readdirSync(lp)) if (/\.(c|fl)$/.test(f)) out.push('lib/' + f);
  return out;
}

function definitions(rel) {
  const text = fs.readFileSync(path.join(LAB, rel), 'utf8');
  const lines = text.split('\n');
  const starts = [];
  let acc = 0;
  for (const ln of lines) { starts.push(acc); acc += ln.length + 1; }
  const out = [];
  for (let li = 0; li < lines.length; li++) {
    const line = lines[li];
    const m = line.match(/^([A-Za-z_][\w \t\*]*?)\b((?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)[ \t]*\(/);
    if (!m) continue;
    const prefix = m[1].trim();
    const name = m[2];
    if (BAD_NAME.has(name) || !prefix || BAD_PREFIX.test(prefix)) continue;
    if (!/^[A-Za-z_][\w \t\*]*$/.test(prefix)) continue;
    let k = starts[li] + m[0].length;
    let depth = 1;
    while (k < text.length && depth > 0) {
      const c = text[k];
      if (c === '"' || c === "'") {
        const q = c; k++;
        while (k < text.length && text[k] !== q) { if (text[k] === '\\') k++; k++; }
        k++; continue;
      }
      if (c === '/' && text[k + 1] === '/') { while (k < text.length && text[k] !== '\n') k++; continue; }
      if (c === '/' && text[k + 1] === '*') { k += 2; while (k < text.length && !(text[k] === '*' && text[k + 1] === '/')) k++; k += 2; continue; }
      if (c === '(') depth++;
      else if (c === ')') depth--;
      k++;
    }
    if (depth !== 0) continue;
    let j = k;
    while (j < text.length && /\s/.test(text[j])) j++;
    if (text[j] !== '{') continue;
    out.push({ name, line: li + 1 });
  }
  return out;
}

const argv = process.argv.slice(2);
const cmd = argv[0] || 'overview';
function opt(name) {
  const i = argv.indexOf(name);
  return i >= 0 && i + 1 < argv.length ? argv[i + 1] : '';
}
const flag = (name) => argv.includes(name);

const USAGE = [
  'node test/入口.mjs                     三区 + 核心函数表 + 标准库',
  'node test/入口.mjs find --file <path>  该模块有哪些函数 / 哪些有塔',
  'node test/入口.mjs find --fn <name>    按函数名定位位域塔',
  'node test/入口.mjs find --kw <word>    按文件/函数/说明查',
  'node test/入口.mjs show <id|tower>     位域详情 + 塔/门审命令',
  'node test/入口.mjs gaps --zone <z>     该区空缺文件(无位域)',
  'node test/入口.mjs check --file <path> 对相关塔跑门审',
  'node test/入口.mjs changed [--check]   git 改动文件 -> 相关塔',
  'node test/入口.mjs 迷雾海 (status)     机制 + 当前情况(health/锁/最近审计)',
  'GAP / NO-TOWER / NO-TRUSTED-INPUT -> 退出码 2',
].join('\n');

function coveredByFile(es) {
  const m = new Map();
  for (const e of es) {
    if (!m.has(e.file)) m.set(e.file, []);
    m.get(e.file).push(e);
  }
  return m;
}

function overview() {
  const j = bitmap();
  const es = j.条目;
  const lines = ['zones:'];
  for (const z of ['core', 'sub', 'project']) {
    const zs = es.filter((e) => e.zone === z);
    const mods = [...new Set(zs.map((e) => e.file))];
    const gaps = gapList(z).length;
    lines.push(`  ${z.padEnd(8)} ${ZONE_ROOTS[z].padEnd(16)} modules=${String(mods.length).padEnd(3)} bits=${String(zs.length).padEnd(3)} gaps=${gaps}`);
  }
  const towers = [...new Set(es.filter((e) => !isSpecial(e)).map((e) => e.tower))];
  const specials = es.filter(isSpecial).length;
  lines.push(`bitmap: ${es.length} bits / ${towers.length} towers` + (specials ? ` / ${specials} special` : ''));
  for (const mline of mhSummary(j)) lines.push(mline);
  const covered = coveredByFile(es);
  lines.push('fundefs (core, scanned):');
  for (const rel of moduleFiles()) {
    if (!rel.startsWith('src/') && !rel.startsWith('boot/')) continue;
    const fns = definitions(rel);
    const bits = covered.get(rel) || [];
    lines.push(`  ${rel} (${fns.length}${bits.length ? ', covered ' + bits.length : ''}): ${fns.map((x) => x.name).join(' ')}`);
  }
  lines.push('stdlib: ' + moduleFiles().filter((m) => m.startsWith('lib/')).join(' '));
  lines.push(USAGE);
  console.log(lines.join('\n'));
}

function noMatch(msg) {
  console.log(msg);
  process.exitCode = 2;
}

function find() {
  const j = bitmap();
  const es = j.条目;
  const file = opt('--file');
  const fn = opt('--fn');
  const kw = opt('--kw');
  if (file) {
    const f = norm(file);
    const bits = es.filter((e) => norm(e.file) === f);
    const rels = moduleFiles().filter((m) => norm(m) === f);
    if (rels.length) {
      const rel = rels[0];
      const fns = definitions(rel);
      const cov = new Map(bits.map((e) => [e.name, e.id]));
      const gz = bits.length ? bits[0].zone : ((gapList().find((g) => norm(g.file) === f) || {}).zone || 'core');
      console.log(`${rel}  [${gz}]  ${fns.length} funcs, ${bits.length} covered` + (bits.length ? '' : '  GAP'));
      for (const x of fns) if (cov.has(x.name)) console.log(`  ${cov.get(x.name)}  ${x.name}`);
      const rest = fns.filter((x) => !cov.has(x.name));
      if (rest.length) console.log(`  --  ${rest.map((x) => x.name).join(' ')}`);
      if (!bits.length) process.exitCode = 2;
      return;
    }
    if (!bits.length) {
      const g = gapList().find((x) => norm(x.file) === f);
      return noMatch(g ? `GAP ${norm(file)} (zone=${g.zone}, no bitfields; build a tower first)` : `NO-TRUSTED-INPUT ${norm(file)}`);
    }
    console.log(`${bits[0].file}  [${bits[0].zone}]  ${bits.length} bits`);
    for (const e of bits) console.log(`  ${e.id}  ${e.name}`);
    return;
  }
  if (fn) {
    const q = fn.toLowerCase();
    const exact = es.filter((e) => e.name.toLowerCase() === q);
    const rest = es.filter((e) => e.name.toLowerCase() !== q && e.name.toLowerCase().includes(q));
    const hits = [...exact, ...rest];
    if (hits.length) {
      for (const e of hits) console.log(`${e.id}  ${e.zone}  ${e.file}  ${e.name}`);
      return;
    }
    for (const rel of moduleFiles()) {
      const d = definitions(rel).find((x) => x.name.toLowerCase() === q);
      if (d) {
        console.log(`NO-TOWER ${rel}:${d.line} ${d.name}`);
        process.exitCode = 2;
        return;
      }
    }
    return noMatch(`NO-TRUSTED-INPUT fn=${fn}`);
  }
  if (kw) {
    const q = kw.toLowerCase();
    const hits = es.filter((e) => (e.name + ' ' + e.file + ' ' + (e.does || '')).toLowerCase().includes(q));
    if (!hits.length) return noMatch(`NO-TRUSTED-INPUT kw=${kw}`);
    for (const e of hits.slice(0, 40)) console.log(`${e.id}  ${e.zone}  ${e.file}  ${e.name}`);
    if (hits.length > 40) console.log(`... ${hits.length - 40} more`);
    return;
  }
  noMatch('find needs --file <path> | --fn <name> | --kw <word>');
}

function show() {
  const q = argv[1] || '';
  if (!q || q.startsWith('-')) return noMatch('show needs <id|tower>');
  const j = bitmap();
  const es = j.条目;
  let hits;
  if (q.includes('#')) hits = es.filter((e) => e.id.toLowerCase() === q.toLowerCase());
  else {
    const ql = q.toLowerCase();
    hits = es.filter((e) => e.tower.toLowerCase() === ql);
    if (!hits.length) hits = es.filter((e) => e.tower.toLowerCase().startsWith(ql) || String(e.bit) === ql);
  }
  if (!hits.length) return noMatch(`NO-BIT ${q}`);
  if (hits.length > 1) {
    const tw = [...new Set(hits.map((e) => e.tower))];
    console.log(`towers: ${tw.join(' ')}`);
    for (const e of hits) console.log(`  ${e.id}  ${e.zone}  ${e.file}  ${e.name}`);
    return;
  }
  const e = hits[0];
  const h = j.状态 && j.状态[e.id] && j.状态[e.id].health ? j.状态[e.id].health : null;
  console.log(`${e.id}  ${e.zone}  ${e.file}  ${e.name}`);
  console.log(`  does:   ${e.does || ''}`);
  if (isSpecial(e)) {
    console.log('  kind:   special (不立塔核心件)');
    console.log('  gate:   N/A (特别位不跑门审)');
  } else {
    console.log(`  tower:  ${e.sample || ('test/facts/' + e.tower + '.fl')}`);
    console.log(`  gate:   pwsh -NoProfile -ExecutionPolicy Bypass -File test\\门审.ps1 -Tower ${e.tower}`);
  }
  console.log(`  health: ${h ? h.verdict + (h.code === null || h.code === undefined ? '' : ' exit=' + h.code) + (h.at ? ' at=' + h.at : '') : 'unknown'}`);
  const oc = j.状态 && j.状态[e.id] && j.状态[e.id].occupy;
  console.log(`  occupy: ${oc && oc.by ? oc.by + ' since ' + oc.since : '-'}`);
}

function mistsea() {
  const j = bitmap();
  const es = j.条目 || [];
  const lines = ['== 迷雾海 · 机制 =='];
  lines.push('入口：node test/入口.mjs；找文件 find --file / 找函数 find --fn / 查塔 show / 查改动 changed / 检塔 check');
  lines.push('概念：源码受控点（文件:行 + 函数名）-> 位域 bit，写进塔头；样本(exit 42) 证明它可用；门审证明位域会抓错');
  lines.push('塔 = test/facts 下写有位域头的可执行判据 + 样本 + 门审；test/位图.json 是全部位域的唯一索引；project 区不立塔');
  lines.push('改受覆盖函数后：test/位图.ps1 -Report -> test/门审.ps1 -Tower <tower> -> test/位图.ps1 必须 VERDICT consistent');
  lines.push('门审在 test/facts 的临时塔副本上做 INVALID/FILE-MISSING，不改源码/塔原件；门审 Gate 锁串行、位图/立塔 State 锁串行');
  lines.push('读入口命令可并行；门审与位图可并行；源码编辑不要插进门审运行中（门审实时读源码做锚点检查）');
  lines.push('');
  lines.push('== 迷雾海 · 情况 ==');
  for (const z of ['core', 'sub', 'project']) {
    const zs = es.filter((e) => e.zone === z);
    lines.push(`  ${z.padEnd(8)} modules=${String(new Set(zs.map((e) => e.file)).size).padEnd(3)} bits=${String(zs.length).padEnd(3)} gaps=${gapList(z).length}`);
  }
  const towers = new Set(es.filter((e) => !isSpecial(e)).map((e) => e.tower)).size;
  const specials = es.filter(isSpecial).length;
  lines.push(`  bitmap: ${es.length} bits / ${towers} towers / ${specials} special`);
  for (const mline of mhSummary(j)) lines.push('  ' + mline);
  console.log(lines.join('\n'));
}

function gaps() {
  const z = opt('--zone');
  const all = flag('--all');
  const gs = gapList();
  const by = (zz) => gs.filter((g) => g.zone === zz);
  console.log(`gaps: core=${by('core').length} sub=${by('sub').length} project=${by('project').length} total=${gs.length}`);
  let list = z ? by(z) : gs;
  const cap = all ? 100000 : 40;
  for (const g of list.slice(0, cap)) console.log(`  ${g.zone}  ${g.file}`);
  if (list.length > cap) console.log(`... ${list.length - cap} more (use --all)`);
}

function towersFor(sel) {
  const es = bitmap().条目.filter((e) => !isSpecial(e));
  const file = opt('--file');
  const id = opt('--id');
  const fn = opt('--fn');
  const tower = opt('--tower');
  if (sel) {
    if (sel.includes('#')) return es.filter((e) => e.id.toLowerCase() === sel.toLowerCase()).map((e) => e.tower);
    return es.filter((e) => e.tower === sel).map((e) => e.tower);
  }
  if (file) return es.filter((e) => norm(e.file) === norm(file)).map((e) => e.tower);
  if (id) return es.filter((e) => e.id.toLowerCase() === id.toLowerCase()).map((e) => e.tower);
  if (fn) return es.filter((e) => e.name.toLowerCase() === fn.toLowerCase()).map((e) => e.tower);
  if (tower) return es.filter((e) => e.tower === tower).map((e) => e.tower);
  return [];
}

function runGates(towers) {
  if (!towers.length) return noMatch('NO-TRUSTED-INPUT (no towers matched)');
  let fail = false;
  for (const tw of [...new Set(towers)]) {
    const r = spawnSync('pwsh', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', GATE, '-Tower', tw], {
      cwd: LAB, encoding: 'utf8', maxBuffer: 32 * 1024 * 1024,
    });
    const lines = String(r.stdout || '').split(/\r?\n/).filter(Boolean);
    const sum = lines.find((l) => l.includes('GATE-SUMMARY')) || lines.slice(-2).join(' | ');
    console.log(`${tw}: ${sum.trim()} (exit=${r.status})`);
    if (r.status !== 0) {
      fail = true;
      console.log(lines.slice(-15).join('\n'));
      if (r.stderr) console.log(String(r.stderr).slice(-400));
    }
  }
  if (fail) process.exitCode = 1;
}

function changed() {
  const r = spawnSync('git', ['diff', '--name-only', 'HEAD'], { cwd: LAB, encoding: 'utf8' });
  const files = String(r.stdout || '').split(/\r?\n/).map(norm).filter(Boolean);
  if (!files.length) return noMatch('NO-DIFF (git diff --name-only HEAD is empty)');
  const es = bitmap().条目;
  const towers = [];
  console.log('changed:');
  for (const f of files) {
    const hits = es.filter((e) => norm(e.file) === f);
    if (!hits.length) continue;
    const tws = [...new Set(hits.filter((e) => !isSpecial(e)).map((e) => e.tower))];
    if (!tws.length && hits.some(isSpecial)) {
      console.log(`  ${f} -> [special]`);
      continue;
    }
    console.log(`  ${f} -> ${tws.join(' ')}`);
    towers.push(...tws);
  }
  if (!towers.length) return noMatch('NO-TOWER (changed files have no bitfields)');
  if (flag('--check')) runGates(towers);
  else console.log('run: node test/入口.mjs check --file <path>');
}

switch (cmd) {
  case 'overview': overview(); break;
  case 'find': find(); break;
  case 'show': show(); break;
  case 'gaps': gaps(); break;
  case 'check': {
    const positional = argv[1] && !argv[1].startsWith('-') ? argv[1] : '';
    runGates(towersFor(positional));
    break;
  }
  case 'changed': changed(); break;
  case '迷雾海': case 'status': case 'method': mistsea(); break;
  case 'help': case '--help': case '-h': console.log(USAGE); break;
  default: noMatch(`未知命令 ${cmd}\n${USAGE}`);
}
