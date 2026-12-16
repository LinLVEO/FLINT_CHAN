                                                                                  
                                                 
  
                                        
                                                                 
                                                                                   
                                                                                       
                                                                                  
                                       
  
                                               
                                                                                      
                                                                                    
                                                                                     
  
        
                          
                                                       
  
              

import * as core from './server.mjs';

                                                                        
                                                                         
                                                                        
let outSeq = 0;

function writeRaw(obj) {
  obj.seq = ++outSeq;
  const json = JSON.stringify(obj);
  const bytes = Buffer.byteLength(json, 'utf8');
  process.stdout.write('Content-Length: ' + bytes + '\r\n\r\n' + json);
}

function respond(req, body, success = true, message) {
  const msg = {
    type: 'response',
    request_seq: req.seq,
    success,
    command: req.command,
  };
  if (body !== undefined) msg.body = body;
  if (message) msg.message = message;
  writeRaw(msg);
}

function sendEvent(name, body) {
  writeRaw({ type: 'event', event: name, body: body || {} });
}

const MAX_BODY = 16 * 1024 * 1024;
let inbuf = Buffer.alloc(0);

function headerEnd(buf) {
  const crlf = buf.indexOf('\r\n\r\n');
  const lf = buf.indexOf('\n\n');
  if (crlf < 0 && lf < 0) return null;
  if (crlf >= 0 && (lf < 0 || crlf <= lf)) return { at: crlf, skip: 4 };
  return { at: lf, skip: 2 };
}

function pump() {
  for (;;) {
    const h = headerEnd(inbuf);
    if (!h) return;
    const header = inbuf.subarray(0, h.at).toString('latin1');
    const m = /content-length\s*:\s*(\d+)/i.exec(header);
    if (!m) {
                                                                        
      inbuf = inbuf.subarray(h.at + h.skip);
      continue;
    }
    const len = Number(m[1]);
    if (!Number.isSafeInteger(len) || len < 0 || len > MAX_BODY) {
      inbuf = inbuf.subarray(h.at + h.skip);
      continue;
    }
    const start = h.at + h.skip;
    if (inbuf.length < start + len) return;                                       
    const bodyBuf = inbuf.subarray(start, start + len);
    inbuf = inbuf.subarray(start + len);
    let msg;
    try {
      msg = JSON.parse(bodyBuf.toString('utf8'));
    } catch {
      continue;                                                                              
    }
    handleRequest(msg);
  }
}

                                                                        
                                                                         
                                                                        
let sess = null;
let configured = false;
let stopOnEntry = false;
let pendingEntry = null;
const bpsBySource = new Map();

function onSessionEvent(name, data) {
  if (name === 'stopped') {
    if (!configured) { pendingEntry = data; return; }
    sendEvent('stopped', {
      reason: data.reason,
      threadId: data.threadId,
      allThreadsStopped: false,
    });
    return;
  }
  if (name === 'output') {
    sendEvent('output', {
      category: data.stream === 'stderr' ? 'stderr' : 'stdout',
      output: data.text,
    });
    return;
  }
  if (name === 'exited') {
    sendEvent('exited', { exitCode: data.exitCode });
    sendEvent('terminated', {});
  }
}

