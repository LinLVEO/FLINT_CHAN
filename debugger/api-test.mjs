                                                                           
                                                                   
  
                                                                            
                                                                          
                                                                           
  
                                                              
                                                                       
                                                                      
                                                                                            
                                                                                         
                                                                                              
                                                                                 
                                                                              
                                                   
  
        
                                                               
                                                                                     
  
              

import { spawn, spawnSync } from 'node:child_process';
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(HERE, '..');
const FLINT = path.join(ROOT, 'hlc.exe');
const SAMPLE = path.join(ROOT, 'test', 'samples', 'dbgvar.fl');
const TMP = path.join(ROOT, 'tmp', 'debugger-test');
const KEEP = process.argv.includes('--keep');
const SAMPLE_REL = 'test\\samples\\dbgvar.fl';

let pass = 0, fail = 0;
const failures = [];
function ck(name, cond, extra) {
  if (cond) { pass++; console.log('  OK   ' + name); }
  else { fail++; failures.push(name + (extra ? ' :: ' + extra : '')); console.log('  FAIL ' + name + (extra ? '   <-- ' + extra : '')); }
}
function section(t) { console.log('\n== ' + t + ' =='); }
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

                                                                        
                                                                         
                                                                        
section('0. build targets');
fs.rmSync(TMP, { recursive: true, force: true });
fs.mkdirSync(TMP, { recursive: true });
const PLAIN = path.join(TMP, 'dbgvar_plain.exe');
const DEBUG = path.join(TMP, 'dbgvar.exe');

