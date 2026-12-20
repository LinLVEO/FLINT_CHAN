import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { spawnSync } from 'node:child_process';

const LAB = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const BITMAP = path.join(LAB, 'test', '位图.json');
const GATE = path.join(LAB, 'test', '门审.ps1');
const HLC = path.join(LAB, 'hlc.exe');
const ZONE_ROOTS = { core: 'src/ boot/', sub: 'lib/', project: 'apps/ games/' };
const CORE_DIRS = ['src', 'boot'];
const BAD_NAME = new Set(['if', 'for', 'while', 'switch', 'return', 'sizeof', 'do', 'else', 'case', 'break', 'continue', 'defined', 'api', 'struct', 'enum', 'typedef', 'union']);
const BAD_PREFIX = /\b(if|for|while|switch|return|sizeof|else|case|do)\b/;

const norm = (s) => String(s || '').replace(/\\/g, '/').replace(/^\.\//, '').toLowerCase();
const rawBitmap = () => JSON.parse(fs.readFileSync(BITMAP, 'utf8'));
const bitmap = () => ({ 条目: [...collectHeads().entries, ...rawBitmap().条目.filter(isSpecial)] });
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
  'node test/入口.mjs                     站',
  'node test/入口.mjs 图 [--write]        塔头 <-> 位图（--write 重建位图）',
  'node test/入口.mjs 报 <q>              位域 / 塔 / 文件 / 词 查询',
  'node test/入口.mjs 塔 <tower>          塔文件 + 位域 + 跑法',
  'node test/入口.mjs 潮 --all|--file X|--tower T|--bit ID   跑塔报健康',
  'node test/入口.mjs 审 <tower>          门审',
  'node test/入口.mjs find|show|gaps|check|changed   旧命令',
].join('\n');

function coveredByFile(es) {
  const m = new Map();
  for (const e of es) {
    if (!m.has(e.file)) m.set(e.file, []);
    m.get(e.file).push(e);
  }
  return m;
}

function noMatch(msg) {
  console.log(msg);
  process.exitCode = 2;
}

function overview() {
  const j = bitmap();
  const es = j.条目;
  const lines = [];
  for (const z of ['core', 'sub', 'project']) {
    const zs = es.filter((e) => e.zone === z);
    const mods = new Set(zs.map((e) => e.file));
    lines.push(`${z.padEnd(8)} modules=${mods.size} bits=${zs.length} gaps=${gapList(z).length}`);
  }
  const towers = new Set(es.filter((e) => !isSpecial(e)).map((e) => e.tower));
  const specials = es.filter(isSpecial).length;
  lines.push(`bitmap: ${es.length} / ${towers.size} towers` + (specials ? ` / ${specials} special` : ''));
  lines.push('tools: 图 报 塔 潮 审');
  console.log(lines.join('\n'));
}

function collectHeads() {
  const dir = path.join(LAB, 'test', 'facts');
  const out = [];
  const noZone = [];
  const files = fs.readdirSync(dir).filter((f) => /^f.*\.fl$/i.test(f)).sort();
  for (const f of files) {
    const tower = f.replace(/\.fl$/i, '');
    const lines = fs.readFileSync(path.join(dir, f), 'utf8').split(/\r?\n/);
    let zone = '';
    let hasBits = false;
    for (const l of lines) {
      let m = l.match(/^\s*\/\/\s*zone:\s*(\S+)/);
      if (m) { zone = m[1]; continue; }
      m = l.match(/^\s*\/\/\s*bit(\d+)\s+(\S+\.(?:fl|c|h))\s+(\S+)/);
      if (m) { hasBits = true; out.push({ id: tower.split('_')[0] + '#' + m[1], tower, bit: Number(m[1]), zone, file: m[2].replace(/\\/g, '/'), name: m[3], does: m[3], sample: 'test/facts/' + tower + '.fl' }); }
    }
    if (hasBits && !zone) noZone.push(tower);
  }
  out.sort((a, b) => (a.tower < b.tower ? -1 : a.tower > b.tower ? 1 : a.bit - b.bit));
  return { entries: out, noZone };
}