async function endSession() {
  if (!sess) return;
  try { await core.opTerminate({ sessionId: sess.id }); } catch {              }
  sess = null;
  configured = false;
  pendingEntry = null;
  bpsBySource.clear();
}

                                                                        
                                                                         
                                                                        
async function dispatch(req) {
  if (!req || req.type !== 'request' || typeof req.command !== 'string') return;

  switch (req.command) {
    case 'initialize': {
      respond(req, {
        capabilities: {
          supportsConfigurationDoneRequest: true,
          supportsConditionalBreakpoints: true,
          supportsEvaluateForHovers: true,
          supportsTerminateRequest: true,
          supportsHitConditionalBreakpoints: true,
          supportsSetVariable: false,
          supportsRestartRequest: false,
          supportsStepBack: false,
          supportsDelayedStackTraceLoading: false,
          exceptionBreakpointFilters: [],
        },
      });
      sendEvent('initialized', {});
      return;
    }

    case 'launch': {
      const args = req.arguments || {};
      if (!args.program) throw new Error('launch needs "program"');
      await endSession();
      const argText = Array.isArray(args.args) ? args.args.join(' ') : (args.args == null ? '' : String(args.args));
      await core.opLaunch({ exe: args.program, args: argText, stopOnEntry: true });
      sess = core.currentSession;
      stopOnEntry = !!args.stopOnEntry;
      configured = false;
      pendingEntry = null;
      bpsBySource.clear();
      core.addSessionListener(sess, onSessionEvent);
      const st = await core.waitForStop(sess, 10000);
      if (!st) throw new Error('the target did not stop at entry (no debug event in 10s)');
      respond(req, {});
      return;
    }

    case 'attach': {
      const args = req.arguments || {};
      if (!args.pid) throw new Error('attach needs "pid"');
      await endSession();
      await core.opAttach({ pid: args.pid });
      sess = core.currentSession;
      stopOnEntry = false;
      configured = false;
      pendingEntry = null;
      bpsBySource.clear();
      core.addSessionListener(sess, onSessionEvent);
      const st = await core.waitForStop(sess, 10000);
      if (!st) throw new Error('attached, but the target did not break in (10s)');
      respond(req, {});
      return;
    }

    case 'setBreakpoints': {
      const args = req.arguments || {};
      const src = args.source && args.source.path ? String(args.source.path) : null;
      if (!src) throw new Error('setBreakpoints needs source.path');
      const old = bpsBySource.get(src) || [];
      for (const b of old) { try { await core.opDeleteBreakpoint(b.id); } catch {                          } }
      const wanted = Array.isArray(args.breakpoints) ? args.breakpoints : [];
      const results = [];
      const kept = [];
      for (const b of wanted) {
        const r = await core.opAddBreakpoint({ file: src, line: b.line });
        let verified = r.verified === true;
        let message;
        const hasCond = b.condition != null && String(b.condition).trim() !== '';
        const hasHit = b.hitCondition != null && String(b.hitCondition).trim() !== '';
        if (r.id && (hasCond || hasHit)) {
          try {
            const opts = {};
            if (hasCond) opts.expr = String(b.condition);
            if (hasHit) {
              const n = Number(String(b.hitCondition).trim());
              if (!Number.isInteger(n) || n < 1) throw new Error('hitCondition must be a positive integer (1-based)');
              opts.hitCount = n;
            }
            core.opSetCondition(r.id, opts);
          } catch (e) { verified = false; message = e.message; }
        }
        if (r.id && verified) kept.push({ id: r.id });
        else if (r.id) { try { await core.opDeleteBreakpoint(r.id); } catch {              } }
        results.push({
          verified,
          line: r.line != null ? r.line : Number(b.line),
          source: { path: src },
          ...(message ? { message } : {}),
          ...(r.id && verified ? { id: r.id } : {}),
        });
      }
      bpsBySource.set(src, kept);
      respond(req, { breakpoints: results });
      return;
    }

    case 'configurationDone': {
      configured = true;
      respond(req, {});
      if (stopOnEntry) {
        sendEvent('stopped', {
          reason: 'entry',
          threadId: pendingEntry ? pendingEntry.threadId : 0,
          allThreadsStopped: false,
        });
      } else {
        const st = pendingEntry || (sess && sess.stop);
        if (st) await core.opResume({ sessionId: sess.id, mode: 'continue' });
      }
      return;
    }

    case 'threads': {
      const r = await core.opThreads();
      respond(req, { threads: (r.threads || []).map((t) => ({ id: t.threadId, name: t.name })) });
      return;
    }

    case 'stackTrace': {
      if (!sess) throw new Error('no session');
      const { frames } = await core.buildFrames(sess);
      const stackFrames = frames.map((f) => ({
        id: f.frameId,
        name: f.func || ('0x' + Number(f.addr).toString(16)),
        ...(f.file ? { source: { path: f.file } } : {}),
        line: f.line == null ? 0 : f.line,
        column: 1,
      }));
      respond(req, { stackFrames, totalFrames: stackFrames.length });
      return;
    }

    case 'scopes': {
      const frameId = req.arguments && req.arguments.frameId != null ? Number(req.arguments.frameId) : 0;
      respond(req, {
        scopes: [{
          name: 'Locals',
          presentationHint: 'locals',
          variablesReference: frameId,
          expensive: false,
        }],
      });
      return;
    }

    case 'variables': {
      if (!sess) throw new Error('no session');
      const ref = Number(req.arguments && req.arguments.variablesReference);
      const r = await core.readVariables(sess, Number.isFinite(ref) ? ref : 0);
      const vars = (r.variables || []).map((v) => ({
        name: v.name,
        value: v.available ? String(v.value) : '<unavailable: ' + (v.reason || 'unknown') + '>',
        type: v.type,
        variablesReference: 0,
        ...(v.address != null ? { memoryReference: '0x' + Number(v.address).toString(16) } : {}),
      }));
      respond(req, { variables: vars });
      return;
    }

    case 'evaluate': {
      if (!sess) throw new Error('no session');
      const expression = req.arguments && req.arguments.expression;
      const frameId = req.arguments && req.arguments.frameId != null ? Number(req.arguments.frameId) : 0;
      try {
        const r = await core.evaluateExpression(sess, frameId, expression);
        respond(req, {
          result: String(r.value),
          type: r.type,
          variablesReference: 0,
          ...(r.address != null ? { memoryReference: '0x' + Number(r.address).toString(16) } : {}),
        });
      } catch (e) {
        respond(req, undefined, false, e.message || 'evaluate failed');
      }
      return;
    }

    case 'continue': {
      await core.opResume({ sessionId: sess.id, mode: 'continue' });
      respond(req, { allThreadsContinued: true });
      return;
    }

    case 'next': {
      await core.opResume({ sessionId: sess.id, mode: 'stepOver' });
      respond(req, {});
      return;
    }

    case 'stepIn': {
      await core.opResume({ sessionId: sess.id, mode: 'stepIn' });
      respond(req, {});
      return;
    }

    case 'stepOut': {
      await core.opResume({ sessionId: sess.id, mode: 'stepOut' });
      respond(req, {});
      return;
    }

    case 'pause': {
      await core.opPause({ sessionId: sess.id });
      respond(req, {});
      return;
    }

    case 'disconnect': {
      respond(req, {});
      await endSession();
      setTimeout(() => process.exit(0), 120);
      return;
    }

    case 'terminate': {
      respond(req, {});
      try { await core.opTerminate({ sessionId: sess && sess.id }); } catch {              }
      sendEvent('terminated', {});
      setTimeout(() => process.exit(0), 120);
      return;
    }

    default:
      respond(req, undefined, false, 'unsupported request: ' + req.command);
  }
}

let chain = Promise.resolve();
function handleRequest(msg) {
  chain = chain.then(async () => {
    try { await dispatch(msg); }
    catch (e) {
      if (msg && msg.type === 'request') respond(msg, undefined, false, String(e && e.message || e));
    }
  });
}

process.stdin.on('data', (chunk) => {
  inbuf = Buffer.concat([inbuf, chunk]);
  pump();
});
process.stdin.on('end', () => { setTimeout(() => process.exit(0), 50); });
process.stdin.resume();
