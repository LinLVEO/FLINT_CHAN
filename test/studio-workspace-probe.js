                                                                   
      
                                                  
                                                                
                                                                                                       
                                           
                                                                           
                                                            
                                                                
                                                  
                                                     
"use strict";
const fs = require("fs");
const path = require("path");

const BASE = process.env.STUDIO_BASE || "http://127.0.0.1:8900";
const LAB = path.resolve(__dirname, "..");                           
const STATE = process.env.STUDIO_STATE || path.join(LAB, "editor", "tmp", "workspace.json");

let pass = 0, fail = 0;
function ck(name, cond, extra) {
  if (cond) { pass++; console.log("  OK   " + name); }
  else { fail++; console.log("  FAIL " + name + (extra !== undefined ? "  → " + JSON.stringify(extra) : "")); }
}
async function jget(p) { const r = await fetch(BASE + p); return r.json(); }
async function jpost(p, obj) {
  const r = await fetch(BASE + p, {
    method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(obj),
  });
  return r.json();
}

(async () => {
  console.log("目标: " + BASE);

                    
  const h = await jget("/api/health");
  ck("health 含 workspace/v", h.ok === true && typeof h.workspace === "string" && h.v === 4, h);

                                       
  const reset = await jpost("/api/workspace", { path: LAB });
  ck("开工归零：切到项目根", reset.ok === true, reset);
  let ws = await jget("/api/workspace");
  ck("工作区 = 项目根", ws.ok === true && ws.workspace.toLowerCase() === LAB.toLowerCase(), ws);
  ck("返回 recent 数组", Array.isArray(ws.recent), ws.recent);

                     
  let d = await jget("/api/dirs");
  ck("列目录 ok", d.ok === true && d.path.toLowerCase() === LAB.toLowerCase(), d.error);
  const names = (d.dirs || []).map((x) => x.name);
  ck("列出 apps/boot/editor/lib/src/test", ["apps", "boot", "editor", "lib", "src", "test"].every((n) => names.includes(n)), names);
  ck("tmp 可见（用户反馈：能读的东西不许藏）", names.includes("tmp"), names);
  ck("仍跳过点名目录（无 .git/node_modules）", !names.includes(".git") && !names.includes("node_modules"), names);
  ck("给快捷入口（驱动器/项目根）", (d.roots || []).some((r) => r.path === LAB) && (d.roots || []).length >= 3, d.roots);
  ck("给上一级", d.parent && d.parent.toUpperCase().startsWith("E:"), d.parent);

                        
  d = await jget("/api/dirs?path=" + encodeURIComponent(LAB + "\\src"));
  ck("按绝对路径浏览 src", d.ok === true && d.path.toLowerCase() === (LAB + "\\src").toLowerCase(), d.error);
  d = await jget("/api/dirs?path=" + encodeURIComponent(LAB + "\\__nope__"));
  ck("不存在的目录：报错不抛异常", d.ok === false && !!d.error, d.error);

                                
  const fl = await jget("/api/files");
  ck("文件树 root = 工作区", fl.root && fl.root.toLowerCase() === LAB.toLowerCase(), fl.root);
  ck("默认只列 .fl", (fl.files || []).length > 100 && (fl.files || []).every((f) => f.rel.toLowerCase().endsWith(".fl")), (fl.files || []).length);
  const all = await jget("/api/files?all=1");
  ck("all=1 数量更多", all.all === true && (all.files || []).length > (fl.files || []).length, [ (fl.files || []).length, (all.files || []).length ]);
  ck("all=1 含 LICENSE", (all.files || []).some((f) => f.rel === "LICENSE"), null);
                                                           
  ck("文件树里能看到 tmp 下的 .fl", (fl.files || []).some((f) => f.rel.startsWith("tmp/") && f.rel.toLowerCase().endsWith(".fl")),
     (fl.files || []).filter((f) => f.rel.startsWith("tmp/")).slice(0, 3));

                                             
  const bin = await jget("/api/file?path=" + encodeURIComponent("tmp/cpu_bar.png"));
  ck("二进制文件被拒（提示清楚）", bin.ok === false && /二进制/.test(bin.error || ""), bin.error);
  const dir = await jget("/api/file?path=" + encodeURIComponent("src"));
  ck("传目录被拒", dir.ok === false && /文件夹/.test(dir.error || ""), dir.error);

                           
  const bad = await jget("/api/file?path=" + encodeURIComponent("../../LICENSE"));
  ck("仍拒绝路径穿越", bad.ok === false, bad);
  const badSave = await jpost("/api/save", { path: "../escape.fl", src: "int main(){return 0;}\n" });
  ck("保存也拒绝穿越", badSave.ok === false, badSave);

                          
  let set = await jpost("/api/workspace", { path: "test" });
  ck("切到 test（相对路径）", set.ok === true && set.workspace.toLowerCase() === (LAB + "\\test").toLowerCase(), set);
  const fl2 = await jget("/api/files");
  ck("文件树 rel 相对新工作区", (fl2.files || []).some((f) => f.rel === "samples/iolib1.fl"), (fl2.files || []).slice(0, 3));
  ck("旧工作区的文件不再出现", !(fl2.files || []).some((f) => f.rel === "apps/student/student.fl"), null);

                               
  const open2 = await jget("/api/file?path=" + encodeURIComponent("samples/iolib1.fl"));
  ck("能打开新工作区里的文件", open2.ok === true && (open2.src || "").length > 20, open2.error);
  const rel = "tmp/ws_probe.fl";
  const saved = await jpost("/api/save", { path: rel, src: "int main() { return 42; }\n" });
  ck("能在新工作区里保存", saved.ok === true && saved.saved === rel, saved);
  const back = await jget("/api/file?path=" + encodeURIComponent(rel));
  ck("读回一致", back.ok === true && back.src === "int main() { return 42; }\n", back.error);
  const comp = await jpost("/api/compile", { src: back.src, path: rel });
  ck("切工作区后编译仍可用（退出码 42）", comp.ok === true && comp.exitCode === 42, comp.error || comp.exitCode);
  try { fs.unlinkSync(path.join(LAB, "test", "tmp", "ws_probe.fl")); } catch {}

                        
  let badWs = await jpost("/api/workspace", { path: LAB + "\\__nope__" });
  ck("不存在的文件夹被拒", badWs.ok === false && /不存在/.test(badWs.error || ""), badWs.error);
  badWs = await jpost("/api/workspace", { path: LAB + "\\LICENSE" });                
  ck("指到文件被拒", badWs.ok === false && /不是文件夹/.test(badWs.error || ""), badWs.error);
  badWs = await jpost("/api/workspace", { path: "LICENSE" });                              
  ck("相对路径按当前工作区解析（test 里没它 → 不存在）", badWs.ok === false && /不存在/.test(badWs.error || ""), badWs.error);
  badWs = await jpost("/api/workspace", { path: "   " });
  ck("空路径被拒", badWs.ok === false, badWs.error);

                      
                                                            
  let state = null;
  try { state = JSON.parse(fs.readFileSync(STATE, "utf8")); } catch {         }
  ck("工作区已落盘", state && state.workspace && state.workspace.toLowerCase() === (LAB + "\\test").toLowerCase(), state);
  ck("recent 记下手动切过的目录", state && (state.recent || []).some((r) => r.toLowerCase() === (LAB + "\\test").toLowerCase()), state && state.recent);
  const libs = await jget("/api/libs");
  ck("库速查回退到项目 lib（test 里没有 lib\\）", libs.ok === true && libs.dir.toLowerCase() === (LAB + "\\lib").toLowerCase(), libs.dir);

                           
  set = await jpost("/api/workspace", { path: LAB });
  ck("切回项目根", set.ok === true && set.workspace.toLowerCase() === LAB.toLowerCase(), set);
  state = null;
  try { state = JSON.parse(fs.readFileSync(STATE, "utf8")); } catch {         }
  ck("切回后 recent 首位 = 项目根", state && (state.recent || [])[0] && state.recent[0].toLowerCase() === LAB.toLowerCase(), state && state.recent);

  console.log("----");
  console.log(`通过 ${pass} / 失败 ${fail}`);
  process.exit(fail > 0 ? 1 : 0);
})();