function compile(args) {
  const r = spawnSync(FLINT, args, { cwd: ROOT, encoding: 'utf8' });
  if (r.status !== 0) {
    console.log('compiler failed: flint ' + args.join(' ') + '\n' + (r.stdout || '') + (r.stderr || ''));
    process.exit(1);
  }
  return r;
}
compile([SAMPLE, '-o', PLAIN]);
compile(['-debug', SAMPLE, '-o', DEBUG]);
ck('plain product built', fs.existsSync(PLAIN));
ck('debug product built', fs.existsSync(DEBUG));
ck('.dbg.json written next to the product', fs.existsSync(DEBUG + '.dbg.json'));
ck('.tsv written next to the product', fs.existsSync(DEBUG + '.tsv'));

                                                                          
const plainRun = spawnSync(PLAIN, [], { cwd: ROOT, encoding: 'utf8', timeout: 60000 });
const stdoutPlain = (plainRun.stdout || '') + '';
ck('plain run exits 42 (the sample returns 42)', plainRun.status === 42, 'got ' + plainRun.status);
const m = /a=(-?\d+)\s+b=(-?\d+)\s+c=(-?\d+)\s+msg=(\S+)/.exec(stdoutPlain);
ck('plain stdout has the three values + the string', !!m, JSON.stringify(stdoutPlain));
if (!m) { console.log('cannot continue without the judge values'); process.exit(1); }
const WANT = { a: Number(m[1]), b: Number(m[2]), c: Number(m[3]), msg: m[4] };
console.log('  judge values from the program itself: a=' + WANT.a + ' b=' + WANT.b + ' c=' + WANT.c + ' msg=' + WANT.msg);

                                                                          
function readTsv(file) {
  const rows = [];
  for (const ln of fs.readFileSync(file, 'utf8').split(/\r?\n/)) {
    if (!ln || ln.startsWith('#')) continue;
    const c = ln.split('\t');
    if (c.length < 7 || !/^\d+$/.test(c[1])) continue;
    rows.push({ file: c[0], line: Number(c[1]), va: Number(c[4]), len: Number(c[6]) });
  }
  rows.sort((x, y) => x.va - y.va);
  return rows;
}
const ROWS = readTsv(DEBUG + '.tsv');
function firstRowAtOrAfter(file, line) {
  const bn = (s) => path.basename(String(s)).toLowerCase();
  for (const r of ROWS) if (r.line === line && bn(r.file) === bn(file)) return r;                
  for (const r of ROWS) if (r.line >= line && bn(r.file) === bn(file)) return r;
  return null;
}

                                      
const DBG = JSON.parse(fs.readFileSync(DEBUG + '.dbg.json', 'utf8'));
const FUNCS = DBG.functions.slice().sort((x, y) => x.start - y.start);
function funcAt(addr) {
  for (const f of FUNCS) if (addr >= f.start && addr < f.end) return f;
  return null;
}
const MAIN = FUNCS.find((f) => f.name === 'main');
ck('.dbg.json has main', !!MAIN);
const MAINVAR = {};
for (const v of MAIN.vars) MAINVAR[v.name] = v;

                                                                       
const srcText = fs.readFileSync(SAMPLE, 'utf8');
const litMatch = /"([A-Za-z0-9_-]+)";/.exec(srcText);
const LITERAL = litMatch ? litMatch[1] : null;
ck('string literal found in the sample source', !!LITERAL, JSON.stringify(srcText.match(/"[^"]*"/g)));
console.log('  string literal from the sample source: "' + LITERAL + '"');

const BP_LINE = 23;                                   
const CALL_LINE = 24;                           
const LOOP_LINE = 25;                                           

const rowPrint = firstRowAtOrAfter(SAMPLE_REL, BP_LINE);
const rowCall = firstRowAtOrAfter(SAMPLE_REL, CALL_LINE);
const rowLoop = firstRowAtOrAfter(SAMPLE_REL, LOOP_LINE);
ck('tsv has a row for the print line', !!rowPrint && rowPrint.line === BP_LINE);
ck('tsv has a row for the call line', !!rowCall && rowCall.line === CALL_LINE);
ck('tsv has a row for the loop line', !!rowLoop && rowLoop.line === LOOP_LINE);

                                                                               
const STR_HELPER = FUNCS.find((f) => f.name === '_flint_out_str');
const helperRow = ROWS.find((r) => STR_HELPER && r.va >= STR_HELPER.start + (STR_HELPER.frame.prologue.len) &&
                                     r.va < STR_HELPER.end);
ck('found a statement inside _flint_out_str', !!helperRow,
   helperRow ? 'va=0x' + helperRow.va.toString(16) : '.dbg.json has no _flint_out_str');
console.log('  helper bp target: 0x' + (helperRow ? helperRow.va.toString(16) : '?') +
            ' (inside _flint_out_str, range 0x' + (STR_HELPER ? STR_HELPER.start.toString(16) : '?') +
            '-0x' + (STR_HELPER ? STR_HELPER.end.toString(16) : '?') + ')');

                                                                        
                                                                         
                                                                        
section('1. start the debug server');
const srv = spawn(process.execPath, [path.join(HERE, 'server.mjs'), '--port', '0'], {
  cwd: ROOT,
  env: { ...process.env, FLINT_DBG_DIR: path.join(TMP, 'capture') },
  stdio: ['ignore', 'pipe', 'pipe'],
  windowsHide: true,
});
let srvLog = '';
let BASE = null;
const basePromise = new Promise((resolve, reject) => {
  const timer = setTimeout(() => reject(new Error('server did not report a port in 20s:\n' + srvLog)), 20000);
  srv.stdout.setEncoding('utf8');
  srv.stdout.on('data', (d) => {
    srvLog += d;
    const mm = /listening on (http:\/\/127\.0\.0\.1:\d+)/.exec(srvLog);
    if (mm && !BASE) { BASE = mm[1]; clearTimeout(timer); resolve(BASE); }
  });
  srv.stderr.setEncoding('utf8');
  srv.stderr.on('data', (d) => { srvLog += d; });
  srv.on('exit', (code) => { if (!BASE) { clearTimeout(timer); reject(new Error('server exited ' + code + '\n' + srvLog)); } });
});
try {
  BASE = await basePromise;
} catch (e) {
  console.log(String(e.message));
  process.exit(1);
}
console.log('  server: ' + BASE);
ck('server is up', !!BASE);

async function get(p) {
  const r = await fetch(BASE + p);
  return { status: r.status, body: await r.json() };
}
async function post(p, obj) {
  const r = await fetch(BASE + p, {
    method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(obj || {}),
  });
  return { status: r.status, body: await r.json() };
}
async function del(p) {
  const r = await fetch(BASE + p, { method: 'DELETE' });
  return { status: r.status, body: await r.json() };
}

                                                                                 
const EV = [];
function openSse() {
  const req = http.get(BASE + '/api/debug/events', (res) => {
    res.setEncoding('utf8');
    let buf = '';
    res.on('data', (d) => {
      buf += d;
      let i;
      while ((i = buf.indexOf('\n\n')) >= 0) {
        const chunk = buf.slice(0, i);
        buf = buf.slice(i + 2);
        const ev = /^event: (.+)$/m.exec(chunk);
        const dm = /^data: (.+)$/m.exec(chunk);
        if (!ev) continue;
        let data = null;
        try { data = dm ? JSON.parse(dm[1]) : null; } catch { data = null; }
        EV.push({ event: ev[1], data });
      }
    });
  });
  req.on('error', () => {});
  return req;
}
const sseReq = openSse();
await sleep(100);

                                                                              
                                                                                
                                                                     
function openSseFor(sid) {
  const evs = [];
  const req = http.get(BASE + '/api/debug/events?sessionId=' + encodeURIComponent(sid), (res) => {
    res.setEncoding('utf8');
    let buf = '';
    res.on('data', (d) => {
      buf += d;
      let i;
      while ((i = buf.indexOf('\n\n')) >= 0) {
        const chunk = buf.slice(0, i);
        buf = buf.slice(i + 2);
        const ev = /^event: (.+)$/m.exec(chunk);
        const dm = /^data: (.+)$/m.exec(chunk);
        if (!ev) continue;
        let data = null;
        try { data = dm ? JSON.parse(dm[1]) : null; } catch { data = null; }
        evs.push({ event: ev[1], data });
      }
    });
  });
  req.on('error', () => {              });
  return { events: () => evs, close: () => { try { req.destroy(); } catch {              } } };
}

async function waitEvent(from, pred, ms = 8000, what = 'event') {
  const t0 = Date.now();
  let i = from;
  while (Date.now() - t0 < ms) {
    for (; i < EV.length; i++) if (pred(EV[i])) return { ev: EV[i], index: i + 1 };
    await sleep(25);
  }
  return { ev: null, index: i, detail: 'timeout waiting for ' + what + ' (saw ' + JSON.stringify(EV.slice(from).map((e) => e.event)) + ')' };
}

                                                                        
                                                                         
                                                                        
section('2. R-D-01 launch + stopOnEntry');
const lp = await post('/api/debug/launch', { exe: DEBUG, stopOnEntry: true });
ck('launch returns sessionId + pid', lp.status === 200 && !!lp.body.sessionId && Number.isInteger(lp.body.pid),
   JSON.stringify(lp.body));
const SID = lp.body.sessionId;
const PID = lp.body.pid;

let st = (await get('/api/debug/state')).body;
ck('state has running/pid', st.ok === true && st.pid === PID && typeof st.running === 'boolean', JSON.stringify(st));
for (let i = 0; i < 100 && st.stopped == null; i++) { await sleep(50); st = (await get('/api/debug/state')).body; }
ck('stopOnEntry: stopped at the entry', !!st.stopped && (st.stopped.reason === 'entry' || st.stopped.reason === 'breakpoint'),
   JSON.stringify(st.stopped));
ck('state.running is false while stopped', st.running === false);
ck('state.stopped.threadId is present', !!(st.stopped && Number.isInteger(st.stopped.threadId)));

                                                                        
                                                                         
                                                                        
section('3. R-D-05 breakpoints');
const bp1 = await post('/api/debug/breakpoints', { sessionId: SID, file: SAMPLE_REL, line: BP_LINE });
ck('bp file+line verified', bp1.body.verified === true, JSON.stringify(bp1.body));
ck('bp resolvedAddr == the .tsv va for that line (0x' + rowPrint.va.toString(16) + ')',
   bp1.body.resolvedAddr === rowPrint.va, 'got 0x' + Number(bp1.body.resolvedAddr).toString(16));
const BP1_ID = bp1.body.id;

const bpBad = await post('/api/debug/breakpoints', { sessionId: SID, file: SAMPLE_REL, line: 9999 });
ck('bp for a line with no statement -> verified:false', bpBad.body.verified === false && bpBad.body.resolvedAddr === null,
   JSON.stringify(bpBad.body));
ck('bp for a missing line returns no id (nothing installed)', bpBad.body.id === null);

const bpHelper = await post('/api/debug/breakpoints', { sessionId: SID, addr: helperRow.va });
ck('bp by addr verified', bpHelper.body.verified === true && bpHelper.body.resolvedAddr === helperRow.va,
   JSON.stringify(bpHelper.body));
const BP_HELPER_ID = bpHelper.body.id;

                                                                        
                                                                          
                                                                        
section('4. continue -> stop on the print line');
let cursor = EV.length;
const rs1 = await post('/api/debug/resume', { sessionId: SID, mode: 'continue' });
ck('resume continue accepted', rs1.body.ok === true, JSON.stringify(rs1.body));
let w = await waitEvent(cursor, (e) => e.event === 'stopped', 10000, 'stop on the print line');
ck('stopped with reason "breakpoint"', !!w.ev && w.ev.data.reason === 'breakpoint', w.detail || JSON.stringify(w.ev && w.ev.data));
if (w.ev) cursor = w.index;
const pt = w.ev ? w.ev.data : null;
ck('stopped.addr == the resolved .tsv va', !!pt && pt.addr === rowPrint.va, pt && '0x' + Number(pt.addr).toString(16));
ck('stopped.file matches the .tsv row', !!pt && pt.file === rowPrint.file, pt && pt.file);
ck('stopped.line matches the requested line', !!pt && pt.line === BP_LINE, pt && pt.line);
const stHere = (await get('/api/debug/state')).body;
ck('R-D-03 state.stopped reports the same file/line',
   stHere.stopped && stHere.stopped.file === rowPrint.file && stHere.stopped.line === BP_LINE,
   JSON.stringify(stHere.stopped));

                                                                         
const vars = (await get('/api/debug/variables?frameId=0')).body;
const byName = {};
for (const v of vars.variables || []) byName[v.name] = v;
ck('variables lists the four declared names', ['a', 'b', 'c', 'msg'].every((n) => byName[n]),
   JSON.stringify((vars.variables || []).map((v) => v.name)));
for (const [name, want] of [['a', WANT.a], ['b', WANT.b], ['c', WANT.c]]) {
  const v = byName[name];
  ck('variable ' + name + ' value == the program\'s own print (' + want + ')',
     !!v && v.available === true && v.value === want, JSON.stringify(v));
  ck('variable ' + name + ' reports the .dbg.json slot/type',
     !!v && v.slot === MAINVAR[name].slot && v.type === MAINVAR[name].type,
     v && JSON.stringify({ slot: v.slot, type: v.type, wantSlot: MAINVAR[name].slot, wantType: MAINVAR[name].type }));
  ck('variable ' + name + ' has a readable address', !!v && Number.isInteger(v.address) && v.address > 0);
}
ck('msg is a pointer with a non-zero value', !!byName.msg && byName.msg.available === true && byName.msg.value > 0x10000,
   JSON.stringify(byName.msg));
ck('a declared-but-not-yet-reached variable is unavailable (never a fake 0)',
   !!byName.d && byName.d.available === false && byName.d.value === null && typeof byName.d.reason === 'string',
   JSON.stringify(byName.d));
ck('every unavailable variable has a reason and a null value',
   (vars.variables || []).every((v) => v.available === true || (v.value === null && typeof v.reason === 'string' && v.reason.length > 0)),
   JSON.stringify((vars.variables || []).filter((v) => !v.available)));

                                                                              
const msgPtr = byName.msg && byName.msg.available ? byName.msg.value : null;
const memStr = (await get('/api/debug/memory?addr=' + msgPtr + '&len=' + (LITERAL.length + 1))).body;
const asBytes = Buffer.from(memStr.bytes || '', 'hex');
ck('R-D-15 memory at msg.value starts with the source literal "' + LITERAL + '"',
   asBytes.subarray(0, LITERAL.length).toString('latin1') === LITERAL, JSON.stringify(memStr.bytes));
ck('memory .ascii field matches the literal', (memStr.ascii || '').startsWith(LITERAL), JSON.stringify(memStr.ascii));
const memPtr = (await get('/api/debug/memory?addr=' + byName.msg.address + '&len=8')).body;
const ptrBytes = Buffer.from(memPtr.bytes || '', 'hex');
ck('memory at msg.address holds the pointer value (8 bytes, little endian)',
   ptrBytes.length === 8 && Number(ptrBytes.readBigUInt64LE(0)) === msgPtr,
   'bytes=' + memPtr.bytes + ' want=' + msgPtr);
const tooBig = await get('/api/debug/memory?addr=' + msgPtr + '&len=65537');
ck('memory refuses len > 65536', tooBig.status === 400, JSON.stringify(tooBig.body).slice(0, 120));

                                  
const stackMain = (await get('/api/debug/stack')).body;
ck('stack returns an array of frames', Array.isArray(stackMain.frames));
ck('stack at the print line is exactly one frame (main has no caller)',
   stackMain.frames.length === 1 && stackMain.frames[0].func === 'main', JSON.stringify(stackMain.frames));
ck('stack frame func name comes from .dbg.json', FUNCS.some((f) => f.name === stackMain.frames[0].func));
const regsMain = (await get('/api/debug/registers')).body;
ck('R-D-16 register file has 18 entries (16 GPR + rip + eflags)',
   !!(regsMain.regs && Object.keys(regsMain.regs).length === 18), JSON.stringify(Object.keys(regsMain.regs || {})));
ck('R-D-16 rip is inside main at this stop', regsMain.regs.rip >= MAIN.start && regsMain.regs.rip < MAIN.end,
   '0x' + Number(regsMain.regs.rip).toString(16));
ck('R-D-16 rip is inside a .dbg.json function', !!funcAt(regsMain.regs.rip));

                                                              
const bplist = (await get('/api/debug/breakpoints')).body;
const bpHit = (bplist.breakpoints || []).find((b) => b.id === BP1_ID);
ck('R-D-07 list contains the print-line bp', !!bpHit, JSON.stringify(bplist.breakpoints));
ck('R-D-07 hits counter is >= 1', !!bpHit && bpHit.hits >= 1, bpHit && 'hits=' + bpHit.hits);
ck('R-D-07 list entry carries file+line', !!bpHit && bpHit.file === rowPrint.file && bpHit.line === rowPrint.line,
   bpHit && JSON.stringify({ file: bpHit.file, line: bpHit.line }));

            
const th = (await get('/api/debug/threads')).body;
ck('R-D-11 threads list is non-empty', Array.isArray(th.threads) && th.threads.length >= 1, JSON.stringify(th));
ck('R-D-11 threads contains the main thread', (th.threads || []).some((t) => t.name === 'main'), JSON.stringify(th.threads));
ck('at most one thread is reported as stopped', (th.threads || []).filter((t) => t.stopped).length <= 1);

                                                                        
                                                                         
                                                                        
section('5. R-D-12 multi-frame stack inside _flint_out_str');
cursor = EV.length;
await post('/api/debug/resume', { sessionId: SID, mode: 'continue' });
w = await waitEvent(cursor, (e) => e.event === 'stopped', 10000, 'helper breakpoint');
ck('hit the helper breakpoint', !!w.ev && w.ev.data.reason === 'breakpoint', w.detail);
if (w.ev) cursor = w.index;
const helperStop = w.ev ? w.ev.data : null;
ck('helper stop addr == the requested .tsv va', !!helperStop && helperStop.addr === helperRow.va,
   helperStop && '0x' + Number(helperStop.addr).toString(16));
ck('helper stop addr is inside _flint_out_str (from .dbg.json)',
   !!helperStop && !!funcAt(helperStop.addr) && funcAt(helperStop.addr).name === '_flint_out_str',
   helperStop && (funcAt(helperStop.addr) || {}).name);

const stackHelp = (await get('/api/debug/stack')).body;
ck('stack has >= 2 frames (the rbp chain reaches the caller)', stackHelp.frames.length >= 2,
   'frames=' + JSON.stringify(stackHelp.frames.map((f) => f.func)));
ck('frame 0 is _flint_out_str', stackHelp.frames[0] && stackHelp.frames[0].func === '_flint_out_str',
   JSON.stringify(stackHelp.frames[0]));
ck('frame 1 is main (the caller)', stackHelp.frames[1] && stackHelp.frames[1].func === 'main',
   JSON.stringify(stackHelp.frames[1]));
ck('the walk stops at main (it never invents an ntdll frame)',
   stackHelp.frames.length === 2, JSON.stringify(stackHelp.frames.map((f) => f.func)));
ck('the stack response says whether it was truncated', typeof stackHelp.truncated === 'boolean');

const varsCaller = (await get('/api/debug/variables?frameId=1')).body;
const callerByName = {};
for (const v of varsCaller.variables || []) callerByName[v.name] = v;
ck('cross-frame: frame 1 variables include a/b/c/msg', ['a', 'b', 'c', 'msg'].every((n) => callerByName[n]),
   JSON.stringify(Object.keys(callerByName)));
ck('cross-frame read: a == the program print (' + WANT.a + ')',
   !!callerByName.a && callerByName.a.available === true && callerByName.a.value === WANT.a,
   JSON.stringify(callerByName.a));
ck('cross-frame read: b == ' + WANT.b, !!callerByName.b && callerByName.b.value === WANT.b, JSON.stringify(callerByName.b));
ck('cross-frame read: c == ' + WANT.c, !!callerByName.c && callerByName.c.value === WANT.c, JSON.stringify(callerByName.c));
ck('cross-frame read: msg pointer is non-zero', !!callerByName.msg && callerByName.msg.value > 0x10000,
   JSON.stringify(callerByName.msg));
const regsHelp = (await get('/api/debug/registers')).body;
ck('registers.rip is inside _flint_out_str', !!funcAt(regsHelp.regs.rip) && funcAt(regsHelp.regs.rip).name === '_flint_out_str',
   '0x' + Number(regsHelp.regs.rip).toString(16));

                                                                        
                                                                            
                                                                        
section('6. R-D-06 delete a breakpoint / original byte restored');
                                                                                  
                                                                                  
                                                                                      
const undoAddr = rowLoop.va;
const origByte = (await get('/api/debug/memory?addr=' + undoAddr + '&len=1')).body.bytes;
const tmpBp = await post('/api/debug/breakpoints', { sessionId: SID, addr: undoAddr });
ck('temporary bp by addr installed', tmpBp.body.verified === true, JSON.stringify(tmpBp.body));
const ccByte = (await get('/api/debug/memory?addr=' + undoAddr + '&len=1')).body.bytes;
ck('the address holds 0xcc while the bp exists', ccByte === 'cc', ccByte);
const delTmp = await del('/api/debug/breakpoints/' + tmpBp.body.id);
ck('DELETE the temporary bp returns restored:true', delTmp.body.ok === true && delTmp.body.restored === true,
   JSON.stringify(delTmp.body));
const backByte = (await get('/api/debug/memory?addr=' + undoAddr + '&len=1')).body.bytes;
ck('the exact original byte came back after DELETE', backByte === origByte, 'orig=' + origByte + ' now=' + backByte);

const delr = await del('/api/debug/breakpoints/' + BP_HELPER_ID);
ck('DELETE the helper bp returns restored:true', delr.body.ok === true && delr.body.restored === true,
   JSON.stringify(delr.body));
const listNoHelper = (await get('/api/debug/breakpoints')).body;
ck('deleted bp is gone from the list', !(listNoHelper.breakpoints || []).some((b) => b.id === BP_HELPER_ID),
   JSON.stringify(listNoHelper.breakpoints));

                                                                        
                                                                         
                                                                        
section('7. R-D-09 stepOut');
cursor = EV.length;
const so = await post('/api/debug/resume', { sessionId: SID, mode: 'stepOut' });
ck('stepOut accepted', so.body.ok === true, JSON.stringify(so.body));
w = await waitEvent(cursor, (e) => e.event === 'stopped', 8000, 'stepOut stop');
ck('stepOut stops with reason "step"', !!w.ev && w.ev.data.reason === 'step', w.detail);
if (w.ev) cursor = w.index;
const ripOut = ((await get('/api/debug/registers')).body.regs || {}).rip;
ck('after stepOut we are back in main', !!funcAt(ripOut) && funcAt(ripOut).name === 'main', funcAt(ripOut) && funcAt(ripOut).name);
ck('and the stop address is inside main', ripOut >= MAIN.start && ripOut < MAIN.end,
   '0x' + Number(ripOut).toString(16));

                                                                        
                                                                          
                                                                        
section('8. R-D-09 stepIn + stepOver');
const ripLineStart = ((await get('/api/debug/registers')).body.regs || {}).rip;
cursor = EV.length;
const si = await post('/api/debug/resume', { sessionId: SID, mode: 'stepIn' });
ck('stepIn accepted', si.body.ok === true, JSON.stringify(si.body));
w = await waitEvent(cursor, (e) => e.event === 'stopped', 8000, 'stepIn stop');
ck('stepIn stops with reason "step"', !!w.ev && w.ev.data.reason === 'step', w.detail);
if (w.ev) cursor = w.index;
const ripAfterIn = ((await get('/api/debug/registers')).body.regs || {}).rip;
ck('stepIn advanced rip', ripAfterIn > ripLineStart, '0x' + ripLineStart.toString(16) + ' -> 0x' + ripAfterIn.toString(16));
ck('stepIn stayed inside main', !!funcAt(ripAfterIn) && funcAt(ripAfterIn).name === 'main', funcAt(ripAfterIn) && funcAt(ripAfterIn).name);
const lineAtIn = (await get('/api/debug/state')).body.stopped.line;

cursor = EV.length;
const sov = await post('/api/debug/resume', { sessionId: SID, mode: 'stepOver' });
ck('stepOver accepted', sov.body.ok === true, JSON.stringify(sov.body));
w = await waitEvent(cursor, (e) => e.event === 'stopped', 8000, 'stepOver stop');
ck('stepOver stops with reason "step"', !!w.ev && w.ev.data.reason === 'step', w.detail);
if (w.ev) cursor = w.index;
const ripAfterOver = ((await get('/api/debug/registers')).body.regs || {}).rip;
const lineAfterOver = w.ev ? w.ev.data.line : null;
ck('stepOver made progress (line advanced, or same line with a larger addr)',
   (lineAfterOver != null && lineAtIn != null && lineAfterOver > lineAtIn) || ripAfterOver > ripAfterIn,
   'line ' + lineAtIn + ' -> ' + lineAfterOver + ', rip 0x' + ripAfterIn.toString(16) + ' -> 0x' + ripAfterOver.toString(16));
ck('stepOver stayed inside main', !!funcAt(ripAfterOver) && funcAt(ripAfterOver).name === 'main',
   funcAt(ripAfterOver) && funcAt(ripAfterOver).name);

                                                                        
                                                                          
                                                                        
section('9. stepOver across a call to bump()');
const bpCall = await post('/api/debug/breakpoints', { sessionId: SID, file: SAMPLE_REL, line: CALL_LINE });
ck('bp on the call line resolves to the .tsv va', bpCall.body.verified === true && bpCall.body.resolvedAddr === rowCall.va,
   JSON.stringify(bpCall.body));
cursor = EV.length;
await post('/api/debug/resume', { sessionId: SID, mode: 'continue' });
w = await waitEvent(cursor, (e) => e.event === 'stopped', 10000, 'call-line breakpoint');
ck('stopped on the call line', !!w.ev && w.ev.data.reason === 'breakpoint' && w.ev.data.line === CALL_LINE, w.detail);
if (w.ev) cursor = w.index;
const ripAtCall = (await get('/api/debug/registers')).body.regs.rip;
cursor = EV.length;
const sov2 = await post('/api/debug/resume', { sessionId: SID, mode: 'stepOver' });
ck('stepOver over the call accepted', sov2.body.ok === true, JSON.stringify(sov2.body));
w = await waitEvent(cursor, (e) => e.event === 'stopped', 8000, 'stepOver-over-call stop');
ck('stepOver over the call stops with reason "step"', !!w.ev && w.ev.data.reason === 'step', w.detail);
if (w.ev) cursor = w.index;
const ripAfterCall = (await get('/api/debug/registers')).body.regs.rip;
ck('stepOver did NOT step into bump (frame 0 is still main)',
   !!funcAt(ripAfterCall) && funcAt(ripAfterCall).name === 'main', funcAt(ripAfterCall) && funcAt(ripAfterCall).name);
ck('stepOver landed on a later source line (the while)',
   !!w.ev && w.ev.data.line > CALL_LINE, w.ev && ('line ' + CALL_LINE + ' -> ' + w.ev.data.line));
ck('the one-shot step breakpoint used main\'s next statement, not a TF walk',
   sov2.body.effectiveMode === 'stepOver' && Number.isInteger(sov2.body.tempAddr) && sov2.body.tempAddr > ripAtCall,
   JSON.stringify(sov2.body));
const stackAfter = (await get('/api/debug/stack')).body;
ck('after the stepOver the stack is a single main frame',
   stackAfter.frames.length === 1 && stackAfter.frames[0].func === 'main', JSON.stringify(stackAfter.frames.map((f) => f.func)));

                                                                        
                                                                         
                                                                        
section('10. R-D-03 running state + R-D-10 pause');
const rsc = await post('/api/debug/resume', { sessionId: SID, mode: 'continue' });
ck('continue from the loop line returns ok', rsc.body.ok === true, JSON.stringify(rsc.body));
await sleep(30);
const stRun = (await get('/api/debug/state')).body;
ck('while running: state.running == true', stRun.running === true, JSON.stringify(stRun));
ck('while running: state.stopped == null', stRun.stopped === null, JSON.stringify(stRun.stopped));

await sleep(50);
cursor = EV.length;
const pz = await post('/api/debug/pause');
ck('pause accepted', pz.body.ok === true, JSON.stringify(pz.body));
w = await waitEvent(cursor, (e) => e.event === 'stopped' && e.data.reason === 'pause', 8000, 'pause stop');
ck('pause stops the target with reason "pause"', !!w.ev, w.detail);
if (w.ev) cursor = w.index;
const stPause = (await get('/api/debug/state')).body;
ck('state after pause: stopped.reason == "pause"', !!stPause.stopped && stPause.stopped.reason === 'pause',
   JSON.stringify(stPause.stopped));

                                                                        
                                                                         
                                                                        
section('11. SSE output events');
const expectedText = 'a=' + WANT.a + ' b=' + WANT.b + ' c=' + WANT.c + ' msg=' + WANT.msg;
let outEv = null;
for (let i = 0; i < 200 && !outEv; i++) {
  outEv = EV.find((e) => e.event === 'output' && e.data && e.data.stream === 'stdout');
  if (!outEv) await sleep(25);
}
ck('output events are emitted for the target stdout', !!outEv,
   'events=' + JSON.stringify(EV.filter((e) => e.event === 'output').map((e) => e.data)));
const allOut = EV.filter((e) => e.event === 'output' && e.data.stream === 'stdout').map((e) => e.data.text).join('');
ck('concatenated output contains "' + expectedText + '"', allOut.includes(expectedText), JSON.stringify(allOut));
ck('output was split into one or more chunks (the file is tailed, not piped)',
   EV.filter((e) => e.event === 'output').length >= 1);

                                                                        
                                                                          
                                                                        
section('12. R-D-04 terminate');
cursor = EV.length;
const tr = await post('/api/debug/terminate', { sessionId: SID });
ck('terminate returns ok', tr.body.ok === true, JSON.stringify(tr.body));
ck('terminate reports an exit code', Number.isInteger(tr.body.exitCode), JSON.stringify(tr.body));
w = await waitEvent(cursor, (e) => e.event === 'exited', 8000, 'exited event');
ck('an exited event was emitted', !!w.ev, w.detail);
if (w.ev) ck('exited carries an integer exitCode', Number.isInteger(w.ev.data.exitCode), JSON.stringify(w.ev.data));

let alive = true;
try { process.kill(PID, 0); } catch { alive = false; }
if (alive) {
  await sleep(300);
  try { process.kill(PID, 0); } catch { alive = false; }
}
ck('the target process is gone (process.kill(pid,0) throws)', alive === false, 'pid ' + PID + ' still alive');
const stEnd = (await get('/api/debug/state')).body;
ck('state after terminate: not running, no stop', stEnd.running === false && stEnd.stopped === null,
   JSON.stringify(stEnd));

                                                                        
                                                                         
                                                                        
section('13. R-D-14 evaluate');

async function pollState(pred, ms, what) {
  const t0 = Date.now();
  let s = null;
  while (Date.now() - t0 < ms) {
    s = (await get('/api/debug/state')).body;
    if (pred(s)) return s;
    await sleep(25);
  }
  return s;
}

async function launchStoppedAt(file, line) {
  const lp = await post('/api/debug/launch', { exe: DEBUG, stopOnEntry: true });
  if (lp.status !== 200) throw new Error('launch failed: ' + JSON.stringify(lp.body));
  let s = await pollState((x) => x.stopped != null, 10000, 'entry stop');
  if (!s || !s.stopped) throw new Error('no entry stop');
  if (line != null) {
    const b = await post('/api/debug/breakpoints', { file, line });
    if (b.body.verified !== true) throw new Error('bp not verified: ' + JSON.stringify(b.body));
    await post('/api/debug/resume', { mode: 'continue' });
    s = await pollState((x) => x.stopped != null && x.stopped.line === line, 10000, 'line stop');
    if (!s || !s.stopped) throw new Error('no stop at line ' + line);
  }
  return lp.body.sessionId;
}

const eSid = await launchStoppedAt(SAMPLE_REL, BP_LINE);
ck('evaluate session stopped on the print line', (await get('/api/debug/state')).body.stopped.line === BP_LINE);

const eV = async (expr) => post('/api/debug/evaluate', { sessionId: eSid, expr });
let e = await eV('a + b');
ck('evaluate "a + b" == the program\'s own a+b (' + ((WANT.a + WANT.b) | 0) + ')',
   e.status === 200 && e.body.value === ((WANT.a + WANT.b) | 0), JSON.stringify(e.body));
ck('evaluate "a + b" reports type int', e.body.type === 'int', e.body.type);
e = await eV('c / 3');
ck('evaluate "c / 3" == the program\'s own c/3 (' + Math.trunc(WANT.c / 3) + ')',
   e.body.value === Math.trunc(WANT.c / 3), JSON.stringify(e.body));
e = await eV('c % 7');
ck('evaluate "c % 7" == the program\'s own c%7 (' + (WANT.c % 7) + ')',
   e.body.value === WANT.c % 7, JSON.stringify(e.body));
e = await eV('(c + 2147483647 + 1)');
ck('evaluate wraps int overflow like FLINT (32-bit)',
   e.body.value === ((WANT.c + 2147483647 + 1) | 0), JSON.stringify(e.body));
e = await eV('a == 1234 ? 7 : 9');
ck('evaluate honours the ternary with the program value of a',
   e.body.value === (WANT.a === 1234 ? 7 : 9), JSON.stringify(e.body));

let built = '';
let charTypes = true;
for (let i = 0; i < LITERAL.length; i++) {
  const r = await eV('msg[' + i + ']');
  if (r.status !== 200) { charTypes = false; break; }
  built += String.fromCharCode(r.body.value);
  if (r.body.type !== 'char') charTypes = false;
}
ck('evaluate msg[0..n] spells the source literal "' + LITERAL + '"', built === LITERAL, JSON.stringify(built));
ck('every msg[i] is typed char (1 byte)', charTypes);
const deref = await eV('*(msg + 4)');
const idx4 = await eV('msg[4]');
ck('evaluate *(msg + 4) == msg[4] == the 5th source literal byte',
   deref.body.value === idx4.body.value && deref.body.value === LITERAL.charCodeAt(4),
   JSON.stringify({ deref: deref.body, idx4: idx4.body, want: LITERAL.charCodeAt(4) }));
const ptr = await eV('msg');
ck('evaluate a pointer gives value + address and a pointer type',
   /char\s*\*$/.test(ptr.body.type) && Number.isInteger(ptr.body.value) && ptr.body.address === ptr.body.value,
   JSON.stringify(ptr.body));

e = await eV('a > c');
ck('evaluate "a > c" uses the program values', e.body.value === ((WANT.a > WANT.c) ? 1 : 0), JSON.stringify(e.body));
e = await eV('b < 0');
ck('evaluate "b < 0" uses the program value of b', e.body.value === ((WANT.b < 0) ? 1 : 0), JSON.stringify(e.body));

e = await eV('1/0');
ck('evaluate 1/0 => 400 E-EVAL (never a fake 0)', e.status === 400 && e.body.code === 'E-EVAL', JSON.stringify(e.body));
e = await eV('nope + 1');
ck('evaluate an unknown name => E-EVAL', e.status === 400 && e.body.code === 'E-EVAL' && /unknown identifier/.test(e.body.message),
   JSON.stringify(e.body));
e = await eV('msg.x');
ck('evaluate .field => E-EVAL: no field table', e.status === 400 && e.body.code === 'E-EVAL' && /no field table/.test(e.body.message),
   JSON.stringify(e.body));
e = await eV('&a');
ck('evaluate &a => E-EVAL: address-of is explicitly unsupported',
   e.status === 400 && e.body.code === 'E-EVAL' && /address-of/.test(e.body.message), JSON.stringify(e.body));
const trEval = await post('/api/debug/terminate', { sessionId: eSid });
ck('evaluate session terminates', trEval.body.ok === true && Number.isInteger(trEval.body.exitCode), JSON.stringify(trEval.body));

                                                                        
                                                                         
                                                                        
section('14. R-D-08 conditional breakpoints / hit counts');

                                                   
const cSid = await launchStoppedAt(SAMPLE_REL, null);
let cbp = await post('/api/debug/breakpoints', { file: SAMPLE_REL, line: BP_LINE });
let cset = await post('/api/debug/breakpoints/' + cbp.body.id + '/condition', { expr: 'a == 1234' });
ck('condition API accepts {expr}', cset.status === 200 && cset.body.ok === true && cset.body.expr === 'a == 1234',
   JSON.stringify(cset.body));
await post('/api/debug/resume', { sessionId: cSid, mode: 'continue' });
let cs = await pollState((x) => x.stopped != null, 10000, 'true-condition stop');
ck('condition a == 1234 stops at the breakpoint', !!cs.stopped && cs.stopped.reason === 'breakpoint' && cs.stopped.line === BP_LINE,
   JSON.stringify(cs.stopped));
ck('a true condition does not report a conditionError', !!cs.stopped && cs.stopped.conditionError == null,
   JSON.stringify(cs.stopped));
let clist = (await get('/api/debug/breakpoints')).body.breakpoints || [];
ck('the conditional breakpoint is listed with its expression and hits=1',
   clist.some((b) => b.id === cbp.body.id && b.condition === 'a == 1234' && b.hits === 1), JSON.stringify(clist));
await post('/api/debug/terminate', { sessionId: cSid });

                                                                             
const fSid = await launchStoppedAt(SAMPLE_REL, null);
const fsse = openSseFor(fSid);
await sleep(120);
const fBaseSeq = Math.max(0, ...fsse.events().map((x) => (x.data && x.data.seq) || 0));
let fbp = await post('/api/debug/breakpoints', { file: SAMPLE_REL, line: BP_LINE });
let fset = await post('/api/debug/breakpoints/' + fbp.body.id + '/condition', { expr: 'a == 999' });
ck('false condition installed', fset.body.ok === true && fset.body.expr === 'a == 999', JSON.stringify(fset.body));
const tFalse = Date.now();
await post('/api/debug/resume', { sessionId: fSid, mode: 'continue' });
let fst = await pollState((x) => x.exited !== null, 30000, 'exit after false condition');
ck('a == 999 does NOT stop: the target ran to exit', fst.exited === plainRun.status,
   JSON.stringify({ exited: fs.exited, want: plainRun.status, stopped: fst.stopped, ms: Date.now() - tFalse }));
ck('no stopped state was observable while the false condition auto-continued', fst.stopped === null, JSON.stringify(fs.stopped));
const fEvents = fsse.events().filter((x) => !x.data || x.data.seq == null || x.data.seq > fBaseSeq);
ck('false condition emitted an exited event (never a stopped event)',
   fEvents.some((x) => x.event === 'exited' && x.data.exitCode === plainRun.status) &&
   !fEvents.some((x) => x.event === 'stopped'),
   JSON.stringify(fEvents.map((x) => x.event)));
fsse.close();
{
  const fl = (await get('/api/debug/breakpoints')).body.breakpoints || [];
  ck('the false-condition breakpoint counted exactly one hit', fl.some((b) => b.id === fbp.body.id && b.hits === 1),
     JSON.stringify(fl));
}
await post('/api/debug/terminate', { sessionId: fSid });

                                                                                
                                                                                 
const hSid = await launchStoppedAt(SAMPLE_REL, null);
const hbp = await post('/api/debug/breakpoints', { file: SAMPLE_REL, line: LOOP_LINE });
const hset = await post('/api/debug/breakpoints/' + hbp.body.id + '/condition', { hitCount: 2 });
ck('condition API accepts {hitCount:2}', hset.status === 200 && hset.body.hitCount === 2, JSON.stringify(hset.body));
const tHit = Date.now();
await post('/api/debug/resume', { sessionId: hSid, mode: 'continue' });
const hs = await pollState((x) => x.stopped != null, 15000, 'second hit');
ck('hitCount:2 stops only at the second hit (first one auto-continued)',
   !!hs.stopped && hs.stopped.reason === 'breakpoint' && hs.stopped.line === LOOP_LINE, JSON.stringify(hs.stopped));
const hlist = (await get('/api/debug/breakpoints')).body.breakpoints || [];
const hb = hlist.find((b) => b.id === hbp.body.id);
ck('hitCount:2 breakpoint counted exactly 2 hits', !!hb && hb.hits === 2, JSON.stringify(hb));
ck('hitCount:2 stop happened after the second hit, not before', !!hs.stopped && (Date.now() - tHit) >= 0 && hb && hb.hits === 2);
await post('/api/debug/terminate', { sessionId: hSid });

                                                                        
                                                                         
                                                                        
section('15. R-D-02 attach');
const attProc = spawn(DEBUG, [], { cwd: TMP, stdio: 'ignore', windowsHide: true });
await sleep(120);
ck('attached target is running before attach', (() => { try { process.kill(attProc.pid, 0); return true; } catch { return false; } })());
const at = await post('/api/debug/attach', { pid: attProc.pid });
ck('attach returns {sessionId,pid,mode:"attach"}',
   at.status === 200 && !!at.body.sessionId && at.body.pid === attProc.pid && at.body.mode === 'attach',
   JSON.stringify(at.body));
ck('attach resolved the exe path and loaded the .dbg.json symbols',
   at.body.artifacts && at.body.artifacts.functions > 0 && at.body.artifacts.statements > 0,
   JSON.stringify(at.body.artifacts));
const attSid = at.body.sessionId;
let ast = await pollState((x) => x.stopped != null, 10000, 'attach break-in');
ck('attach breaks the target in (stopped state)', !!ast.stopped, JSON.stringify(ast));
ck('state reports mode:"attach"', ast.mode === 'attach', JSON.stringify(ast));
const abp = await post('/api/debug/breakpoints', { sessionId: attSid, file: SAMPLE_REL, line: LOOP_LINE });
ck('attach: breakpoint by file+line is verified', abp.status === 200 && abp.body.verified === true,
   JSON.stringify(abp.body));
await post('/api/debug/resume', { sessionId: attSid, mode: 'continue' });
ast = await pollState((x) => x.stopped != null && x.stopped.reason === 'breakpoint', 15000, 'attach bp hit');
ck('attach: continue hits the breakpoint in the loop', !!ast.stopped && ast.stopped.line === LOOP_LINE,
   JSON.stringify(ast.stopped));
const avars = (await get('/api/debug/variables?frameId=0')).body;
const aby = {};
for (const v of avars.variables || []) aby[v.name] = v;
ck('attach: variables read the attached program\'s own a (' + WANT.a + ')',
   !!aby.a && aby.a.available === true && aby.a.value === WANT.a, JSON.stringify(aby.a));
ck('attach: variables read b (' + WANT.b + ')', !!aby.b && aby.b.value === WANT.b, JSON.stringify(aby.b));
ck('attach: variables read c (' + WANT.c + ')', !!aby.c && aby.c.value === WANT.c, JSON.stringify(aby.c));
const aeval = await post('/api/debug/evaluate', { sessionId: attSid, frameId: 0, expr: 'b < 0' });
ck('attach: evaluate works on the attached frame', aeval.status === 200 && aeval.body.value === ((WANT.b < 0) ? 1 : 0),
   JSON.stringify(aeval.body));
const atr = await post('/api/debug/terminate', { sessionId: attSid });
ck('attach terminate = detach (mode attach, detached true, killed false)',
   atr.status === 200 && atr.body.mode === 'attach' && atr.body.detached === true && atr.body.killed === false,
   JSON.stringify(atr.body));
await sleep(300);
let attAlive = true;
try { process.kill(attProc.pid, 0); } catch { attAlive = false; }
ck('the attached target is STILL ALIVE after terminate (process.kill(pid,0) does not throw)', attAlive,
   'pid ' + attProc.pid + ' died');
try { process.kill(attProc.pid); } catch {                    }
await sleep(200);

                                                                                      
const bareExe = path.join(TMP, 'dbgvar_bare.exe');
fs.copyFileSync(DEBUG, bareExe);
const bareProc = spawn(bareExe, [], { cwd: TMP, stdio: 'ignore', windowsHide: true });
await sleep(120);
const bat = await post('/api/debug/attach', { pid: bareProc.pid });
ck('attach without <exe>.dbg.json/.tsv still succeeds', bat.status === 200 && bat.body.mode === 'attach',
   JSON.stringify(bat.body));
ck('attach says "no debug info" instead of pretending to have symbols',
   !!(bat.body.artifacts && bat.body.artifacts.note && /no debug info/.test(bat.body.artifacts.note)),
   JSON.stringify(bat.body.artifacts));
const bst = await pollState((x) => x.stopped != null, 10000, 'bare attach break-in');
ck('bare attach also breaks the target in', !!bst.stopped, JSON.stringify(bst));
const bv = (await get('/api/debug/variables?frameId=0')).body;
ck('bare attach: variables => available:false + reason:"no debug info"',
   bv.available === false && bv.reason === 'no debug info' && Array.isArray(bv.variables) && bv.variables.length === 0,
   JSON.stringify(bv));
const bs = (await get('/api/debug/stack')).body;
ck('bare attach: stack => available:false + reason:"no debug info"',
   bs.available === false && bs.reason === 'no debug info', JSON.stringify(bs));
const btr = await post('/api/debug/terminate', { sessionId: bat.body.sessionId });
ck('bare attach terminate also detaches (does not kill)', btr.body.detached === true && btr.body.killed === false,
   JSON.stringify(btr.body));
try { process.kill(bareProc.pid); } catch {              }
await sleep(100);

                                                                        
                                                                         
                                                                        
section('16. DAP over stdio');
const dapChild = spawn(process.execPath, [path.join(HERE, 'dap.mjs')], {
  cwd: ROOT, stdio: ['pipe', 'pipe', 'pipe'], windowsHide: true,
});
const dapMsgs = [];
let dapBuf = Buffer.alloc(0);
let dapErr = '';
dapChild.stderr.setEncoding('utf8');
dapChild.stderr.on('data', (d) => { dapErr += d; });
dapChild.stdout.on('data', (chunk) => {
  dapBuf = Buffer.concat([dapBuf, chunk]);
  for (;;) {
    const at = dapBuf.indexOf('\r\n\r\n');
    if (at < 0) return;
    const hdr = dapBuf.subarray(0, at).toString('latin1');
    const mm = /Content-Length:\s*(\d+)/i.exec(hdr);
    if (!mm) { dapBuf = dapBuf.subarray(at + 4); continue; }
    const len = Number(mm[1]);
    if (dapBuf.length < at + 4 + len) return;
    const body = dapBuf.subarray(at + 4, at + 4 + len);
    dapBuf = dapBuf.subarray(at + 4 + len);
    try { dapMsgs.push(JSON.parse(body.toString('utf8'))); } catch {              }
  }
});
let dapSeq = 0;
function dapSend(command, args) {
  const msg = { seq: ++dapSeq, type: 'request', command, arguments: args || {} };
  const json = JSON.stringify(msg);
  dapChild.stdin.write('Content-Length: ' + Buffer.byteLength(json, 'utf8') + '\r\n\r\n' + json);
  return msg.seq;
}
async function dapWait(from, pred, ms, what) {
  const t0 = Date.now();
  let i = from;
  while (Date.now() - t0 < ms) {
    for (; i < dapMsgs.length; i++) if (pred(dapMsgs[i])) return { m: dapMsgs[i], index: i + 1 };
    await sleep(10);
  }
  throw new Error('timeout waiting for DAP ' + what + ' (stderr: ' + dapErr.slice(-300) + ')');
}
const dapExit = new Promise((resolve) => dapChild.on('exit', (code) => resolve(code)));

try {
  let dc = 0;
  const initSeq = dapSend('initialize', { clientID: 'flint-api-test', adapterID: 'flint', locale: 'zh-CN' });
  let dw = await dapWait(dc, (m) => m.type === 'response' && m.command === 'initialize', 8000, 'initialize response');
  ck('DAP initialize response is id-aligned (request_seq == request seq)',
     dw.m.request_seq === initSeq && dw.m.success === true, JSON.stringify(dw.m));
  const caps = (dw.m.body && dw.m.body.capabilities) || {};
  ck('DAP capabilities: conditional breakpoints', caps.supportsConditionalBreakpoints === true, JSON.stringify(caps));
  ck('DAP capabilities: evaluate for hovers', caps.supportsEvaluateForHovers === true);
  ck('DAP capabilities: terminate request', caps.supportsTerminateRequest === true);
  dc = dw.index;
  dw = await dapWait(dc, (m) => m.type === 'event' && m.event === 'initialized', 5000, 'initialized event');
  ck('DAP emits initialized after the initialize response', !!dw.m);
  dc = dw.index;

  const launchSeq = dapSend('launch', { program: DEBUG, args: [], stopOnEntry: false });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === launchSeq, 15000, 'launch response');
  ck('DAP launch succeeds', dw.m.success === true, dw.m.message);
  dc = dw.index;

  const sbSeq = dapSend('setBreakpoints', { source: { path: SAMPLE }, breakpoints: [{ line: BP_LINE }] });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === sbSeq, 8000, 'setBreakpoints response');
  const sb = (dw.m.body && dw.m.body.breakpoints) || [];
  ck('DAP setBreakpoints verifies the source line', dw.m.success === true && sb.length === 1 && sb[0].verified === true,
     JSON.stringify(dw.m.body));
  dc = dw.index;

  const cdFrom = dapMsgs.length;
  const cdSeq = dapSend('configurationDone', {});
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === cdSeq, 8000, 'configurationDone response');
  ck('DAP configurationDone succeeds', dw.m.success === true, dw.m.message);
  dc = dw.index;

  dw = await dapWait(cdFrom, (m) => m.type === 'event' && m.event === 'stopped', 20000, 'stopped event');
  ck('DAP emits stopped with reason "breakpoint"', dw.m.body && dw.m.body.reason === 'breakpoint',
     JSON.stringify(dw.m.body));
  ck('DAP stopped carries a threadId', Number.isInteger(dw.m.body.threadId), JSON.stringify(dw.m.body));
  const dapTid = dw.m.body.threadId;
  dc = dw.index;

  const stSeq = dapSend('stackTrace', { threadId: dapTid });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === stSeq, 8000, 'stackTrace response');
  const sf = (dw.m.body && dw.m.body.stackFrames) || [];
  ck('DAP stackTrace returns main at the print line',
     dw.m.success === true && sf.length >= 1 && sf[0].name === 'main' && sf[0].line === rowPrint.line,
     JSON.stringify(dw.m.body));
  const dapFrame = sf[0].id;
  dc = dw.index;

  const scSeq = dapSend('scopes', { frameId: dapFrame });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === scSeq, 8000, 'scopes response');
  const scopes = (dw.m.body && dw.m.body.scopes) || [];
  ck('DAP scopes returns a Locals scope with an integer variablesReference',
     dw.m.success === true && scopes.length === 1 && Number.isInteger(scopes[0].variablesReference), JSON.stringify(dw.m.body));
  const dapVr = scopes[0].variablesReference;
  dc = dw.index;

  const vvSeq = dapSend('variables', { variablesReference: dapVr });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === vvSeq, 8000, 'variables response');
  const dapVars = {};
  for (const v of (dw.m.body && dw.m.body.variables) || []) dapVars[v.name] = v;
  ck('DAP variables include a, b, c', ['a', 'b', 'c'].every((n) => dapVars[n]), JSON.stringify(Object.keys(dapVars)));
  ck('DAP variables a == the program\'s own print', !!dapVars.a && dapVars.a.value === String(WANT.a),
     dapVars.a && dapVars.a.value);
  ck('DAP variables b == ' + WANT.b, !!dapVars.b && dapVars.b.value === String(WANT.b), dapVars.b && dapVars.b.value);
  ck('DAP variables c == ' + WANT.c, !!dapVars.c && dapVars.c.value === String(WANT.c), dapVars.c && dapVars.c.value);
  dc = dw.index;

  const evSeq = dapSend('evaluate', { expression: 'a + 1', frameId: dapFrame });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === evSeq, 8000, 'evaluate a+1');
  ck('DAP evaluate "a + 1" == the program\'s own a+1',
     dw.m.success === true && dw.m.body.result === String((WANT.a + 1) | 0), JSON.stringify(dw.m.body));
  dc = dw.index;

                                                                                  
                                                                                    
  const uSeq = dapSend('evaluate', { expression: 'msg == "中文"', frameId: dapFrame });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === uSeq, 8000, 'evaluate utf8');
  ck('DAP frame parser keeps multi-byte UTF-8 intact (Chinese string literal)',
     dw.m.success === true && dw.m.body.result === String(LITERAL === '中文' ? 1 : 0),
     JSON.stringify({ body: dw.m.body, message: dw.m.message }));
  dc = dw.index;

  const nextFrom = dapMsgs.length;
  const nxSeq = dapSend('next', { threadId: dapTid });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === nxSeq, 8000, 'next response');
  ck('DAP next succeeds', dw.m.success === true, dw.m.message);
  dc = dw.index;
  dw = await dapWait(nextFrom, (m) => m.type === 'event' && m.event === 'stopped', 10000, 'step stopped');
  ck('DAP next stops again with reason "step"', dw.m.body && dw.m.body.reason === 'step', JSON.stringify(dw.m.body));
  dc = dw.index;
  let sawOutput = false;
  for (let i = 0; i < 100 && !sawOutput; i++) {
    sawOutput = dapMsgs.slice(nextFrom).some((m) => m.type === 'event' && m.event === 'output' &&
      m.body && m.body.category === 'stdout' && typeof m.body.output === 'string' && m.body.output.length > 0);
    if (!sawOutput) await sleep(25);
  }
  ck('DAP emits output{category:"stdout"} for the target\'s print', sawOutput);

  const discSeq = dapSend('disconnect', { terminateDebuggee: true });
  dw = await dapWait(dc, (m) => m.type === 'response' && m.request_seq === discSeq, 8000, 'disconnect response');
  ck('DAP disconnect succeeds', dw.m.success === true, dw.m.message);
  const dapCode = await Promise.race([dapExit, sleep(5000).then(() => 'timeout')]);
  ck('the DAP adapter process exits after disconnect', dapCode === 0, 'exit=' + dapCode);
} catch (e) {
  ck('DAP flow completed without a timeout: ' + e.message, false);
} finally {
  try { dapChild.kill(); } catch {              }
}

                                                                        
                                                                         
                                                                        
try { sseReq.destroy(); } catch {              }
srv.kill();
console.log('\n=== api-test: ' + pass + ' passed / ' + fail + ' failed ===');
if (fail) {
  console.log('failed assertions:');
  for (const f of failures) console.log('  - ' + f);
  console.log('\ntmp\\debugger-test kept for post-mortem.');
  process.exit(1);
}
if (!KEEP) {
  try { fs.rmSync(TMP, { recursive: true, force: true }); } catch {              }
}
process.exit(0);
