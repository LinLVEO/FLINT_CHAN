                                                                              
  
                                              
                                                                                   
                                                                                      
                                                                                      
                                                    
                                                                                        
                                                                                    
                                                                                         
                                                                                                 
  
                                                                                   
                                                                                       
                                                                                   
                                                                      
                                                                                   
                                                                              
                                                                                      
                                                                                  
                                                                           
                                                                                       
                                                
  
        
                                                              
                                                                              
                                                                  
                                                                              
  
                                                                                      

import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import { spawn, spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(HERE, '..');
const CORE_EXE = path.join(HERE, 'dbgcore.exe');
const CORE_SRC = path.join(HERE, 'dbgcore.c');
const CAP_JSON = path.join(ROOT, 'interface', 'capabilities.json');

const ARGS = process.argv.slice(2);
function argOf(name, def) {
  const i = ARGS.indexOf('--' + name);
  return i >= 0 && i + 1 < ARGS.length ? ARGS[i + 1] : def;
}
const PORT = Number(argOf('port', process.env.FLINT_DBG_PORT || 8900));
const HOST = argOf('host', '127.0.0.1');
const TMPDIR = process.env.FLINT_DBG_DIR || path.join(ROOT, 'tmp', 'debugger');

                                                                        
                                                                         
                                                                        
class HttpError extends Error {
  constructor(status, code, message, detail) {
    super(message);
    this.status = status;
    this.code = code;
    this.detail = detail;
  }
}
const bad = (code, msg, detail) => new HttpError(400, code, msg, detail);
const conflict = (code, msg) => new HttpError(409, code, msg);

                                                                        
                                                                          
                                                                        
function peImageInfo(file) {
  const b = fs.readFileSync(file);
  if (b.length < 0x40 || b[0] !== 0x4d || b[1] !== 0x5a) throw new Error('not a PE file: ' + file);
  const lfanew = b.readUInt32LE(0x3c);
  if (b.toString('latin1', lfanew, lfanew + 4) !== 'PE\0\0') throw new Error('no PE signature: ' + file);
  const opt = lfanew + 24;
  const magic = b.readUInt16LE(opt);
  if (magic === 0x20b) {
    return { linkBase: Number(b.readBigUInt64LE(opt + 24)), imageSize: b.readUInt32LE(opt + 56) };
  }
  if (magic === 0x10b) {
    return { linkBase: b.readUInt32LE(opt + 28), imageSize: b.readUInt32LE(opt + 56) };
  }
  throw new Error('unknown PE optional header magic 0x' + magic.toString(16));
}

                                                                        
                                                                         
                                                                        
function sameFile(a, b) {
  if (!a || !b) return false;
  const n = (s) => String(s).replace(/\\/g, '/').toLowerCase();
  if (n(a) === n(b)) return true;
  if (n(a).endsWith('/' + n(b)) || n(b).endsWith('/' + n(a))) return true;
  const bn = (s) => n(s).split('/').pop();
  return bn(a) === bn(b);
}

function loadArtifacts(exe) {
  const dbgPath = exe + '.dbg.json';
  const tsvPath = exe + '.tsv';
  const art = {
    exe, dbgPath, tsvPath,
    present: false, dbg: null, funcs: [], rows: [], linkBase: null, imageSize: 0,
    missing: [],
  };
  const pe = peImageInfo(exe);
  art.linkBase = pe.linkBase;
  art.imageSize = pe.imageSize;

  if (!fs.existsSync(dbgPath)) art.missing.push(dbgPath);
  else {
    art.dbg = JSON.parse(fs.readFileSync(dbgPath, 'utf8'));
    art.funcs = (art.dbg.functions || []).slice().sort((a, b) => a.start - b.start);
  }
  if (!fs.existsSync(tsvPath)) art.missing.push(tsvPath);
  else {
    const lines = fs.readFileSync(tsvPath, 'utf8').split(/\r?\n/);
    for (const ln of lines) {
      if (!ln || ln.startsWith('#')) continue;
      const c = ln.split('\t');
      if (c.length < 7) continue;
      const va = Number(c[4]);
      if (!Number.isFinite(va)) continue;               
      art.rows.push({
        file: c[0], line: Number(c[1]), section: c[2], off: Number(c[3]),
        va, fileOffset: Number(c[5]), len: Number(c[6]),
      });
    }
    art.rows.sort((a, b) => a.va - b.va);
  }
  art.present = !!(art.dbg && art.rows.length);
  return art;
}

                                                                                   
                                                               
function loadArtifactsLoose(exe) {
  const stub = {
    exe,
    dbgPath: exe + '.dbg.json',
    tsvPath: exe + '.tsv',
    present: false, dbg: null, funcs: [], rows: [], linkBase: null, imageSize: 0, missing: [],
  };
  if (!exe || !fs.existsSync(exe)) {
    stub.missing.push('exe is gone: ' + exe);
    return stub;
  }
  try {
    const art = loadArtifacts(exe);
    if (!art.present) art.missing.push('no .dbg.json/.tsv next to ' + exe);
    return art;
  } catch (e) {
    stub.missing.push('cannot read the PE header: ' + e.message);
    return stub;
  }
}

function funcAt(art, addr) {
                                                    
  let lo = 0, hi = art.funcs.length - 1, best = null;
  while (lo <= hi) {
    const mid = (lo + hi) >> 1;
    if (art.funcs[mid].start <= addr) { best = art.funcs[mid]; lo = mid + 1; }
    else hi = mid - 1;
  }
  if (best && addr < best.end) return best;
  return null;
}

function rowIndexAt(art, addr) {
  let lo = 0, hi = art.rows.length - 1, best = -1;
  while (lo <= hi) {
    const mid = (lo + hi) >> 1;
    if (art.rows[mid].va <= addr) { best = mid; lo = mid + 1; }
    else hi = mid - 1;
  }
  return best;
}

function locate(art, addr) {
  const i = rowIndexAt(art, addr);
  if (i < 0) return null;
  const r = art.rows[i];
  return { file: r.file, line: r.line, va: r.va, len: r.len };
}

function findRowForLine(art, file, line) {
                                                                                
                                                                                  
                                                                            
                                                                          
  for (const r of art.rows) {
    if (r.line === line && sameFile(r.file, file)) return r;
  }
  for (const r of art.rows) {
    if (r.line >= line && sameFile(r.file, file)) return r;
  }
  return null;
}

                                                                        
                                                                          
                                                                        
function ensureCore() {
  if (fs.existsSync(CORE_EXE)) return CORE_EXE;
  const cands = [process.env.FLINT_GCC, 'gcc', 'E:\\mingw64\\bin\\gcc.exe'].filter(Boolean);
  const tried = [];
  for (const gcc of cands) {
    const r = spawnSync(gcc, ['-O2', '-o', CORE_EXE, CORE_SRC], { encoding: 'utf8', windowsHide: true });
    tried.push(gcc + ': ' + (r.status === 0 ? 'ok' : (r.stderr || r.error || '').toString().slice(0, 200)));
    if (r.status === 0 && fs.existsSync(CORE_EXE)) return CORE_EXE;
  }
  throw new Error('dbgcore.exe is missing and could not be built. Set FLINT_GCC.\n  ' + tried.join('\n  '));
}

let coreSeq = 0;

class Core {
  constructor() {
    this.coreId = ++coreSeq;
    this.child = spawn(CORE_EXE, [], { stdio: ['pipe', 'pipe', 'pipe'], windowsHide: true });
    this.buf = '';
    this.reqId = 0;
    this.pending = new Map();
    this.events = [];
    this.onEvent = null;
    this.dead = false;
    this.log = '';

    this.child.stdout.setEncoding('utf8');
    this.child.stdout.on('data', (d) => this._data(d));
    this.child.stderr.setEncoding('utf8');
    this.child.stderr.on('data', (d) => { this.log += d; if (this.log.length > 8000) this.log = this.log.slice(-4000); });
    this.child.on('exit', () => {
      this.dead = true;
      for (const [, p] of this.pending) p.reject(new Error('dbgcore exited'));
      this.pending.clear();
    });
    this.child.on('error', () => { this.dead = true; });
  }

  _data(d) {
    this.buf += d;
    let i;
    while ((i = this.buf.indexOf('\n')) >= 0) {
      const line = this.buf.slice(0, i).replace(/\r$/, '');
      this.buf = this.buf.slice(i + 1);
      if (!line.trim()) continue;
      let o;
      try { o = JSON.parse(line); } catch (e) { continue; }
      if (o.event) {
        this.events.push(o);
        if (this.onEvent) this.onEvent(o);
        continue;
      }
      const p = this.pending.get(o.id);
      if (p) { this.pending.delete(o.id); p.resolve(o); }
    }
  }

  request(obj, timeoutMs = 15000) {
    if (this.dead) return Promise.reject(new Error('dbgcore is not running'));
    const id = ++this.reqId;
    const msg = JSON.stringify({ ...obj, id }) + '\n';
    return new Promise((resolve, reject) => {
      const t = setTimeout(() => {
        if (this.pending.has(id)) { this.pending.delete(id); reject(new Error('dbgcore timeout: ' + obj.cmd)); }
      }, timeoutMs);
      this.pending.set(id, {
        resolve: (v) => { clearTimeout(t); resolve(v); },
        reject: (e) => { clearTimeout(t); reject(e); },
      });
      this.child.stdin.write(msg);
    });
  }

  kill() {
    try { this.child.stdin.end(); } catch {              }
    try { this.child.kill(); } catch {              }
  }
}

                                                                        
                                                                         
                                                                        
const sessions = [];
let currentSession = null;
let sessionSeq = 0;

function needSession() {
  if (!currentSession) throw bad('E-NO-SESSION', 'no debug session: call POST /api/debug/launch first');
  return currentSession;
}
function needStopped() {
  const s = needSession();
  if (!s.stop) {
    throw conflict('E-NOT-STOPPED', s.exited !== null
      ? 'the target has exited'
      : 'the target is running: stop it first (breakpoint/pause) -- breakpoints and reads need a stopped target in this version');
  }
  return s;
}

class Session {
  constructor(id, exe, art, mode = 'launch') {
    this.id = id;
    this.mode = mode;                                                             
    this.exe = exe;
    this.art = art;
    this.pid = 0;
    this.base = 0;
    this.delta = null;
    this.core = null;
    this.running = true;
    this.stop = null;                                                                
    this.exitCode = null;
    this.detached = false;                                                    
    this.bps = [];
    this.bpSeq = 0;
    this.events = [];
    this.seq = 0;
    this.clients = new Set();
    this.listeners = new Set();                                                        
    this.outPath = '';
    this.errPath = '';
    this.tailTimer = null;
    this.decoders = { stdout: new TextDecoder('utf-8'), stderr: new TextDecoder('utf-8') };
    this.tailPos = { stdout: 0, stderr: 0 };
  }
}

function toStatic(sess, runtimeAddr) {
  const n = Number(runtimeAddr);
  if (!Number.isFinite(n)) return n;
  if (sess.base && sess.delta !== null && n >= sess.base && n < sess.base + sess.art.imageSize) return n - sess.delta;
  return n;
}
function toRuntime(sess, staticAddr) {
  const n = Number(staticAddr);
  if (!Number.isFinite(n)) return n;
  if (sess.delta !== null && n >= sess.art.linkBase && n < sess.art.linkBase + sess.art.imageSize) return n + sess.delta;
  return n;
}

function emitEvent(sess, name, data) {
  const payload = { ...data, seq: ++sess.seq, sessionId: sess.id };
  sess.events.push({ event: name, data: payload });
  if (sess.events.length > 4000) sess.events.splice(0, sess.events.length - 4000);
  for (const res of sess.clients) {
    try { sseWrite(res, name, payload); } catch {                   }
  }
  for (const fn of sess.listeners) {
    try { fn(name, payload); } catch {                                             }
  }
}

                                                                       
export function addSessionListener(sess, fn) {
  sess.listeners.add(fn);
  return () => sess.listeners.delete(fn);
}

function sseWrite(res, name, data) {
  res.write('event: ' + name + '\n');
  res.write('data: ' + JSON.stringify(data) + '\n\n');
}

function publicStop(st) {
  return {
    reason: st.reason,
    threadId: st.threadId,
    frameId: 0,
    file: st.file,
    line: st.line,
    addr: st.addr,
    func: st.func,
    ...(st.conditionError ? { conditionError: st.conditionError } : {}),
  };
}

async function refreshInfo(sess) {
  const info = await sess.core.request({ cmd: 'info' });
  if (!info.ok || !info.base) throw new Error('dbgcore has no image base yet');
  sess.base = info.base;
  sess.pid = sess.pid || info.pid;
  sess.mainTid = info.mainTid;
                                                                            
  sess.delta = sess.art.imageSize ? info.base - sess.art.linkBase : null;
  return info;
}

                                                                               
function startTail(sess) {
  const pump = (stream, file) => {
    let st;
    try { st = fs.statSync(file); } catch { return; }
    const from = sess.tailPos[stream];
    if (st.size <= from) return;
    const len = st.size - from;
    let buf;
    try {
      const fd = fs.openSync(file, 'r');
      buf = Buffer.alloc(len);
      const n = fs.readSync(fd, buf, 0, len, from);
      fs.closeSync(fd);
      buf = buf.subarray(0, n);
    } catch { return; }
    sess.tailPos[stream] += buf.length;
    const text = sess.decoders[stream].decode(buf, { stream: true });
    if (text) emitEvent(sess, 'output', { stream, text });
  };
  sess.tailTimer = setInterval(() => {
    pump('stdout', sess.outPath);
    pump('stderr', sess.errPath);
  }, 50);
  sess.tailTimer.unref?.();
}

function stopTailDrain(sess) {
  if (sess.tailTimer) { clearInterval(sess.tailTimer); sess.tailTimer = null; }
                                                 
  try {
    for (const [stream, file] of [['stdout', sess.outPath], ['stderr', sess.errPath]]) {
      let st;
      try { st = fs.statSync(file); } catch { continue; }
      const from = sess.tailPos[stream];
      if (st.size > from) {
        const fd = fs.openSync(file, 'r');
        const buf = Buffer.alloc(st.size - from);
        const n = fs.readSync(fd, buf, 0, buf.length, from);
        fs.closeSync(fd);
        sess.tailPos[stream] += n;
        const text = sess.decoders[stream].decode(buf.subarray(0, n), { stream: false });
        if (text) emitEvent(sess, 'output', { stream, text });
      }
    }
  } catch {              }
}

                                        
async function onCoreEvent(sess, ev) {
  if (ev.event === 'stopped') {
    try {
      if (sess.delta === null && sess.art.imageSize) await refreshInfo(sess);
    } catch (e) {
                                                           
    }
    const addr = toStatic(sess, ev.addr);
    let regs = null;
    try { regs = (await sess.core.request({ cmd: 'regs' })).regs; } catch {              }
    const loc = sess.art.present ? locate(sess.art, addr) : null;
    const fn = sess.art.present ? funcAt(sess.art, addr) : null;
    const stop = {
      reason: ev.reason,
      threadId: ev.threadId,
      addr,
      file: loc ? loc.file : null,
      line: loc ? loc.line : null,
      func: fn ? fn.name : null,
      regs,
    };

    if (ev.reason === 'breakpoint') {
      const bp = sess.bps.find((b) => b.addr === addr);
      if (bp) {
        bp.hits++;
                                                                                      
                                                                              
        const decision = await decideBreakpoint(sess, bp, addr, ev.threadId);
        if (!decision.stop) {
                                                                                
                                                                                    
                                                                                   
                                                         
          try {
            const r = await sess.core.request({ cmd: 'resume', mode: 'continue' });
            if (!r.ok) throw new Error(r.message || r.code || 'resume failed');
          } catch (e) {
            stop.conditionError = 'auto-continue failed: ' + e.message;
            sess.stop = stop;
            sess.running = false;
            emitEvent(sess, 'stopped', publicStop(stop));
          }
          return;
        }
        if (decision.note) stop.conditionError = decision.note;
      }
    }
    sess.stop = stop;
    sess.running = false;
    emitEvent(sess, 'stopped', publicStop(stop));
    return;
  }
  if (ev.event === 'exception') {
    emitEvent(sess, 'exception', {
      code: ev.code,
      addr: toStatic(sess, ev.addr),
      firstChance: ev.firstChance,
    });
    return;
  }
  if (ev.event === 'exited') {
    sess.exitCode = ev.exitCode;
    sess.running = false;
    sess.stop = null;
    stopTailDrain(sess);
    emitEvent(sess, 'exited', { exitCode: ev.exitCode });
  }
}

                                                                             
                                                                   
async function decideBreakpoint(sess, bp, addr, tid) {
  if (bp.hitCount && bp.hits < bp.hitCount) return { stop: false };
  if (!bp.expr) return { stop: true };
  try {
    const r = await evaluateExpression(sess, 0, bp.expr);
    const truthy = typeof r.value === 'number' ? r.value !== 0 : !!r.value;
    return { stop: truthy };
  } catch (e) {
                                                                                     
    return { stop: true, note: 'condition "' + bp.expr + '" could not be evaluated: ' + e.message };
  }
}

                                                                        
                                                                         
                                                                        
async function opLaunch(body) {
  if (!body || !body.exe) throw bad('E-ARG', 'exe is required');
  const exe = path.resolve(String(body.exe));
  if (!fs.existsSync(exe)) throw bad('E-NO-EXE', 'exe not found: ' + exe);

  let art;
  try { art = loadArtifacts(exe); } catch (e) { throw bad('E-BAD-PE', 'cannot read the PE header: ' + e.message); }
  if (art.missing.length) {
                                                                                       
  }

  ensureCore();
  const id = 'sess' + (++sessionSeq);
  fs.mkdirSync(TMPDIR, { recursive: true });
  const outPath = path.join(TMPDIR, id + '.out.txt');
  const errPath = path.join(TMPDIR, id + '.err.txt');
  for (const f of [outPath, errPath]) { try { fs.unlinkSync(f); } catch {              } }

  const sess = new Session(id, exe, art);
  sess.outPath = outPath;
  sess.errPath = errPath;
  sess.core = new Core();
  sess.core.onEvent = (ev) => { onCoreEvent(sess, ev).catch(() => {                                            }); };

  const env = body.env && typeof body.env === 'object' ? { ...process.env, ...body.env } : null;
  const launchReq = {
    cmd: 'launch',
    exe,
    args: body.args == null ? '' : String(body.args),
    cwd: body.cwd ? path.resolve(String(body.cwd)) : path.dirname(exe),
    stopOnEntry: body.stopOnEntry !== false,
    outPath,
    errPath,
  };
  if (env) launchReq.env = env;

  let r;
  try {
    r = await sess.core.request(launchReq);
  } catch (e) {
    sess.core.kill();
    throw new HttpError(500, 'E-LAUNCH', 'could not start the target: ' + e.message);
  }
  if (!r.ok) {
    sess.core.kill();
    throw new HttpError(500, r.code || 'E-LAUNCH', r.message || 'launch failed');
  }
  sess.pid = r.pid;
  sessions.push(sess);
  currentSession = sess;
  startTail(sess);
                                                                       
  for (const res of pendingSse) attachSse(sess, res);
  pendingSse.clear();

  return {
    ok: true,
    sessionId: sess.id,
    pid: r.pid,
    mode: 'launch',
    exe,
    outPath,
    errPath,
    artifacts: {
      dbgJson: art.dbg ? art.dbgPath : null,
      tsv: art.rows.length ? art.tsvPath : null,
      functions: art.funcs.length,
      statements: art.rows.length,
      linkBase: art.linkBase,
    },
  };
}

                                                                           
                                                                           
async function opAttach(body) {
  const pid = Number(body && body.pid);
  if (!Number.isInteger(pid) || pid <= 0 || pid > 0xFFFFFFFF) {
    throw bad('E-ARG', 'pid must be a nonzero 32-bit integer');
  }
  ensureCore();
  const id = 'sess' + (++sessionSeq);
  fs.mkdirSync(TMPDIR, { recursive: true });
  const outPath = path.join(TMPDIR, id + '.out.txt');
  const errPath = path.join(TMPDIR, id + '.err.txt');
  for (const f of [outPath, errPath]) { try { fs.unlinkSync(f); } catch {              } }

  const sess = new Session(id, null, null, 'attach');
  sess.outPath = outPath;
  sess.errPath = errPath;
  sess.core = new Core();
  sess.core.onEvent = (ev) => { onCoreEvent(sess, ev).catch(() => {              }); };

  let r;
  try { r = await sess.core.request({ cmd: 'attach', pid }); } catch (e) {
    sess.core.kill();
    throw new HttpError(500, 'E-ATTACH', 'could not attach: ' + e.message);
  }
  if (!r.ok) {
    sess.core.kill();
    throw new HttpError(400, r.code || 'E-ATTACH', r.message || 'attach failed');
  }
  const exe = r.exe ? path.resolve(r.exe) : null;
  sess.exe = exe;
  sess.art = loadArtifactsLoose(exe);
  sess.pid = r.pid;
  sessions.push(sess);
  currentSession = sess;

  return {
    ok: true,
    sessionId: sess.id,
    pid: r.pid,
    mode: 'attach',
    exe,
    artifacts: {
      dbgJson: sess.art.dbg ? sess.art.dbgPath : null,
      tsv: sess.art.rows.length ? sess.art.tsvPath : null,
      functions: sess.art.funcs.length,
      statements: sess.art.rows.length,
      linkBase: sess.art.linkBase,
      missing: sess.art.missing,
      note: sess.art.present ? null : 'no debug info: variables/stack will report available:false',
    },
  };
}

async function opState() {
  const s = currentSession;
  if (!s) return { ok: true, sessionId: null, running: false, pid: null, stopped: null };
  return {
    ok: true,
    sessionId: s.id,
    mode: s.mode,
    running: s.running,
    pid: s.pid,
    detached: s.detached,
    exited: s.exitCode,
    stopped: s.stop ? publicStop(s.stop) : null,
  };
}

async function opTerminate(body) {
  const s = body && body.sessionId ? sessions.find((x) => x.id === body.sessionId) : currentSession;
  if (!s) throw bad('E-NO-SESSION', 'no debug session to terminate');
  if (s.mode === 'attach') {
    if (s.detached) {
      return { ok: true, sessionId: s.id, mode: 'attach', detached: true, killed: false, exitCode: null };
    }
    if (s.exitCode !== null) {
      return { ok: true, sessionId: s.id, mode: 'attach', detached: false, killed: false, exitCode: s.exitCode };
    }
    let r;
    try { r = await s.core.request({ cmd: 'terminate' }); } catch (e) { r = { ok: false, message: e.message }; }
    s.detached = r.detached === true;
    s.running = false;
    s.stop = null;
    if (s.tailTimer) { clearInterval(s.tailTimer); s.tailTimer = null; }
    return {
      ok: true, sessionId: s.id, mode: 'attach', detached: s.detached, killed: false,
      targetAlive: s.detached, exitCode: null,
      message: s.detached
        ? 'detached (DebugActiveProcessStop): the target keeps running'
        : 'detach failed: ' + (r.message || r.code || 'unknown'),
    };
  }
  if (s.exitCode !== null) return { ok: true, sessionId: s.id, mode: 'launch', killed: false, exitCode: s.exitCode };
  let r;
  try { r = await s.core.request({ cmd: 'terminate' }); } catch (e) { r = { ok: false }; }
  const t0 = Date.now();
  while (s.exitCode === null && Date.now() - t0 < 5000) {
    await new Promise((res) => setTimeout(res, 25));
  }
  if (s.exitCode === null) {
                                                                                
    s.core.kill();
  }
  return { ok: true, sessionId: s.id, mode: 'launch', killed: true, exitCode: s.exitCode };
}

async function opAddBreakpoint(body) {
  const s = needSession();
  if (!s.stop) {
    throw conflict('E-NOT-STOPPED', 'breakpoints can only be installed while the target is stopped');
  }
  let addr = null, verified = false, row = null;
  if (body && body.addr != null) {
    addr = parseAddr(body.addr);
    verified = true;
  } else if (body && body.file != null && body.line != null) {
    const line = Number(body.line);
    if (!Number.isFinite(line) || line < 1) throw bad('E-ARG', 'line must be a positive integer');
    row = findRowForLine(s.art, String(body.file), line);
    if (row) { addr = row.va; verified = true; }
  } else {
    throw bad('E-ARG', 'need either {addr} or {file,line}');
  }

  if (addr === null) {
    return {
      ok: true, id: null, resolvedAddr: null, verified: false, file: String(body.file), line: Number(body.line),
      message: 'no statement at or after that source line in ' + s.art.tsvPath,
    };
  }

  const dup = s.bps.find((b) => b.addr === addr);
  if (dup) {
    return { ok: true, id: dup.id, resolvedAddr: addr, verified: dup.verified, file: dup.file, line: dup.line, hits: dup.hits, duplicate: true };
  }

  let r;
  try {
    r = await s.core.request({ cmd: 'break', addr: toRuntime(s, addr) });
  } catch (e) {
    throw new HttpError(500, 'E-CORE', 'dbgcore refused the breakpoint: ' + e.message);
  }
  if (!r.ok) {
    return { ok: true, id: null, resolvedAddr: addr, verified: false, code: r.code, message: r.message };
  }
  const bp = {
    id: 'bp' + (++s.bpSeq),
    addr,
    verified,
    file: row ? row.file : (body.file != null ? String(body.file) : null),
    line: row ? row.line : (body.line != null ? Number(body.line) : null),
    hits: 0,
    expr: null,
    hitCount: null,
  };
  s.bps.push(bp);
  if (body.condition != null || body.hitCount != null) {
    try { opSetCondition(bp.id, { expr: body.condition, hitCount: body.hitCount }); } catch (e) {                          }
  }
  return { ok: true, id: bp.id, resolvedAddr: addr, verified: bp.verified, file: bp.file, line: bp.line, hits: 0,
           condition: bp.expr, hitCount: bp.hitCount };
}

                                                                    
function opSetCondition(id, body) {
  const s = needSession();
  const bp = s.bps.find((b) => b.id === id);
  if (!bp) throw new HttpError(404, 'E-NO-BP', 'no breakpoint with id ' + id);
  const b = body || {};
  let expr = null;
  let hitCount = null;
  if (b.expr != null) {
    expr = String(b.expr).trim();
    if (!expr) throw bad('E-ARG', 'expr must not be empty (omit it or pass null to clear the condition)');
    try { parseExpression(expr); }                                                              
    catch (e) {
      if (e instanceof EvalError) throw new HttpError(400, 'E-EVAL', e.message);
      throw e;
    }
  }
  if (b.hitCount != null) {
    hitCount = Number(b.hitCount);
    if (!Number.isInteger(hitCount) || hitCount < 1) throw bad('E-ARG', 'hitCount must be a positive integer (1-based)');
  }
  bp.expr = expr;
  bp.hitCount = hitCount;
  return {
    ok: true, id: bp.id, expr: bp.expr, hitCount: bp.hitCount,
    message: !expr && !hitCount ? 'condition cleared' : 'condition set (evaluated on every hit)',
  };
}

async function opDeleteBreakpoint(id) {
  const s = needSession();
  const i = s.bps.findIndex((b) => b.id === id);
  if (i < 0) throw new HttpError(404, 'E-NO-BP', 'no breakpoint with id ' + id);
  const bp = s.bps[i];
  let restored = false;
  if (s.core && !s.core.dead) {
    try {
      const r = await s.core.request({ cmd: 'unbreak', addr: toRuntime(s, bp.addr) });
      restored = !!(r && r.ok);
    } catch {                              }
  }
  s.bps.splice(i, 1);
  return { ok: true, id, addr: bp.addr, restored };
}

function opListBreakpoints() {
  const s = currentSession;
  if (!s) return [];
  return s.bps.map((b) => ({
    id: b.id, addr: b.addr, resolvedAddr: b.addr, verified: b.verified,
    file: b.file, line: b.line, hits: b.hits, enabled: true,
    condition: b.expr, hitCount: b.hitCount,
  }));
}

async function readQword(sess, runtimeAddr) {
  const r = await sess.core.request({ cmd: 'readmem', addr: runtimeAddr, len: 8 });
  if (!r.ok) return null;
  const b = Buffer.from(r.bytes, 'hex');
  const n = Number(b.readBigUInt64LE(0));
  return Number.isSafeInteger(n) ? n : null;
}

async function stepTarget(sess, mode) {
  const st = sess.stop;
  const ripS = st.addr;
  const regs = st.regs;
  if (!regs) return null;
                                                                     
  if (mode === 'stepOut') {
    const ret = await readQword(sess, regs.rbp + 8);
    return ret ? toStatic(sess, ret) : null;
  }
  const fn = funcAt(sess.art, ripS);
  const idx = rowIndexAt(sess.art, ripS);
  const next = idx >= 0 ? sess.art.rows[idx + 1] : null;
  if (fn && next && next.va > ripS && next.va >= fn.start && next.va < fn.end) return next.va;
                                                                                  
                                                
  const ret = await readQword(sess, regs.rbp + 8);
  return ret ? toStatic(sess, ret) : null;
}

async function opResume(body) {
  const s = needStopped();
  const mode = (body && body.mode) || 'continue';
  if (!['continue', 'stepIn', 'stepOver', 'stepOut'].includes(mode)) {
    throw bad('E-ARG', 'mode must be continue|stepIn|stepOver|stepOut');
  }
  let tempStatic = null;
  let effective = mode;
  if (mode === 'stepOver' || mode === 'stepOut') {
    tempStatic = await stepTarget(s, mode);
    if (tempStatic === null) {
                                                                                    
                                                                                  
      effective = 'stepIn';
    }
  }
  const req = { cmd: 'resume', mode: effective };
  if (tempStatic !== null) req.tempAddr = toRuntime(s, tempStatic);
  let r;
  try { r = await s.core.request(req); } catch (e) { throw new HttpError(500, 'E-CORE', e.message); }
  if (!r.ok) throw new HttpError(409, r.code || 'E-RESUME', r.message || 'resume failed');
  s.running = true;
  s.stop = null;
  return { ok: true, mode, effectiveMode: effective, tempAddr: tempStatic };
}

async function opPause(body) {
  const s = body && body.sessionId ? sessions.find((x) => x.id === body.sessionId) : needSession();
  if (!s) throw bad('E-NO-SESSION', 'no debug session');
  if (!s.running) throw conflict('E-NOT-RUNNING', 'the target is not running');
  let r;
  try { r = await s.core.request({ cmd: 'pause' }); } catch (e) { throw new HttpError(500, 'E-CORE', e.message); }
  if (!r.ok) throw new HttpError(409, r.code || 'E-PAUSE', r.message || 'pause failed');
  return { ok: true, requested: true };
}

async function opThreads() {
  const s = needSession();
  let r;
  try { r = await s.core.request({ cmd: 'threads' }); } catch (e) { throw new HttpError(500, 'E-CORE', e.message); }
  const list = (r.threads || []).map((t) => ({
    threadId: t.threadId,
    name: s.mainTid && t.threadId === s.mainTid ? 'main' : 'thread-' + t.threadId,
    stopped: !!(s.stop && s.stop.threadId === t.threadId),
  }));
  return { ok: true, threads: list, current: r.current };
}

                                                                                
                                                                              
async function buildFrames(sess) {
  let raw;
  try { raw = await sess.core.request({ cmd: 'stack', max: 64 }); } catch (e) { throw new HttpError(500, 'E-CORE', e.message); }
  if (!raw.ok) throw new HttpError(409, raw.code || 'E-STACK', raw.message || 'stack failed');

  const frames = [];
  let truncated = false;
  let reason = '';
  const raws = raw.frames || [];
  for (let i = 0; i < raws.length && i < 64; i++) {
    const f = raws[i];
    const addr = toStatic(sess, f.rip);
    const fn = sess.art.present ? funcAt(sess.art, addr) : null;
    if (i === 0 && !fn) {
      frames.push({ frameId: 0, func: null, file: null, line: null, addr, rbp: f.rbp });
      truncated = true;
      reason = 'frame 0 is not inside any function of the .dbg.json';
      break;
    }
    const loc = sess.art.present ? locate(sess.art, addr) : null;
    const fr = {
      frameId: frames.length,
      func: fn ? fn.name : null,
      file: loc ? loc.file : null,
      line: loc ? loc.line : null,
      addr,
      rbp: f.rbp,                                                                          
      _fn: fn,
    };
    frames.push(fr);

    if (i === 0 && fn) {
      const pl = fn.frame && fn.frame.prologue;
      if (pl && addr >= pl.start && addr < pl.start + pl.len) {
        truncated = true;
        reason = 'frame not built yet (rip inside the prologue)';
        break;
      }
    }
    if (fn && fn.name === 'main') break;                                             
    if (i > 0 && !fn) {
                                                                            
      frames.pop();
      truncated = true;
      reason = 'return address 0x' + addr.toString(16) + ' is outside every known function';
      break;
    }
    if (frames.length >= 64) { truncated = true; reason = 'frame limit (64)'; break; }
  }
  if (!truncated && raw.truncated) { truncated = true; reason = raw.reason || 'rbp chain walk cut'; }
  if (truncated && frames.length) {
    frames[frames.length - 1].truncated = true;
    frames[frames.length - 1].truncatedReason = reason;
  }
  return { frames, truncated, reason };
}

async function opStack(url) {
  const s = needStopped();
  if (!s.art.present) {
    return {
      ok: true, available: false, frames: [], truncated: true, reason: 'no debug info',
      message: 'no .dbg.json/.tsv for ' + (s.exe || 'the attached process') + ': frame names are unknown',
    };
  }
  if (url.searchParams.get('threadId') && Number(url.searchParams.get('threadId')) !== s.stop.threadId) {
    throw bad('E-THREAD', 'only the stopped thread (#' + s.stop.threadId + ') can be walked in this version');
  }
  const { frames, truncated } = await buildFrames(s);
  return { ok: true, frames: frames.map((f) => ({
    frameId: f.frameId, func: f.func, file: f.file, line: f.line, addr: f.addr,
    rbp: f.rbp, ...(f.truncated ? { truncated: true, truncatedReason: f.truncatedReason } : {}),
  })), truncated };
}

                                           
                                                                                                    
function typeWidth(type) {
  const t = String(type || '');
  if (t.endsWith('*')) return { w: 8, signed: false, ptr: true };
  switch (t) {
    case 'int': case 'int_32': return { w: 4, signed: true };
    case 'uint_32': return { w: 4, signed: false };
    case 'int_64': return { w: 8, signed: true };
    case 'uint_64': return { w: 8, signed: false };
    case 'char': case 'uint_8': return { w: 1, signed: false };
    case 'double': return { w: 8, double: true };
    case 'int_8': return { w: 1, signed: true };
    case 'int_16': return { w: 2, signed: true };
    case 'uint_16': return { w: 2, signed: false };
    default: return null;                                                       
  }
}

async function readVariables(sess, frameId) {
  const s = sess;
  if (!s.art.present) {
    return {
      ok: true, available: false, frameId, variables: [], reason: 'no debug info',
      message: 'no .dbg.json/.tsv for ' + (s.exe || 'the attached process') + ': variable locations are unknown',
    };
  }
  const { frames } = await buildFrames(s);
  const fr = frames[frameId];
  if (!fr) throw bad('E-FRAME', 'no frame ' + frameId + ' (have ' + frames.length + ')');
  const fn = fr._fn;
  if (!fn) return { ok: true, available: true, frameId, variables: [] };
  const currentLine = fr.line;
  const out = [];
  for (const v of fn.vars || []) {
    const base = {
      name: v.name, type: v.type, kind: v.kind, slot: v.slot, declLine: v.line,
    };
    const addr = fr.rbp + v.slot;                                                               
    if (currentLine != null && currentLine < v.line) {
      out.push({ ...base, value: null, available: false, reason: 'not declared yet at line ' + currentLine + ' (declared at line ' + v.line + ')' });
      continue;
    }
    if (v.kind === 'aggregate') {
      out.push({ ...base, value: null, address: addr, available: true, reason: 'aggregate: address of the first slot only (element/field offsets are not in .dbg.json yet)' });
      continue;
    }
    const ti = typeWidth(v.type);
    if (!ti) {
      out.push({ ...base, value: null, address: addr, available: false, reason: 'unsupported type "' + v.type + '": address only' });
      continue;
    }
    let r;
    try { r = await s.core.request({ cmd: 'readmem', addr, len: ti.w }); } catch (e) { r = { ok: false, message: e.message }; }
    if (!r.ok) {
      out.push({ ...base, value: null, address: addr, available: false, reason: 'ReadProcessMemory failed: ' + (r.message || r.code || 'unknown') });
      continue;
    }
    const buf = Buffer.from(r.bytes, 'hex');
    let value;
    if (ti.double) {
      value = buf.readDoubleLE(0);
      if (!Number.isFinite(value)) {
        out.push({ ...base, value: null, address: addr, available: false, reason: 'double is NaN/Inf: not representable in JSON' });
        continue;
      }
    } else if (ti.w === 1) value = ti.signed ? buf.readInt8(0) : buf.readUInt8(0);
    else if (ti.w === 2) value = ti.signed ? buf.readInt16LE(0) : buf.readUInt16LE(0);
    else if (ti.w === 4) value = ti.signed ? buf.readInt32LE(0) : buf.readUInt32LE(0);
    else {
      const big = ti.signed ? buf.readBigInt64LE(0) : buf.readBigUInt64LE(0);
      value = Number(big);
      if (!Number.isSafeInteger(value)) {
        out.push({ ...base, value: null, address: addr, available: false, reason: '64-bit value exceeds the JSON-safe integer range' });
        continue;
      }
    }
    out.push({ ...base, value, address: addr, available: true });
  }
  return {
    ok: true, available: true, frameId, func: fn.name, file: fr.file, line: fr.line,
    variables: out,
  };
}

async function opVariables(url) {
  const s = needStopped();
  const frameId = Number(url.searchParams.get('frameId') || 0);
  return readVariables(s, frameId);
}

                                                                        
                                                                         
                                                                         
                                                                         
                                                                         
                                                                         
                                                                        
                                                                       
                                                                         
                                                                        
class EvalError extends Error {
  constructor(msg) { super(msg); this.code = 'E-EVAL'; }
}

function typeInfoOf(type) {
  const t = String(type || '').trim();
  if (!t) return null;
  if (t.endsWith('*')) {
    return { type: t, w: 8, signed: false, ptr: true, pointee: t.slice(0, -1).trim() };
  }
  const arr = /^(.+?)\s*\[\s*\d*\s*\]$/.exec(t);
  if (arr) {
    const el = typeInfoOf(arr[1]);
    return {
      type: t, w: el ? el.w : 8, signed: el ? el.signed : false,
      double: el ? el.double : false, ptr: true, pointee: arr[1].trim(), array: true,
    };
  }
  const ti = typeWidth(t);
  if (!ti) return null;
  return { type: t, w: ti.w, signed: !!ti.signed, double: !!ti.double, ptr: false };
}

function pointeeWidth(ti) {
  const p = ti && ti.pointee ? typeInfoOf(ti.pointee) : null;
  return p ? p.w : 1;
}

function wrapVal(v, ti) {
  if (!ti || ti.double) return v;
  if (ti.w >= 8) return v;
  const bits = ti.w * 8;
  const m = Math.pow(2, bits);
  let x = ((v % m) + m) % m;
  if (ti.signed && x >= m / 2) x -= m;
  return x;
}

function intConst(v) {
  const ti = { type: 'int', w: 4, signed: true, ptr: false };
  return { val: wrapVal(v, ti), typeInfo: ti };
}

function tokenizeExpr(src) {
  const s = String(src);
  const toks = [];
  let i = 0;
  const isIdStart = (c) => /[A-Za-z_]/.test(c);
  const isId = (c) => /[A-Za-z0-9_]/.test(c);
  while (i < s.length) {
    const c = s[i];
    if (/\s/.test(c)) { i++; continue; }
    if (/[0-9]/.test(c)) {
      let j = i;
      if (c === '0' && (s[i + 1] === 'x' || s[i + 1] === 'X')) {
        j = i + 2;
        while (j < s.length && /[0-9a-fA-F]/.test(s[j])) j++;
        if (j === i + 2) throw new EvalError('bad hex literal at offset ' + i);
        toks.push({ t: 'num', v: parseInt(s.slice(i, j), 16), raw: s.slice(i, j) });
      } else {
        while (j < s.length && /[0-9]/.test(s[j])) j++;
        toks.push({ t: 'num', v: parseInt(s.slice(i, j), 10), raw: s.slice(i, j) });
      }
      i = j;
      continue;
    }
    if (c === "'") {
      let j = i + 1;
      if (j >= s.length) throw new EvalError('unterminated character literal');
      let ch = s[j];
      if (ch === '\\') {
        j++;
        const e = s[j];
        if (e === undefined) throw new EvalError('unterminated character escape');
        const map = { n: 10, t: 9, r: 13, b: 8, f: 12, '0': 0, '\\': 92, "'": 39, '"': 34 };
        ch = map[e] != null ? String.fromCharCode(map[e]) : e;
        j++;
      } else {
        j++;
      }
      if (s[j] !== "'") throw new EvalError('character literal must hold exactly one character');
      const bytes = Buffer.from(ch, 'utf8');
      if (bytes.length !== 1) throw new EvalError('char is one byte; "' + ch + '" is ' + bytes.length + ' UTF-8 bytes');
      toks.push({ t: 'char', v: bytes[0] });
      i = j + 1;
      continue;
    }
    if (c === '"') {
      let j = i + 1;
      let out = '';
      while (j < s.length && s[j] !== '"') {
        if (s[j] === '\\') {
          j++;
          const e = s[j];
          if (e === undefined) throw new EvalError('unterminated string literal');
          const map = { n: '\n', t: '\t', r: '\r', b: '\b', f: '\f', '0': '\0', '\\': '\\', '"': '"', "'": "'" };
          out += map[e] != null ? map[e] : e;
          j++;
        } else {
          out += s[j];
          j++;
        }
      }
      if (j >= s.length || s[j] !== '"') throw new EvalError('unterminated string literal');
      toks.push({ t: 'str', bytes: Buffer.from(out, 'utf8') });
      i = j + 1;
      continue;
    }
    if (isIdStart(c)) {
      let j = i + 1;
      while (j < s.length && isId(s[j])) j++;
      toks.push({ t: 'id', name: s.slice(i, j) });
      i = j;
      continue;
    }
    const three = s.slice(i, i + 3);
    const two = s.slice(i, i + 2);
    if (['<<', '>>', '<=', '>=', '==', '!=', '&&', '||'].includes(two)) {
      toks.push({ t: 'op', op: two });
      i += 2;
      continue;
    }
    if ('+-*/%&|^~!<>()[]?:.,'.includes(c)) {
      toks.push({ t: 'op', op: c });
      i++;
      continue;
    }
    throw new EvalError('unexpected character "' + c + '" in the expression');
  }
  toks.push({ t: 'eof', op: '' });
  return toks;
}

function parseExpression(src) {
  const toks = tokenizeExpr(src);
  let p = 0;
  const peek = () => toks[p];
  const eat = (op) => { if (toks[p].t === 'op' && toks[p].op === op) { p++; return true; } return false; };
  const expect = (op) => { if (!eat(op)) throw new EvalError('expected "' + op + '" in the expression'); };

  function parseTernary() {
    let c = parseOr();
    if (eat('?')) {
      const a = parseTernary();
      expect(':');
      const b = parseTernary();
      c = { k: 'tern', c, a, b };
    }
    return c;
  }
  function parseOr() {
    let l = parseAnd();
    while (eat('||')) l = { k: 'bin', op: '||', l, r: parseAnd() };
    return l;
  }
  function parseAnd() {
    let l = parseBitOr();
    while (eat('&&')) l = { k: 'bin', op: '&&', l, r: parseBitOr() };
    return l;
  }
  function parseBitOr() {
    let l = parseBitXor();
    while (eat('|')) l = { k: 'bin', op: '|', l, r: parseBitXor() };
    return l;
  }
  function parseBitXor() {
    let l = parseBitAnd();
    while (eat('^')) l = { k: 'bin', op: '^', l, r: parseBitAnd() };
    return l;
  }
  function parseBitAnd() {
    let l = parseEq();
    while (eat('&')) l = { k: 'bin', op: '&', l, r: parseEq() };
    return l;
  }
  function parseEq() {
    let l = parseRel();
    for (;;) {
      if (eat('==')) l = { k: 'bin', op: '==', l, r: parseRel() };
      else if (eat('!=')) l = { k: 'bin', op: '!=', l, r: parseRel() };
      else return l;
    }
  }
  function parseRel() {
    let l = parseShift();
    for (;;) {
      let op = null;
      for (const o of ['<=', '>=', '<', '>']) if (eat(o)) { op = o; break; }
      if (!op) return l;
      l = { k: 'bin', op, l, r: parseShift() };
    }
  }
  function parseShift() {
    let l = parseAdd();
    for (;;) {
      if (eat('<<')) l = { k: 'bin', op: '<<', l, r: parseAdd() };
      else if (eat('>>')) l = { k: 'bin', op: '>>', l, r: parseAdd() };
      else return l;
    }
  }
  function parseAdd() {
    let l = parseMul();
    for (;;) {
      if (eat('+')) l = { k: 'bin', op: '+', l, r: parseMul() };
      else if (eat('-')) l = { k: 'bin', op: '-', l, r: parseMul() };
      else return l;
    }
  }
  function parseMul() {
    let l = parseUnary();
    for (;;) {
      if (eat('*')) l = { k: 'bin', op: '*', l, r: parseUnary() };
      else if (eat('/')) l = { k: 'bin', op: '/', l, r: parseUnary() };
      else if (eat('%')) l = { k: 'bin', op: '%', l, r: parseUnary() };
      else return l;
    }
  }
  function parseUnary() {
    if (eat('-')) return { k: 'un', op: '-', e: parseUnary() };
    if (eat('!')) return { k: 'un', op: '!', e: parseUnary() };
    if (eat('~')) return { k: 'un', op: '~', e: parseUnary() };
    if (eat('*')) return { k: 'un', op: '*', e: parseUnary() };
    if (eat('&')) throw new EvalError('address-of (&) is not supported: .dbg.json has no symbol table beyond frame slots');
    return parsePostfix();
  }
  function parsePostfix() {
    let e = parsePrimary();
    for (;;) {
      if (eat('[')) {
        const idx = parseTernary();
        expect(']');
        e = { k: 'index', base: e, idx };
      } else if (eat('.')) {
        throw new EvalError('no field table: .dbg.json has no struct field layout, so .field cannot be evaluated');
      } else {
        return e;
      }
    }
  }
  function parsePrimary() {
    const t = peek();
    if (t.t === 'num') { p++; return { k: 'num', v: t.v }; }
    if (t.t === 'char') { p++; return { k: 'char', v: t.v }; }
    if (t.t === 'str') { p++; return { k: 'str', bytes: t.bytes }; }
    if (t.t === 'id') { p++; return { k: 'name', name: t.name }; }
    if (t.t === 'op' && t.op === '(') {
      p++;
      const e = parseTernary();
      expect(')');
      return e;
    }
    throw new EvalError('unexpected token "' + (t.name || t.op || t.t) + '"');
  }

  const ast = parseTernary();
  if (peek().t !== 'eof') throw new EvalError('trailing token "' + (peek().name || peek().op || peek().t) + '"');
  return ast;
}

async function readScalar(sess, addr, ti) {
  const r = await sess.core.request({ cmd: 'readmem', addr, len: ti.w });
  if (!r.ok) throw new EvalError('cannot read ' + ti.w + ' byte(s) at 0x' + Number(addr).toString(16) + ': ' + (r.message || r.code || 'read failed'));
  const buf = Buffer.from(r.bytes, 'hex');
  if (buf.length !== ti.w) throw new EvalError('short read at 0x' + Number(addr).toString(16));
  if (ti.double) {
    const d = buf.readDoubleLE(0);
    if (!Number.isFinite(d)) throw new EvalError('double at 0x' + Number(addr).toString(16) + ' is NaN/Inf');
    return d;
  }
  if (ti.w === 1) return ti.signed ? buf.readInt8(0) : buf.readUInt8(0);
  if (ti.w === 2) return ti.signed ? buf.readInt16LE(0) : buf.readUInt16LE(0);
  if (ti.w === 4) return ti.signed ? buf.readInt32LE(0) : buf.readUInt32LE(0);
  const n = Number(ti.signed ? buf.readBigInt64LE(0) : buf.readBigUInt64LE(0));
  if (!Number.isSafeInteger(n)) throw new EvalError('64-bit value at 0x' + Number(addr).toString(16) + ' exceeds 2^53');
  return n;
}

async function resolveName(ctx, name) {
  const frames = ctx.frames;
  const order = [ctx.frameId];
  for (let i = 0; i < frames.length; i++) if (i !== ctx.frameId) order.push(i);
  for (const fi of order) {
    const fr = frames[fi];
    if (!fr || !fr._fn) continue;
    const v = (fr._fn.vars || []).find((x) => x.name === name);
    if (!v) continue;
    if (fr.line != null && v.line != null && fr.line < v.line) continue;                      
    const addr = fr.rbp + v.slot;
    const ti = typeInfoOf(v.type);
    if (v.kind === 'aggregate') {
      return { val: null, typeInfo: ti || { type: v.type, w: 8, signed: false, ptr: true, pointee: null }, address: addr, aggregate: true };
    }
    if (!ti) throw new EvalError('unsupported type "' + v.type + '" for "' + name + '"');
    const value = await readScalar(ctx.sess, addr, ti);
    return { val: value, typeInfo: ti, address: addr };
  }
  throw new EvalError('unknown identifier "' + name + '"');
}

function asPointerValue(r) {
  if (r.bytes) throw new EvalError('a string literal has no address in the target: compare it with a pointer instead');
  if (r.aggregate) return r.address;
  if (!r.typeInfo || !r.typeInfo.ptr) throw new EvalError('not a pointer');
  return r.val;
}

function truthy(r) {
  if (r.bytes) return r.bytes.length > 0;
  if (r.aggregate) throw new EvalError('an aggregate cannot be used as a condition');
  return r.val !== 0;
}

function compareNumbers(l, r, op) {
  const signed = !!(l.typeInfo && r.typeInfo && l.typeInfo.signed && r.typeInfo.signed &&
                    !l.typeInfo.ptr && !r.typeInfo.ptr);
  let a = l.val, b = r.val;
  if (!signed) {
                                                                               
    a = a < 0 ? a + 4294967296 : a;
    b = b < 0 ? b + 4294967296 : b;
  }
  switch (op) {
    case '==': return a === b ? 1 : 0;
    case '!=': return a !== b ? 1 : 0;
    case '<': return a < b ? 1 : 0;
    case '<=': return a <= b ? 1 : 0;
    case '>': return a > b ? 1 : 0;
    case '>=': return a >= b ? 1 : 0;
  }
  throw new EvalError('unknown comparison ' + op);
}

async function compareWithString(ctx, lit, other, op) {
  if (op !== '==' && op !== '!=') throw new EvalError('string literals only support == and !=');
  if (other.bytes) {
    const same = Buffer.compare(lit.bytes, other.bytes) === 0;
    return (op === '==' ? same : !same) ? 1 : 0;
  }
  const addr = asPointerValue(other);
  const r = await ctx.sess.core.request({ cmd: 'readmem', addr, len: lit.bytes.length });
  if (!r.ok) throw new EvalError('cannot read the string at 0x' + Number(addr).toString(16) + ': ' + (r.message || r.code));
  const got = Buffer.from(r.bytes, 'hex');
  const same = got.length === lit.bytes.length && Buffer.compare(got, lit.bytes) === 0;
  return (op === '==' ? same : !same) ? 1 : 0;
}

async function evalNode(node, ctx) {
  switch (node.k) {
    case 'num': return intConst(node.v);
    case 'char': return { val: node.v, typeInfo: { type: 'char', w: 1, signed: false, ptr: false } };
    case 'str': return { val: null, bytes: node.bytes, typeInfo: { type: 'char*', w: 8, signed: false, ptr: true, pointee: 'char' } };
    case 'name': return resolveName(ctx, node.name);
    case 'un': {
      if (node.op === '*') {
        const e = await evalNode(node.e, ctx);
        const addr = asPointerValue(e);
        if (e.bytes) throw new EvalError('cannot dereference a string literal');
        const pointee = e.typeInfo && e.typeInfo.pointee ? e.typeInfo.pointee : 'int';
        const ti = typeInfoOf(pointee);
        if (!ti) throw new EvalError('cannot dereference into unknown type "' + pointee + '"');
        const value = await readScalar(ctx.sess, addr, ti);
        return { val: value, typeInfo: ti, address: addr };
      }
      const e = await evalNode(node.e, ctx);
      if (e.bytes || e.aggregate || !e.typeInfo) throw new EvalError('operator ' + node.op + ' needs a scalar operand');
      if (node.op === '-') return { val: wrapVal(-e.val, e.typeInfo), typeInfo: e.typeInfo, address: e.address };
      if (node.op === '~') return intConst(~e.val);
      if (node.op === '!') return intConst(truthy(e) ? 0 : 1);
      throw new EvalError('unknown unary operator ' + node.op);
    }
    case 'index': {
      const base = await evalNode(node.base, ctx);
      const idx = await evalNode(node.idx, ctx);
      if (idx.bytes || idx.aggregate) throw new EvalError('the subscript must be an integer');
      if (idx.val < 0) throw new EvalError('negative subscript ' + idx.val);
      let addr, elemType;
      if (base.aggregate) {
        addr = base.address;
        const m = /^(.+?)\s*\[/.exec(base.typeInfo.type);
        elemType = m ? m[1].trim() : (base.typeInfo.pointee || 'char');
      } else if (base.typeInfo && base.typeInfo.ptr) {
        addr = asPointerValue(base);
        elemType = base.typeInfo.pointee || 'char';
      } else {
        throw new EvalError('[] needs an array or a pointer');
      }
      const ti = typeInfoOf(elemType) || { type: elemType, w: 8, signed: false, ptr: true, pointee: null };
      const stride = ti.w;                                                                                 
      addr = addr + idx.val * stride;
      const value = ti.double ? await readScalar(ctx.sess, addr, ti) : await readScalar(ctx.sess, addr, ti);
      return { val: value, typeInfo: ti, address: addr };
    }
    case 'tern': {
      const c = await evalNode(node.c, ctx);
      const pick = truthy(c) ? node.a : node.b;
      return evalNode(pick, ctx);
    }
    case 'bin': {
      if (node.op === '&&' || node.op === '||') {
        const l = await evalNode(node.l, ctx);
        const lt = truthy(l);
        if (node.op === '&&' && !lt) return intConst(0);
        if (node.op === '||' && lt) return intConst(1);
        const r = await evalNode(node.r, ctx);
        return intConst(truthy(r) ? 1 : 0);
      }
      const l = await evalNode(node.l, ctx);
      const r = await evalNode(node.r, ctx);

      if (l.bytes || r.bytes) {
        if (node.op !== '==' && node.op !== '!=') {
          throw new EvalError('string literals only support comparison (== / !=); concatenation is not implemented');
        }
        const v = l.bytes ? await compareWithString(ctx, l, r, node.op)
                          : await compareWithString(ctx, r, l, node.op);
        return intConst(v);
      }

      if (node.op === '==' || node.op === '!=' || node.op === '<' || node.op === '<=' ||
          node.op === '>' || node.op === '>=') {
        if (l.aggregate || r.aggregate || !l.typeInfo || !r.typeInfo) throw new EvalError('comparison needs scalar operands');
        return intConst(compareNumbers(l, r, node.op));
      }

                              
      const lp = l.typeInfo && l.typeInfo.ptr;
      const rp = r.typeInfo && r.typeInfo.ptr;
      if (node.op === '+' || node.op === '-') {
        if (lp && rp) {
          if (node.op !== '-') throw new EvalError('pointer + pointer is not meaningful');
          const stride = pointeeWidth(l.typeInfo) || 1;
          const diff = (asPointerValue(l) - asPointerValue(r)) / stride;
          return intConst(Math.trunc(diff));
        }
        if (lp || rp) {
          const ptr = lp ? l : r;
          const idx = lp ? r : l;
          if (idx.bytes || idx.aggregate || !idx.typeInfo || idx.typeInfo.ptr) throw new EvalError('pointer arithmetic needs an integer');
          const stride = pointeeWidth(ptr.typeInfo) || 1;
          const base = asPointerValue(ptr);
          const off = idx.val * stride * (lp ? 1 : 1);
          if (!lp && node.op === '-') throw new EvalError('int - pointer is not meaningful');
          const pti = { ...ptr.typeInfo };
          return { val: base + (node.op === '-' ? -off : off), typeInfo: pti, address: undefined };
        }
      }

      if (l.aggregate || r.aggregate) throw new EvalError('aggregates only support [] indexing');
      if (!l.typeInfo || !r.typeInfo) throw new EvalError('unsupported operand');
                                                                                 
      const ti = {
        type: (l.typeInfo.w >= 8 || r.typeInfo.w >= 8) ? 'int_64' : 'int',
        w: Math.max(l.typeInfo.w, r.typeInfo.w),
        signed: l.typeInfo.signed && r.typeInfo.signed,
        double: !!(l.typeInfo.double || r.typeInfo.double),
        ptr: false,
      };
      const a = l.val, b = r.val;
      let v;
      switch (node.op) {
        case '+': v = a + b; break;
        case '-': v = a - b; break;
        case '*': v = a * b; break;
        case '/':
          if (b === 0) throw new EvalError('division by zero');
          v = ti.double ? a / b : Math.trunc(a / b);
          break;
        case '%':
          if (b === 0) throw new EvalError('modulo by zero');
          v = a % b;
          break;
        case '<<': v = a * Math.pow(2, b & (ti.w * 8 - 1)); break;
        case '>>': v = Math.floor(a / Math.pow(2, b & (ti.w * 8 - 1))); break;
        case '&': v = a & b; break;
        case '|': v = a | b; break;
        case '^': v = a ^ b; break;
        default: throw new EvalError('unknown operator ' + node.op);
      }
      return { val: wrapVal(v, ti), typeInfo: { ...ti, type: ti.double ? 'double' : ti.type } };
    }
  }
  throw new EvalError('unknown expression node');
}

async function evaluateExpression(sess, frameId, exprText) {
  if (!sess.art.present) throw new EvalError('no debug info: .dbg.json/.tsv is missing');
  const text = String(exprText == null ? '' : exprText).trim();
  if (!text) throw new EvalError('empty expression');
  const { frames } = await buildFrames(sess);
  if (!frames[frameId]) throw new EvalError('no frame ' + frameId + ' (have ' + frames.length + ')');
  const ast = parseExpression(text);
  const r = await evalNode(ast, { sess, frames, frameId, cache: new Map() });
  const out = { type: r.typeInfo ? r.typeInfo.type : 'int', value: null, address: null };
  if (r.bytes) {
    throw new EvalError('a string literal has no address in the target: compare it with a pointer');
  }
  if (r.aggregate) {
    out.value = null;
    out.address = r.address;
    return out;
  }
  if (r.typeInfo && r.typeInfo.ptr) {
    const v = r.val == null ? null : toStatic(sess, r.val);
    out.value = v;
    out.address = v;
    return out;
  }
  out.value = r.val;
  if (r.address != null) out.address = r.address;
  return out;
}

async function opEvaluate(body) {
  let s;
  if (body && body.sessionId) {
    s = sessions.find((x) => x.id === body.sessionId);
    if (!s) throw bad('E-NO-SESSION', 'no debug session with id ' + body.sessionId);
    if (!s.stop) throw conflict('E-NOT-STOPPED', s.exitCode !== null ? 'the target has exited' : 'the target is running: stop it first');
  } else {
    s = needStopped();
  }
  if (!body || body.expr == null) throw bad('E-ARG', 'expr is required');
  const frameId = body.frameId == null ? 0 : Number(body.frameId);
  try {
    const r = await evaluateExpression(s, frameId, String(body.expr));
    return { ok: true, frameId, ...r };
  } catch (e) {
    if (e instanceof EvalError) throw new HttpError(400, 'E-EVAL', e.message);
    throw e;
  }
}


function parseAddr(v) {
  if (typeof v === 'number') {
    if (!Number.isFinite(v) || v < 0) throw bad('E-ADDR', 'bad address');
    return v;
  }
  const s = String(v).trim();
  let n;
  if (/^0x[0-9a-f]+$/i.test(s)) n = parseInt(s, 16);
  else if (/^[0-9]+$/.test(s)) n = parseInt(s, 10);
  else n = NaN;
  if (!Number.isFinite(n) || n < 0) throw bad('E-ADDR', 'bad address: ' + v);
  if (!Number.isSafeInteger(n)) throw bad('E-ADDR', 'address above 2^53: ' + v);
  return n;
}

async function opMemory(url) {
  const s = needSession();
  if (url.searchParams.get('addr') == null) throw bad('E-ARG', 'addr is required');
  const addrIn = parseAddr(url.searchParams.get('addr'));
  let len = url.searchParams.get('len') == null ? 64 : parseAddr(url.searchParams.get('len'));
  if (len <= 0) throw bad('E-ARG', 'len must be positive');
  if (len > 65536) throw bad('E-ARG', 'len must be <= 65536');
  const addr = toRuntime(s, addrIn);
  let r;
  try { r = await s.core.request({ cmd: 'readmem', addr, len }); } catch (e) { throw new HttpError(500, 'E-CORE', e.message); }
  if (!r.ok) throw new HttpError(400, r.code || 'E-READ', r.message || 'ReadProcessMemory failed', { addr: addrIn, len });
  const buf = Buffer.from(r.bytes, 'hex');
  let ascii = '';
  for (const byte of buf) ascii += byte >= 0x20 && byte <= 0x7e ? String.fromCharCode(byte) : '.';
  return { ok: true, addr: addrIn, runtimeAddr: addr, len: buf.length, bytes: buf.toString('hex'), ascii };
}

async function opRegisters(url) {
  const s = needStopped();
  const tid = url.searchParams.get('threadId');
  if (tid && Number(tid) !== s.stop.threadId) throw bad('E-THREAD', 'only the stopped thread (#' + s.stop.threadId + ') has a context');
  let r;
  try { r = await s.core.request({ cmd: 'regs' }); } catch (e) { throw new HttpError(500, 'E-CORE', e.message); }
  if (!r.ok) throw new HttpError(409, r.code || 'E-CTX', r.message || 'GetThreadContext failed');
  const regs = {};
  for (const [k, v] of Object.entries(r.regs)) regs[k] = toStatic(s, v);
  return { ok: true, threadId: s.stop.threadId, regs };
}

function opCapabilities() {
  try {
    const cap = JSON.parse(fs.readFileSync(CAP_JSON, 'utf8'));
    return { ok: true, version: cap.version, host: 'debugger\\server.mjs', debugger: cap.debugger || [] };
  } catch (e) {
    return { ok: true, version: null, host: 'debugger\\server.mjs', debugger: [], note: 'capabilities.json unreadable: ' + e.message };
  }
}

                                                                        
                                                                         
                                                                        
function sendJson(res, status, obj) {
  const body = JSON.stringify(obj);
  res.writeHead(status, {
    'Content-Type': 'application/json; charset=utf-8',
    'Content-Length': Buffer.byteLength(body),
    'Cache-Control': 'no-store',
  });
  res.end(body);
}

function readBody(req) {
  return new Promise((resolve, reject) => {
    let data = '';
    req.setEncoding('utf8');
    req.on('data', (c) => {
      data += c;
      if (data.length > 4 * 1024 * 1024) { reject(bad('E-BODY', 'request body too large')); req.destroy(); }
    });
    req.on('end', () => {
      if (!data.trim()) return resolve({});
      try { resolve(JSON.parse(data)); } catch (e) { reject(bad('E-JSON', 'body is not valid JSON: ' + e.message)); }
    });
    req.on('error', reject);
  });
}

const pendingSse = new Set();

function attachSse(sess, res) {
  sess.clients.add(res);
  for (const ev of sess.events) {
    try { sseWrite(res, ev.event, ev.data); } catch {              }
  }
}

const server = http.createServer(async (req, res) => {
  const url = new URL(req.url, 'http://127.0.0.1');
  const p = url.pathname;
  const m = req.method;

  try {
    if (m === 'GET' && (p === '/' || p === '/api/debug' || p === '/api/debug/')) {
      return sendJson(res, 200, {
        ok: true,
        name: 'flint-dbg',
        version: 1,
        endpoints: [
          'POST   /api/debug/launch', 'POST /api/debug/attach', 'POST /api/debug/terminate', 'GET /api/debug/state',
          'POST   /api/debug/breakpoints', 'GET /api/debug/breakpoints', 'DELETE /api/debug/breakpoints/<id>',
          'POST   /api/debug/breakpoints/<id>/condition',
          'POST   /api/debug/resume', 'POST /api/debug/pause',
          'GET    /api/debug/threads', 'GET /api/debug/stack', 'GET /api/debug/variables',
          'POST   /api/debug/evaluate',
          'GET    /api/debug/memory', 'GET /api/debug/registers',
          'GET    /api/debug/events (SSE)', 'GET /api/debug/capabilities',
        ],
        note: 'debugger R-D-02 (attach), R-D-08 (conditions), R-D-14 (evaluate) are implemented; '
            + 'DAP over stdio: node debugger\\dap.mjs (or node debugger\\server.mjs --dap)',
      });
    }

    if (m === 'GET' && p === '/api/debug/state') return sendJson(res, 200, await opState());
    if (m === 'GET' && p === '/api/debug/breakpoints') return sendJson(res, 200, { ok: true, breakpoints: opListBreakpoints() });
    if (m === 'GET' && p === '/api/debug/threads') return sendJson(res, 200, await opThreads());
    if (m === 'GET' && p === '/api/debug/stack') return sendJson(res, 200, await opStack(url));
    if (m === 'GET' && p === '/api/debug/variables') return sendJson(res, 200, await opVariables(url));
    if (m === 'GET' && p === '/api/debug/memory') return sendJson(res, 200, await opMemory(url));
    if (m === 'GET' && p === '/api/debug/registers') return sendJson(res, 200, await opRegisters(url));
    if (m === 'GET' && p === '/api/debug/capabilities') return sendJson(res, 200, opCapabilities());

    if (m === 'GET' && p === '/api/debug/events') {
      res.writeHead(200, {
        'Content-Type': 'text/event-stream; charset=utf-8',
        'Cache-Control': 'no-cache, no-transform',
        Connection: 'keep-alive',
        'X-Accel-Buffering': 'no',
      });
      res.write(': flint-dbg event stream\n\n');
      const sid = url.searchParams.get('sessionId');
      const sess = sid ? sessions.find((x) => x.id === sid) : currentSession;
      if (sess) attachSse(sess, res);
      else pendingSse.add(res);
      const ping = setInterval(() => { try { res.write(': ping\n\n'); } catch {              } }, 15000);
      ping.unref?.();
      req.on('close', () => {
        clearInterval(ping);
        pendingSse.delete(res);
        for (const s of sessions) s.clients.delete(res);
      });
      return;
    }

    if (m === 'POST' && p === '/api/debug/launch') {
      const body = await readBody(req);
      return sendJson(res, 200, await opLaunch(body));
    }
    if (m === 'POST' && p === '/api/debug/attach') {
      const body = await readBody(req);
      return sendJson(res, 200, await opAttach(body));
    }
    if (m === 'POST' && p === '/api/debug/evaluate') {
      const body = await readBody(req);
      return sendJson(res, 200, await opEvaluate(body));
    }
    if (m === 'POST' && p === '/api/debug/terminate') {
      const body = await readBody(req);
      return sendJson(res, 200, await opTerminate(body));
    }
    if (m === 'POST' && /^\/api\/debug\/breakpoints\/[^/]+\/condition$/.test(p)) {
      const id = decodeURIComponent(p.slice('/api/debug/breakpoints/'.length, -'/condition'.length));
      const body = await readBody(req);
      return sendJson(res, 200, opSetCondition(id, body));
    }
    if (m === 'POST' && p === '/api/debug/breakpoints') {
      const body = await readBody(req);
      return sendJson(res, 200, await opAddBreakpoint(body));
    }
    if (m === 'DELETE' && p.startsWith('/api/debug/breakpoints/')) {
      const id = decodeURIComponent(p.slice('/api/debug/breakpoints/'.length));
      return sendJson(res, 200, await opDeleteBreakpoint(id));
    }
    if (m === 'POST' && p === '/api/debug/resume') {
      const body = await readBody(req);
      return sendJson(res, 200, await opResume(body));
    }
    if (m === 'POST' && p === '/api/debug/pause') {
      const body = await readBody(req);
      return sendJson(res, 200, await opPause(body));
    }

    return sendJson(res, 404, { ok: false, code: 'E-NO-ROUTE', message: 'no route for ' + m + ' ' + p });
  } catch (e) {
    if (e instanceof HttpError) {
      return sendJson(res, e.status, { ok: false, code: e.code, message: e.message, detail: e.detail });
    }
    return sendJson(res, 500, {
      ok: false, code: 'E-INTERNAL', message: String(e && e.message || e),
      detail: { stack: String(e && e.stack || '').split('\n').slice(0, 6).join('\n') },
    });
  }
});

                                                                        
                                                                         
                                                                        
function shutdown() {
  for (const s of sessions) { try { s.core.kill(); } catch {              } }
  process.exit(0);
}
process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);
process.on('exit', () => { for (const s of sessions) { try { s.core.kill(); } catch {              } } });

                                                                        
                                                                         
                                                                        
export function waitForStop(sess, timeoutMs = 8000) {
  return new Promise((resolve) => {
    const t0 = Date.now();
    const tick = () => {
      if (sess.stop || sess.exitCode !== null || sess.detached) return resolve(sess.stop || sess.exitCode);
      if (Date.now() - t0 > timeoutMs) return resolve(null);
      setTimeout(tick, 20);
    };
    tick();
  });
}

export {
  sessions, currentSession, Session, Core, HttpError, ensureCore,
  opLaunch, opAttach, opState, opTerminate,
  opAddBreakpoint, opDeleteBreakpoint, opSetCondition, opListBreakpoints,
  opResume, opPause, opThreads, opStack, opVariables, opEvaluate,
  opMemory, opRegisters, opCapabilities,
  buildFrames, readVariables, evaluateExpression, EvalError,
  loadArtifactsLoose, toStatic, toRuntime, typeWidth,
};

                                                                        
                                                                          
                                                                        
const IS_MAIN = (() => {
  try { return !!process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url); }
  catch { return false; }
})();

if (IS_MAIN) {
  if (ARGS.includes('--dap')) {
                                                                                
                                                                                  
    import('./dap.mjs').catch((e) => {
      console.error('flint-dap: ' + (e && e.message || e));
      process.exit(1);
    });
  } else {
    ensureCore();
    server.listen(PORT, HOST, () => {
      const addr = server.address();
      console.log('flint-dbg listening on http://' + HOST + ':' + addr.port);
      console.log('  debug kernel: ' + CORE_EXE);
      console.log('  capture dir : ' + TMPDIR);
    });
  }
}