function cmdMap() {
  const cur = rawBitmap().条目 || [];
  const specials = cur.filter(isSpecial);
  const curTower = cur.filter((e) => !isSpecial(e));
  const { entries: head, noZone } = collectHeads();
  const hk = new Map(head.map((e) => [e.tower + '#' + e.bit, e]));
  const ck = new Map(curTower.map((e) => [e.tower + '#' + e.bit, e]));
  const notReg = head.filter((e) => !ck.has(e.tower + '#' + e.bit));
  const stale = curTower.filter((e) => !hk.has(e.tower + '#' + e.bit));
  const mismatch = [];
  const textDrift = curTower.filter((e) => e.does !== e.name);
  for (const e of curTower) {
    const h = hk.get(e.tower + '#' + e.bit);
    if (!h) continue;
    if (h.file !== e.file || h.name !== e.name || h.zone !== e.zone) mismatch.push(e.id);
  }
  const drift = notReg.length + stale.length + mismatch.length + textDrift.length + noZone.length;
  if (flag('--write')) {
    const out = [...head, ...specials];
    fs.writeFileSync(BITMAP, JSON.stringify({ 条目: out }, null, 2) + '\n', 'utf8');
    console.log(`WROTE test/位图.json bits=${out.length} tower=${head.length} special=${specials.length} noZone=${noZone.length}`);
    if (drift) console.log(`drift not-registered=${notReg.length} stale=${stale.length} mismatch=${mismatch.length} text-drift=${textDrift.length}`);
    return;
  }
  console.log(`head=${head.length} map=${cur.length} special=${specials.length}`);
  console.log(`not-registered=${notReg.length} stale=${stale.length} mismatch=${mismatch.length} text-drift=${textDrift.length} no-zone=${noZone.length}`);
  for (const e of notReg.slice(0, 20)) console.log(`  + ${e.id} ${e.file} ${e.name}`);
  for (const e of stale.slice(0, 20)) console.log(`  - ${e.id} ${e.file} ${e.name}`);
  console.log(`gaps: core=${gapList('core').length} sub=${gapList('sub').length} project=${gapList('project').length}`);
  console.log('VERDICT ' + (drift ? 'drift' : 'consistent'));
  if (drift) process.exitCode = 1;
}

function queryFile(file) {
  const es = bitmap().条目;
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
    return noMatch(g ? `GAP ${norm(file)} (zone=${g.zone}, no bitfields)` : `NO-TRUSTED-INPUT ${norm(file)}`);
  }
  console.log(`${bits[0].file}  [${bits[0].zone}]  ${bits.length} bits`);
  for (const e of bits) console.log(`  ${e.id}  ${e.name}`);
}

function queryFn(fn) {
  const es = bitmap().条目;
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
    if (d) { console.log(`NO-TOWER ${rel}:${d.line} ${d.name}`); process.exitCode = 2; return; }
  }
  return noMatch(`NO-TRUSTED-INPUT fn=${fn}`);
}

function towerInfo(t) {
  const es = bitmap().条目.filter((e) => !isSpecial(e) && e.tower.toLowerCase() === t.toLowerCase());
  if (!es.length) return noMatch('NO-TOWER ' + t);
  const tower = es[0].tower;
  const rel = `test/facts/${tower}.fl`;
  const exists = fs.existsSync(path.join(LAB, rel));
  console.log(`${tower}  ${rel}  bits=${es.length}${exists ? '' : '  MISSING'}`);
  for (const e of es) console.log(`  ${e.id}  ${e.file}  ${e.name}`);
  console.log(`  run:  .\\hlc.exe ${rel.replace(/\//g, '\\')} -o tmp\\${tower}.exe`);
  console.log(`  gate: pwsh -NoProfile -ExecutionPolicy Bypass -File test\\门审.ps1 -Tower ${tower}`);
  if (!exists) process.exitCode = 2;
}

