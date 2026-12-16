                                                       
                                                                            
                                              
                                                  
"use strict";
const { spawn } = require("child_process");
const path = require("path");
const os = require("os");
const fs = require("fs");

const EDGE = "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe";
const STUDIO = process.env.STUDIO_URL || "http://127.0.0.1:8900/";
const ORIGIN = STUDIO.replace(/[?#].*$/, "").replace(/\/$/, "");
const PORT = Number(process.env.CDP_PORT || 9339);
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

let pass = 0, fail = 0;
const check = (name, ok, detail) => {
  if (ok) { pass++; console.log(`  ✅ ${name}`); }
  else { fail++; console.log(`  ❌ ${name}  ${detail === undefined ? "" : JSON.stringify(detail)}`); }
};

const SRC = `include "num_lib.fl"
int main() {
  int i = 0;
  int s = 0;
  while (i < 10) {
    s = s + i * i;
    i = i + 1;
  }
  print(["s = ", s, "\\n"]);
  return s;
}
`;

let idSeq = 0;
const pending = new Map();
let ws = null;
function attachSocket(socket) {
  socket.addEventListener("message", (e) => {
    const m = JSON.parse(e.data);
    if (m.id && pending.has(m.id)) {
      const { resolve, reject } = pending.get(m.id);
      pending.delete(m.id);
      m.error ? reject(new Error(JSON.stringify(m.error))) : resolve(m.result);
    }
  });
}
                                            
                                                     
function send(method, params) {
  return new Promise((resolve, reject) => {
    if (!ws || ws.readyState !== 1) { reject(new Error(`CDP 未连接(${method})`)); return; }
    const id = ++idSeq;
    const timer = setTimeout(() => {
      if (pending.has(id)) { pending.delete(id); reject(new Error(`CDP 超时(${method})`)); }
    }, 10000);
    pending.set(id, {
      resolve: (v) => { clearTimeout(timer); resolve(v); },
      reject: (e) => { clearTimeout(timer); reject(e); },
    });
    ws.send(JSON.stringify({ id, method, params: params || {} }));
  });
}
                                                
function launchEdge(udd) {
  return spawn(EDGE, ["--headless=new", `--remote-debugging-port=${PORT}`, `--user-data-dir=${udd}`,
    "--no-first-run", "--no-default-browser-check", "--disable-gpu", "--window-size=1440,900",
                                                                         
                                                        
                                           
    "--disable-sync", "--disable-extensions", "--disable-features=msEdgeSyncPromo", "--no-service-autorun",
    STUDIO], { stdio: "ignore" });
}
                                               
async function connectStudio() {
  let page = null;
  for (let i = 0; i < 60; i++) {
    await sleep(300);
    try {
      const list = await (await fetch(`http://127.0.0.1:${PORT}/json/list`)).json();
                                                   
                                                                       
                                        
      page = list.find((t) => t.type === "page" && t.webSocketDebuggerUrl
        && (t.url || "").startsWith(ORIGIN));
      if (page) break;
    } catch {         }
  }
  if (!page) throw new Error("连不上 Edge CDP");
  const sock = new WebSocket(page.webSocketDebuggerUrl);
  await new Promise((res, rej) => { sock.addEventListener("open", res); sock.addEventListener("error", rej); });
  attachSocket(sock);
  ws = sock;
  await send("Runtime.enable");
  await send("Page.enable");
}
                                                           
                                                     
                                                  
async function restartBrowser(child, udd) {
  try { ws.close(); } catch {             }
                                                            
  try {
    await Promise.race([
      send("Browser.close"),
      new Promise((r) => setTimeout(r, 3000)),
    ]);
  } catch {                    }
  for (let i = 0; i < 30; i++) {
    await sleep(200);
    if (child.exitCode !== null || child.killed) break;
  }
  if (child.exitCode === null) {
    try {
      await new Promise((res) => {
        const k = spawn("taskkill", ["/PID", String(child.pid), "/T", "/F"], { stdio: "ignore" });
        k.on("exit", res);
        setTimeout(res, 3000);
      });
    } catch {             }
    try { child.kill(); } catch {            }
  }
  await sleep(2500);                                             
  const c2 = launchEdge(udd);
  await connectStudio();
  return c2;
}

(async () => {
  const udd = fs.mkdtempSync(path.join(os.tmpdir(), "layoutprobe-"));
  let child = launchEdge(udd);
  try {
    await connectStudio();
  } catch (e) {
    console.log("❌ " + e.message);
    child.kill();
    process.exit(1);
  }
  const ev = async (expr) => {
    const r = await send("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true });
    if (r.exceptionDetails) throw new Error("JS 异常: " + JSON.stringify(r.exceptionDetails.exception));
    return r.result.value;
  };
  const key = async (k, code, vk, modifiers) => {
    const b = { key: k, code, windowsVirtualKeyCode: vk, nativeVirtualKeyCode: vk, modifiers: modifiers || 0 };
    await send("Input.dispatchKeyEvent", Object.assign({ type: "keyDown" }, b));
    await send("Input.dispatchKeyEvent", Object.assign({ type: "keyUp" }, b));
    await sleep(150);
  };
                                              
                                                                
  const dragSplitter = async (sel, toX) => {
    const box = await ev(`(() => { const r = document.querySelector("${sel}").getBoundingClientRect();
      return { x: Math.round(r.left + r.width / 2), y: Math.round(r.top + r.height / 2) }; })()`);
    await send("Input.dispatchMouseEvent", { type: "mouseMoved", x: box.x, y: box.y, button: "none" });
    await send("Input.dispatchMouseEvent", { type: "mousePressed", x: box.x, y: box.y, button: "left", clickCount: 1 });
    const steps = 10;
    for (let i = 1; i <= steps; i++) {
      const x = Math.round(box.x + (toX - box.x) * (i / steps));
      await send("Input.dispatchMouseEvent", { type: "mouseMoved", x, y: box.y, button: "left" });
      await sleep(20);
    }
    await send("Input.dispatchMouseEvent", { type: "mouseReleased", x: toX, y: box.y, button: "left", clickCount: 1 });
    await sleep(250);
  };
  const widths = () => ev(`(() => {
    const l = document.querySelector(".files-pane"), e = document.querySelector(".editor-pane"), r = document.querySelector(".result-pane");
    const vis = (el) => el.offsetParent !== null && el.getBoundingClientRect().width > 0;
    return { 左: Math.round(l.getBoundingClientRect().width), 中: Math.round(e.getBoundingClientRect().width),
             右: Math.round(r.getBoundingClientRect().width), 中可见: vis(e) };
  })()`);
  const disLines = () => ev(`(() => {
    const body = document.querySelector("#tabDis"), pre = document.querySelector("pre.dis");
    if (!pre) return null;
    const lh = parseFloat(getComputedStyle(pre).lineHeight);
    return { 可见行: Math.floor(body.clientHeight / lh), 内容宽: pre.scrollWidth, 容器宽: body.clientWidth,
             需横滚: pre.scrollWidth > body.clientWidth };
  })()`);

  console.log("=== 三栏布局探针（拖宽 / 收起 / 对照）===");
  console.log("目标: " + STUDIO);
  for (let i = 0; i < 50; i++) {
    if (await ev(`document.readyState === "complete" && !!document.querySelector("#splitR")`)) break;
    await sleep(200);
  }
  await ev(`(() => { const c = document.querySelector("#code"); c.value = ${JSON.stringify(SRC)};
    c.dispatchEvent(new Event("input")); return 1; })()`);
  await ev(`document.querySelector("#compileBtn").click()`);
  for (let i = 0; i < 80; i++) {
    if (await ev(`document.querySelectorAll("#tabHex tr").length > 0`)) break;
    await sleep(250);
  }
  await sleep(400);

                                 
  const w0 = await widths();
  check("三栏都在（左 240 / 右 380 默认）", w0.左 > 200 && w0.右 > 300 && w0.中 > 400, w0);

                                           
  await ev(`document.querySelector('.tab[data-tab="dis"]').click()`);
  await sleep(250);
  const dBefore = await disLines();
  await dragSplitter("#splitR", 480);                                    
  const w1 = await widths();
  check("拖动分隔条能把右栏拉宽", w1.右 > w0.右 + 150, { 前: w0.右, 后: w1.右 });
  check("拉宽时编辑器还在（能对照看代码）", w1.中 > 300 && w1.中可见 === true, w1);
  const dAfter = await disLines();
                                               
  check("右栏变宽后容器也变宽（一行能放下的内容更多）", dAfter.容器宽 > dBefore.容器宽, { 前: dBefore.容器宽, 后: dAfter.容器宽 });
  check("右栏变宽后反汇编不用横向滚", dAfter.需横滚 === false, dAfter);
  check("对照场景：右栏宽 + 编辑器宽同时成立", dAfter.容器宽 > 500 && w1.中 > 300, { 右栏: dAfter.容器宽, 编辑器: w1.中 });

                                        
  await dragSplitter("#splitR", 20);
  const w2 = await widths();
  check("拖到头也不会把编辑器挤没（≥300px）", w2.中 >= 300, w2);
  check("右栏有上限（≤ 视口 - 编辑器下限）", w2.右 <= 1416 - 300, w2);
  await dragSplitter("#splitR", 900 - 380);                         

                                   
  await ev(`document.querySelector("#toggleRight").click()`);
  await sleep(250);
  const w3 = await widths();
  check("点 ◨ 能收起结果栏", (await ev(`document.body.classList.contains("hide-right")`)) === true && w3.右 === 0, w3);
  check("收起右栏后编辑器变宽", w3.中 > w1.中, { 收前: w1.中, 收后: w3.中 });
  await ev(`document.querySelector("#toggleRight").click()`);
  await sleep(250);
  check("再点一次展开结果栏", (await widths()).右 > 300);

  await ev(`document.querySelector("#toggleLeft").click()`);
  await sleep(250);
  const w4 = await widths();
  check("点 ◧ 能收起文件栏", (await ev(`document.body.classList.contains("hide-left")`)) === true && w4.左 === 0, w4);
  await ev(`document.querySelector("#toggleLeft").click()`);
  await sleep(250);
  check("再点一次展开文件栏", (await widths()).左 > 200);

                                
  const before = (await widths()).右;
  await key("b", "KeyB", 66, 2 | 1);                                      
  const afterHot = (await widths()).右;
  check("Ctrl+Alt+B 收起结果栏", afterHot === 0 && before > 0, { 前: before, 后: afterHot });
  await key("b", "KeyB", 66, 2 | 1);
  await key("b", "KeyB", 66, 2);                                      
  check("Ctrl+B 收起文件栏", (await ev(`document.body.classList.contains("hide-left")`)) === true);
  await key("b", "KeyB", 66, 2);

                                       
  await dragSplitter("#splitR", 700 - 380);
  const wBeforeReload = await widths();
  const saved = await ev(`localStorage.getItem("studio.layout")`);
  check("宽度已写进 localStorage", !!saved && /wRight/.test(saved), saved);
                                                  
                                            
                                                        
  child = await restartBrowser(child, udd);
  let backOk = false;
  for (let i = 0; i < 40; i++) {
    try { if (await ev(`document.readyState === "complete" && !!document.querySelector("#splitR")`)) { backOk = true; break; } }
    catch {                  }
    await sleep(250);
  }
  check("重启后页面确实起来了（有上限，不空等）", backOk);
  const wAfterReload = await widths();
  const savedAfter = await ev(`localStorage.getItem("studio.layout")`);
  let lay = null;
  try { lay = JSON.parse(savedAfter); } catch {                  }
  check("重启后宽度还是拉宽后的样子", backOk && Math.abs(wAfterReload.右 - wBeforeReload.右) <= 6, { 前: wBeforeReload.右, 后: wAfterReload.右 });
  check("layout 四件套齐全（没有只存一半）", !!lay && lay.wLeft !== undefined && lay.wRight !== undefined
    && lay.hideLeft !== undefined && lay.hideRight !== undefined, lay);
  check("两栏都没被上次的收起状态卡住", wAfterReload.左 > 200 && wAfterReload.右 > 200, wAfterReload);

                                       
  await ev(`document.querySelector("#splitL").dispatchEvent(new MouseEvent("dblclick", { bubbles: true }))`);
  await sleep(250);
  check("双击分隔条也能收起", (await ev(`document.body.classList.contains("hide-left")`)) === true);
  await ev(`document.querySelector("#toggleLeft").click()`);
  await sleep(200);

  console.log("----");
  console.log(`通过 ${pass} / 失败 ${fail}`);
  try { ws.close(); } catch {}
  child.kill();
  process.exit(fail > 0 ? 1 : 0);
})().catch((e) => { console.log("探针异常: " + e.message); process.exit(1); });