function queryAny(q) {
  const es = bitmap().条目;
  if (!q) return noMatch('NEED-QUERY');
  if (q.includes('#')) {
    const hits = es.filter((e) => e.id.toLowerCase() === q.toLowerCase());
    if (!hits.length) return noMatch('NO-BIT ' + q);
    const e = hits[0];
    console.log(`${e.id}  ${e.zone}  ${e.file}  ${e.name}`);
    if (isSpecial(e)) { console.log('  kind: special'); return; }
    console.log(`  tower:  test/facts/${e.tower}.fl`);
    console.log(`  gate:   pwsh -NoProfile -ExecutionPolicy Bypass -File test\\门审.ps1 -Tower ${e.tower}`);
    return;
  }
  const ql = q.toLowerCase();
  const tws = [...new Set(es.filter((e) => !isSpecial(e)).map((e) => e.tower))];
  const twExact = tws.find((t) => t.toLowerCase() === ql);
  const twPrefix = tws.filter((t) => t.toLowerCase().startsWith(ql));
  if (twExact || (twPrefix.length === 1 && !/[\\/.]/.test(q))) return towerInfo(twExact || twPrefix[0]);
  if (/[\\/]/.test(q) || /\.[A-Za-z0-9]+$/.test(q)) return queryFile(q);
  return queryFn(q);
}

function find() {
  const file = opt('--file');
  const fn = opt('--fn');
  const kw = opt('--kw');
  if (file) return queryFile(file);
  if (fn) return queryFn(fn);
  if (kw) {
    const q = kw.toLowerCase();
    const es = bitmap().条目;
    const hits = es.filter((e) => (e.name + ' ' + e.file).toLowerCase().includes(q));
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
  const hitsTower = bitmap().条目.filter((e) => !isSpecial(e) && e.tower.toLowerCase() === q.toLowerCase());
  if (!q.includes('#') && hitsTower.length) return towerInfo(q);
  return queryAny(q);
}

function gaps() {
  const z = opt('--zone');
  const all = flag('--all');
  const gs = gapList();
  const by = (zz) => gs.filter((g) => g.zone === zz);
  console.log(`gaps: core=${by('core').length} sub=${by('sub').length} project=${by('project').length} total=${gs.length}`);
  const list = z ? by(z) : gs;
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
    let r;
    try {
      r = spawnSync('pwsh', ['-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', GATE, '-Tower', tw], {
        cwd: LAB, encoding: 'utf8', maxBuffer: 32 * 1024 * 1024, timeout: 600000,
      });
    } catch (e) {
      console.log(`GATE ${tw} error=${String(e && e.message || e).slice(0, 80)}`);
      fail = true;
      continue;
    }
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
  if (!files.length) return noMatch('NO-DIFF');
  const es = bitmap().条目;
  const towers = [];
  for (const f of files) {
    const hits = es.filter((e) => norm(e.file) === f);
    if (!hits.length) continue;
    const tws = [...new Set(hits.filter((e) => !isSpecial(e)).map((e) => e.tower))];
    if (!tws.length && hits.some(isSpecial)) { console.log(`  ${f} -> [special]`); continue; }
    console.log(`  ${f} -> ${tws.join(' ')}`);
    towers.push(...tws);
  }
  if (!towers.length) return noMatch('NO-TOWER');
  if (flag('--check')) runGates(towers);
}

function cmdTide() {
  const es = bitmap().条目.filter((e) => !isSpecial(e));
  let towers = [];
  if (flag('--all')) towers = [...new Set(es.map((e) => e.tower))];
  else if (opt('--file')) { const f = norm(opt('--file')); towers = es.filter((e) => norm(e.file) === f).map((e) => e.tower); }
  else if (opt('--tower')) { const t = opt('--tower').toLowerCase(); towers = es.filter((e) => e.tower.toLowerCase() === t).map((e) => e.tower); }
  else if (opt('--bit')) { const id = opt('--bit').toLowerCase(); towers = es.filter((e) => e.id.toLowerCase() === id).map((e) => e.tower); }
  towers = [...new Set(towers)].sort();
  if (!towers.length) return noMatch('NEED-SELECTOR --all|--file <path>|--tower <name>|--bit <id>');
  const cnt = new Map();
  for (const e of es) cnt.set(e.tower, (cnt.get(e.tower) || 0) + 1);
  const outDir = path.join(LAB, 'tmp', 'station-tide');
  fs.mkdirSync(outDir, { recursive: true });
  let ok = 0, red = 0;
  for (const tw of towers) {
    const src = path.join(LAB, 'test', 'facts', tw + '.fl');
    const exe = path.join(outDir, tw + '.exe');
    const bits = cnt.get(tw) || 0;
    try {
      if (!fs.existsSync(src)) { console.log(`RED ${tw} bits=${bits} missing-source`); red++; continue; }
      const c = spawnSync(HLC, [src, '-o', exe], { cwd: LAB, encoding: 'utf8', timeout: 60000, maxBuffer: 16 * 1024 * 1024 });
      if (c.error || c.status !== 0) { console.log(`RED ${tw} bits=${bits} compile=${c.status === null ? 'timeout' : c.status}`); red++; continue; }
      const r = spawnSync(exe, [], { cwd: LAB, encoding: 'utf8', timeout: 60000, maxBuffer: 16 * 1024 * 1024 });
      if (!r.error && r.status === 42) { console.log(`OK ${tw} bits=${bits}`); ok++; }
      else {
        const stdout = String(r.stdout || '');
        const mm = stdout.match(/MASK\s+(\d+)/);
        let extra = '';
        if (mm) {
          const mask = parseInt(mm[1], 10);
          const failed = es.filter((e) => e.tower === tw && !(mask & Math.pow(2, e.bit))).map((e) => e.id);
          extra = ` mask=${mask}` + (failed.length ? ` failed=${failed.join(',')}` : '');
        }
        const out = (stdout + String(r.stderr || '')).split(/\r?\n/).filter(Boolean);
        const last = out.length ? out[out.length - 1].slice(0, 100) : '';
        console.log(`RED ${tw} bits=${bits} exit=${r.status === null ? 'timeout' : r.status}${extra}${last ? ' :: ' + last : ''}`);
        red++;
      }
    } catch (e) {
      console.log(`RED ${tw} bits=${bits} error=${String(e && e.message || e).slice(0, 80)}`);
      red++;
    } finally {
      try { fs.unlinkSync(exe); } catch { }
    }
  }
  console.log(`tide towers=${towers.length} ok=${ok} red=${red}`);
  if (red) process.exitCode = 2;
}

function report() {
  if (flag('--gaps')) return gaps();
  const file = opt('--file');
  const fn = opt('--fn');
  const kw = opt('--kw');
  if (file) return queryFile(file);
  if (fn) return queryFn(fn);
  if (kw) return findKw(kw);
  const q = argv[1] && !argv[1].startsWith('-') ? argv[1] : '';
  return queryAny(q);
}

function findKw(kw) {
  const q = kw.toLowerCase();
  const hits = bitmap().条目.filter((e) => (e.name + ' ' + e.file).toLowerCase().includes(q));
  if (!hits.length) return noMatch(`NO-TRUSTED-INPUT kw=${kw}`);
  for (const e of hits.slice(0, 40)) console.log(`${e.id}  ${e.zone}  ${e.file}  ${e.name}`);
  if (hits.length > 40) console.log(`... ${hits.length - 40} more`);
}

switch (cmd) {
  case 'overview': case 'tiow': case '思考代替文字': case 'status': case 'method': overview(); break;
  case '图': case 'map': cmdMap(); break;
  case '报': case 'report': report(); break;
  case '塔': case 'tower': towerInfo(argv[1] || ''); break;
  case '潮': case 'tide': cmdTide(); break;
  case '审': case 'gate': runGates(argv[1] && !argv[1].startsWith('-') ? [argv[1]] : towersFor('')); break;
  case 'find': find(); break;
  case 'show': show(); break;
  case 'gaps': gaps(); break;
  case 'check': {
    const positional = argv[1] && !argv[1].startsWith('-') ? argv[1] : '';
    runGates(towersFor(positional));
    break;
  }
  case 'changed': changed(); break;
  case 'help': case '--help': case '-h': console.log(USAGE); break;
  default: noMatch(`UNKNOWN ${cmd}\n${USAGE}`);
}
