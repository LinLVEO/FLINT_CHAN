                                                    
                                             
                                                  

"use strict";

const { execFileSync } = require("child_process");
const fs = require("fs");
const path = require("path");

const FLINT = path.join(__dirname, "..", "hlc.exe");
const SAMPLES = path.join(__dirname, "samples");
const TMP = path.join(__dirname, "tmp");

let pass = 0, fail = 0;
const results = [];

function check(name, cond, extra = "") {
  if (cond) { pass++; results.push(`  ✅ ${name}`); }
  else { fail++; results.push(`  ❌ ${name} ${extra}`); }
}

function run(args) {
  try {
    return { ok: true, out: execFileSync(FLINT, args, { encoding: "utf8", timeout: 15000, windowsHide: true }) };
  } catch (e) {
    return { ok: false, code: e.status, stderr: (e.stderr || "").toString(), stdout: (e.stdout || "").toString() };
  }
}

                                                        
function runIn(cwd, args) {
  try {
    return { ok: true, out: execFileSync(FLINT, args, { cwd, encoding: "utf8", timeout: 15000, windowsHide: true }) };
  } catch (e) {
    return { ok: false, code: e.status, stderr: (e.stderr || "").toString(), stdout: (e.stdout || "").toString() };
  }
}

                                               
                                                                      
                                             
                                                            
const RUN_TIMEOUT = 15000;
const TIMEOUT_SENTINEL = "<超时/被杀>";
const _runExeTimed = function (exe, timeoutMs, captureOut) {
  try {
    const out = execFileSync(exe, [], captureOut ? { encoding: "utf8", timeout: timeoutMs, windowsHide: true } : { timeout: timeoutMs, windowsHide: true });
    return { code: 0, out: captureOut ? out : undefined };
  } catch (e) {
    const out = captureOut ? (e.stdout || "").toString() : undefined;
    if (e.status === null || e.status === undefined || e.signal)
      return { code: TIMEOUT_SENTINEL, out: out };
                                                  
    let code = e.status;
    if (code > 0x7fffffff) code -= 0x100000000;
    return { code: code, out: out };
  }
};

function runExe(exe) {
  return _runExeTimed(exe, RUN_TIMEOUT, false).code;
}

                                                  
function runExeOut(exe) {
  const r = _runExeTimed(exe, RUN_TIMEOUT, true);
  return { code: r.code, out: r.out };
}

                                                                
                                        
function runExeArgsOut(exe, args) {
  try {
    const out = execFileSync(exe, args, { encoding: "utf8", timeout: RUN_TIMEOUT, windowsHide: true });
    return { code: 0, out: out };
  } catch (e) {
    const out = (e.stdout || "").toString();
    if (e.status === null || e.status === undefined || e.signal)
      return { code: TIMEOUT_SENTINEL, out: out };
    let code = e.status;
    if (code > 0x7fffffff) code -= 0x100000000;
    return { code: code, out: out };
  }
}

                                
{
  const r = run(["-t", path.join(SAMPLES, "sample1.fl")]);
  check("tokenizer: sample1 正常", r.ok && r.out.includes("EOF"));
  check("tokenizer: sample1 含 NUM 42", r.ok && r.out.includes("NUM    42"));
}

                            
            
const compileCases = [
  ["smoke1.fl", 42],                  
  ["arith1.fl", 7],               
  ["arith2.fl", 9],                 
  ["arith3.fl", -3],              
  ["arith4.fl", -1],              
  ["edge1.fl", 10],                        
  ["edge2.fl", -16],                   
  ["edge3.fl", 16],                      
  ["edge4.fl", 6],                       
  ["edge5.fl", 83810205],                      
                     
  ["var1.fl", 12],                                
  ["var2.fl", 20],                      
  ["var3.fl", 13],                   
  ["var4.fl", 7],                          
  ["var5.fl", 50],               
                   
  ["ctrl1.fl", 1],                         
  ["ctrl2.fl", 2],                         
  ["ctrl3.fl", 55],                     
  ["ctrl4.fl", 5050],                  
  ["ctrl5.fl", 285],                     
  ["ctrl6.fl", 5],                   
  ["ctrl7.fl", 1],                
  ["ctrl8.fl", 1],                  
  ["ctrl9.fl", 7],                    
  ["ctrl10.fl", 1],                     
                                      
  ["decl1.fl", 6],                                
  ["fordecl1.fl", 670],                           
  ["scopedecl1.fl", 1],              
  ["multi_init.fl", 6],                     
                       
  ["inc1.fl", 5],                         
  ["inc2.fl", 6],                         
  ["inc3.fl", 8],                  
  ["inc4.fl", 3],                  
  ["inc5.fl", 55],                  
  ["inc6.fl", 12],                              
                      
  ["comp1.fl", 55],                     
  ["comp2.fl", 1],                  
  ["comp3.fl", 8],                             
  ["comp4.fl", 9],                          
  ["comp5.fl", -3],                   
                    
  ["fn1.fl", 5],                          
  ["fn2.fl", 5],                             
  ["fn3.fl", 120],                       
  ["fn4.fl", 10],                                       
  ["fn5.fl", 42],                                   
  ["fn6.fl", 9],                                   
  ["fn7.fl", 55],                        
  ["fn8.fl", 33],                            
  ["fn9.fl", 10],                           
                         
  ["ref1.fl", 7],                                 
  ["ref2.fl", 42],                       
  ["swap.fl", 83],                                       
  ["ref3.fl", 8],                           
  ["ref4.fl", 42],                        
  ["voidfn.fl", 20],                                     
  ["ref5.fl", 24],                            
                       
  ["ptr1.fl", 42],                                 
  ["ptr2.fl", 99],                             
  ["arr1.fl", 30],                                  
  ["arr2.fl", 10],                                       
  ["arr3.fl", 21],                                 
  ["arr4.fl", 30],                                         
                     
  ["st1.fl", 34],                        
  ["st2.fl", 80],                                        
  ["st3.fl", 42],                             
  ["st4.fl", 24],                                  
  ["st5.fl", 5000],                             
  ["st6.fl", 1118],                         
  ["st7.fl", 5],                       
                     
  ["bit1.fl", 12],                     
  ["bit2.fl", 61],                     
  ["bit3.fl", 49],                      
  ["bit4.fl", 1024],                   
  ["bit5.fl", -16],                           
  ["bit6.fl", -262],                                   
  ["bit7.fl", 3],                                
  ["bit8.fl", 8],                                
  ["bit9.fl", 2],                                
  ["bit10.fl", 30],                                   
  ["bit11.fl", 6],                       
  ["bit12.fl", 4],                          
  ["bit13.fl", 14],                           
  ["bit14.fl", 49],                            
  ["bit15.fl", 2],                                  
  ["bit16.fl", 14],                               
                           
  ["str1.fl", 3],                                    
  ["str2.fl", 52],                         
  ["str3.fl", 4],                                      
  ["str4.fl", 261],                                
  ["str5.fl", 2],                                        
  ["str6.fl", 12],                                                      
                                       
  ["api2.fl", 1],                                                       
                                            
  ["api3.fl", 0],                                                           
                                                   
  ["s1_probe.fl", 0],                                                   
  ["s1b_probe.fl", 0],                                            
                                                     
  ["s2_probe.fl", 0],                                                    
  ["s2b_probe.fl", 0],                                           
  ["s3_frame.fl", 0],                                          
                                                                
  ["s2c_probe.fl", 0],                                          
                       
  ["str7.fl", 65],                                               
                                      
  ["ptr64a.fl", 0],                                                             
  ["ptr64b.fl", 0],                                          
                              
  ["new1.fl", 0],                                                        
  ["new2.fl", 77],                                           
  ["new3.fl", 0],                                                    
  ["new4.fl", 0],                                          
                          
  ["sh1.fl", 0],                                             
  ["sh2.fl", 0],                                               
  ["sh3.fl", 66],                                    
                                                          
  ["fa_probe.fl", 0],                                             
  ["wndproc_probe.fl", 42],                                                                     
                                      
  ["ui1.fl", 7],                                                                        
  ["ui2.fl", 7],                                                                
                                                                    
  ["align_probe.fl", 0],                                                    
                                                            
  ["align2_probe.fl", 0],                                                    
                                                                      
  ["char1.fl", 131],                                        
  ["char2.fl", 200],                                   
  ["char3.fl", 255],                                          
  ["char4.fl", 300],                                     
  ["char5.fl", 86],                                                         
  ["char6.fl", 237],                                             
  ["char7.fl", 8866],                                          
  ["char8.fl", 200],                                          
  ["char9.fl", 42],                                            
  ["char10.fl", 15],                                              
                                                           
  ["char_itotest.fl", 0],                                                          
  ["ui_text.fl", 7],                                                                 
  ["ui_seg.fl", 7],                                                                
                                                      
  ["rtptr1.fl", 42],                                        
  ["rtptr2.fl", 138],                                         
  ["rtptr3.fl", 5],                                           
  ["rtptr4.fl", 5],                                    
  ["rtptr5.fl", 7],                                                               
                                          
  ["audit1.fl", 0],                                                           
                           
  ["audit2.fl", 0],                                                                 
                           
  ["audit3.fl", 0],                                                            
                           
  ["audit4.fl", 0],                                                                                
                           
  ["audit5.fl", 0],                                                                 
                           
  ["audit7.fl", 0],                                                           
                           
  ["audit8.fl", 0],                                                       
                           
  ["audit9.fl", 0],                                                      
                                                              
                                                             
  ["console1.fl", 0, "start\nv=42\n-7|0\ndone\n2147483647\n"],                                  
  ["print1.fl", 0, "i=3 c=A done\n123|-7|0\nno-nl42|end\nsum=15\nhello world\n"],                              
                                                                
  ["stack1.fl", 42, "big frame ok\n"],                                        
  ["stack2.fl", 42, "huge frame ok\n"],                                
                                                 
  ["sfield1.fl", 63],                                                            
                                                              
  ["sarr1.fl", 59],                                                      
  ["sarr3.fl", 15],                                                       
                                                               
  ["strlib1.fl", 42],                                                                  
  ["numlib1.fl", 42],                                                                
  ["memlib1.fl", 42],                                      
  ["chrlib1.fl", 42],                                            
                                 
  ["nsname1.fl", 42],                                         
                                         
  ["fmtlib1.fl", 42],                                                       
  ["mathlib1.fl", 42],                                     
                                               
  ["incdup_main.fl", 42],                                 
  ["incdup_main2.fl", 42],                                         
                                                
  ["libpath1.fl", 42],                                                           
                                                      
  ["io_api_main.fl", 42],
                                       
  ["iolib1.fl", 42],                                                            
  ["iolib2.fl", 42],                                                                    
                                                                          
  ["pow1.fl", 4095],                                                                                                            
                                                            
  ["dblcmp1.fl", 65536],                                                          
  ["dblprint1.fl", 15, "basic: 1.500000 -2.250000 0.000000\nround: 1.000000 0.666667\n"
    + "big: 123456.789000 neg: -0.500000\ncall: 2.500000 expr: 3.500000 end\n"
    + "guard: <dbl-out-of-range>|<dbl-nan>\nr=15\n"],                              
                                                             
  ["dblcompound1.fl", 511, "d=4.000000 a=3.000000,3.000000,3.750000 half=1.875000 r=511\n"],
  ["dblfield1.fl", 511, "p=(5.000000,7.500000) c=A tag=7 r=511\n"],
                                                                     
                                                                      
                                                                    
  ["dblptr1.fl", 131071],
                                                                   
                                                          
                                                    
  ["global1.fl", 255],                                                 
                                                               
  ["global2.fl", 255],                                                          
                                                                               
];

                                          
                                                                      
                                                              
                                                       
                                                         
compileCases.push(
  ["fnptr1.fl", 65535],
);

                                           
                                                                    
                                                       
                                                         
                                                                      
                                                                
compileCases.push(
  ["tern1.fl", 255],                                          
                                                                              
  ["sw1.fl", 255],                                                
                                                                            
                                                             
);

                                                                             
                                        
                                                                             
                                                                                  
                                     
                                                                          
                                                                     
compileCases.push(
  ["apiarg16.fl", 42, "1 2 3 4 5 6 7 8 9 10 11 12 13 14 15\r\n"],
  ["apifont1.fl", 127],
);

                                              
                                                                  
                                                         
                           
                      
                                                                      
                                                                    
                                                          
                                                
compileCases.push(
  ["apimod1.fl", 42, "apimod ok 7\r\n"],                       
);

                                                                      
                                                                  
                                                           
                                                        
                                         
compileCases.push(
  ["vec1.fl", 1023],
);

                                                        
                                                 
compileCases.push(
  ["vec_big.fl", 42],
);

                                                             
                                                        
                                            
                                                             
                                                            
                                                                      
                   
compileCases.push(
  ["ui_widgets.fl", 131071],
);

                                                       
                                                             
                                                       
                                                      
                                                         
                                                                  
compileCases.push(
  ["flgui1.fl", 42],
);

                                                            
                                                               
                                                             
                                                         
                                            
compileCases.push(
  ["flgui2.fl", 42],
);

                                    
                                                               
                                                   
compileCases.push(
  ["flgui3.fl", 42],
);

                                   
                                                       
                                                                    
compileCases.push(
  ["cast1.fl", 42],
);

                                                  
                                                                
                                                                             
                                                              
                                                            
compileCases.push(
  ["uint1.fl", 42],
  ["uintprint.fl", 0,
   "A4294967295B18446744073709551615C44D\n[4294967295|18446744073709551615|44]\n"],
);

                         
                                                            
                                                           
                                                  
compileCases.push(
  ["try1.fl", 42, "ok=0 bad=-7\n"],
);

fs.mkdirSync(TMP, { recursive: true });
for (const [sample, expect, expectOut] of compileCases) {
  const src = path.join(SAMPLES, sample);
  const exe = path.join(TMP, sample.replace(/\.fl$/, ".exe"));
  const r = run(["-o", exe, src]);
  const label = `${sample} → ${expect}`;
  if (!r.ok) {
    check(`compile ${label}`, false, r.stderr.trim().slice(0, 120));
    continue;
  }
  check(`compile ${label}`, fs.existsSync(exe) && fs.statSync(exe).size > 0);
  if (!fs.existsSync(exe)) continue;

                 
  const head = fs.readFileSync(exe).slice(0, 2);
  check(`pe ${label} 是 MZ 头`, head[0] === 0x4D && head[1] === 0x5A);

                                    
  const res = runExeOut(exe);
  const got = res.code;
  check(`run ${label} 退出码`, got === expect, `实际 ${got}`);
  if (expectOut !== undefined) {
    check(`out ${label} stdout`, res.out === expectOut, `实际 ${JSON.stringify(res.out)}`);
  }
}

                                                                  
                                                             
                                                         
{
  const SRC = path.join(__dirname, "..", "apps", "jsonq", "jsonq.fl");
  const exe = path.join(TMP, "jsonq.exe");
  const build = run(["-o", exe, SRC]);
  check("jsonq: 编译", build.ok && fs.existsSync(exe),
    build.ok ? "" : (build.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const SAMPLE = path.join(SAMPLES, "json1.json");
    const doc = JSON.parse(fs.readFileSync(SAMPLE, "utf8"));
                                                                                           
    const show = (s) => String(s).replace(/[\x00-\x1f\x7f]/g,
      (c) => "\\x" + c.charCodeAt(0).toString(16).padStart(2, "0"));
    const cases = [
      [".cpu.temp", 0, show(doc.cpu.temp)],
      [".cpu.load", 0, show(doc.cpu.load)],
      [".items[0].name", 0, show(doc.items[0].name)],
      [".items[1].name", 0, show(doc.items[1].name)],
      [".items[1].n", 0, show(doc.items[1].n)],
      [".esc", 0, show(doc.esc)],
      [".flag", 0, show(doc.flag)],
      [".nil", 0, show(doc.nil)],
      [".no.such", 1, ""],
      [".items[9]", 1, ""],
      [".cpu.temp.deeper", 1, ""],
    ];
    for (const [p, wantCode, wantOut] of cases) {
      const r = runExeArgsOut(exe, [SAMPLE, p]);
      check(`jsonq ${p} 退出码`, r.code === wantCode, `实际 ${r.code}`);
      const want = wantOut === "" ? "" : wantOut + "\n";
      check(`jsonq ${p} stdout`, r.out === want, `实际 ${JSON.stringify(r.out)}`);
    }
    const bad = runExeArgsOut(exe, [path.join(SAMPLES, "jsonbad.json"), ".a"]);
    check("jsonq 坏 JSON 退出码", bad.code === 2, `实际 ${bad.code}`);
    check("jsonq 坏 JSON 报位置", /^\d+:\d+ /.test(bad.out), `实际 ${JSON.stringify(bad.out)}`);
    const noarg = runExeArgsOut(exe, []);
    check("jsonq 缺参数 退出码", noarg.code === 2, `实际 ${noarg.code}`);
  }
}

                                                         
                                                      
                                                               
                                                             
                                                      
{
  const src = path.join(__dirname, "facts", "f055_str_into.fl");
  const exe = path.join(TMP, "f055_str_into.exe");
  const r = run(["-o", exe, src]);
  check("str_into 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("str_into 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                         
                                                     
                                                           
                                                       
{
  const src = path.join(__dirname, "facts", "f070_gfx_dib.fl");
  const exe = path.join(TMP, "f070_gfx_dib.exe");
  const r = run(["-o", exe, src]);
  check("gfx 像素层探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("gfx 像素层探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                         
                                                         
                                                   
                                                     
{
  const src = path.join(__dirname, "facts", "f071_grid_scroll.fl");
  const exe = path.join(TMP, "f071_grid_scroll.exe");
  const r = run(["-o", exe, src]);
  check("grid 滚屏探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("grid 滚屏探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                         
                                                       
                                                                        
{
  const src = path.join(__dirname, "facts", "f072_grid_load.fl");
  const exe = path.join(TMP, "f072_grid_load.exe");
  const r = run(["-o", exe, src]);
  check("grid 地图文件探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("grid 地图文件探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                             
                                                    
                                   
{
  const src = path.join(__dirname, "facts", "f073_sprite.fl");
  const exe = path.join(TMP, "f073_sprite.exe");
  const r = run(["-o", exe, src]);
  check("sprite 精灵探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("sprite 精灵探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                 
                                                   
                                                                    
{
  const src = path.join(__dirname, "facts", "f074_actor.fl");
  const exe = path.join(TMP, "f074_actor.exe");
  const r = run(["-o", exe, src]);
  check("actor 状态机探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("actor 状态机探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                            
                                                  
                                                                 
{
  const src = path.join(__dirname, "facts", "f075_phys.fl");
  const exe = path.join(TMP, "f075_phys.exe");
  const r = run(["-o", exe, src]);
  check("phys 物理探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("phys 物理探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                       
                                                  
                                                             
{
  const src = path.join(__dirname, "facts", "f076_body.fl");
  const exe = path.join(TMP, "f076_body.exe");
  const r = run(["-o", exe, src]);
  check("body 刚体探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("body 刚体探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                         
                                                       
                                                                 
{
  const src = path.join(__dirname, "facts", "f077_body_edge.fl");
  const exe = path.join(TMP, "f077_body_edge.exe");
  const r = run(["-o", exe, src]);
  check("body 贴边跳跃探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("body 贴边跳跃探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                              
                                                   
                                                                                  
{
  const src = path.join(__dirname, "facts", "f078_hitfx.fl");
  const exe = path.join(TMP, "f078_hitfx.exe");
  const r = run(["-o", exe, src]);
  check("hitfx 打击感探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("hitfx 打击感探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                              
                                                    
                                                       
{
  const src = path.join(__dirname, "facts", "f079_attack.fl");
  const exe = path.join(TMP, "f079_attack.exe");
  const r = run(["-o", exe, src]);
  check("attack 攻击连击探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("attack 攻击连击探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                            
                                                  
                                                            
{
  const src = path.join(__dirname, "facts", "f080_pool.fl");
  const exe = path.join(TMP, "f080_pool.exe");
  const r = run(["-o", exe, src]);
  check("pool 对象池探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("pool 对象池探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                     
                                                   
                                               
{
  const src = path.join(__dirname, "facts", "f081_enemy.fl");
  const exe = path.join(TMP, "f081_enemy.exe");
  const r = run(["-o", exe, src]);
  check("enemy AI 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("enemy AI 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                               
                                                  
                                                      
{
  const src = path.join(__dirname, "facts", "f082_save.fl");
  const exe = path.join(TMP, "f082_save.exe");
  const r = run(["-o", exe, src]);
  check("save 存档探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("save 存档探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                          
                                                    
                                                             
{
  const src = path.join(__dirname, "facts", "f083_oneway.fl");
  const exe = path.join(TMP, "f083_oneway.exe");
  const r = run(["-o", exe, src]);
  check("oneway 单向平台探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("oneway 单向平台探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                        
                                                   
                                                           
                                  
{
  const src = path.join(__dirname, "facts", "f084_audio.fl");
  const exe = path.join(TMP, "f084_audio.exe");
  const r = run(["-o", exe, src]);
  check("audio 音频探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("audio 音频探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                  
                                                          
                                         
{
  const src = path.join(__dirname, "facts", "f085_enemy_sprite.fl");
  const exe = path.join(TMP, "f085_enemy_sprite.exe");
  const r = run(["-o", exe, src]);
  check("enemy_sprite 敌人图探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("enemy_sprite 敌人图探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                 
                                                   
                                                           
{
  const src = path.join(__dirname, "facts", "f086_flash.fl");
  const exe = path.join(TMP, "f086_flash.exe");
  const r = run(["-o", exe, src]);
  check("flash 闪白探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("flash 闪白探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                     
                                                 
                                                           
{
  const src = path.join(__dirname, "facts", "f087_bgm.fl");
  const exe = path.join(TMP, "f087_bgm.exe");
  const r = run(["-o", exe, src]);
  check("bgm 循环探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("bgm 循环探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                  
                                                        
                                                            
{
  const src = path.join(__dirname, "facts", "f088_enemy_pool.fl");
  const exe = path.join(TMP, "f088_enemy_pool.exe");
  const r = run(["-o", exe, src]);
  check("enemy_pool 敌人池探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("enemy_pool 敌人池探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                       
                                                          
                                                               
{
  const src = path.join(__dirname, "facts", "f089_sprite_scale.fl");
  const exe = path.join(TMP, "f089_sprite_scale.exe");
  const r = run(["-o", exe, src]);
  check("sprite_scale 放大探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("sprite_scale 放大探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                             
                                                          
                                                         
{
  const src = path.join(__dirname, "facts", "f090_clear_stride.fl");
  const exe = path.join(TMP, "f090_clear_stride.exe");
  const r = run(["-o", exe, src]);
  check("clear_stride 残影探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("clear_stride 残影探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                
                                                
                                                    
{
  const src = path.join(__dirname, "facts", "f091_fx.fl");
  const exe = path.join(TMP, "f091_fx.exe");
  const r = run(["-o", exe, src]);
  check("fx 特效探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("fx 特效探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                     
                                                      
                                                        
{
  const src = path.join(__dirname, "facts", "f092_walk_off.fl");
  const exe = path.join(TMP, "f092_walk_off.exe");
  const r = run(["-o", exe, src]);
  check("walk_off 走落探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("walk_off 走落探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                            
                                                       
                                                       
{
  const src = path.join(__dirname, "facts", "f093_slash_arc.fl");
  const exe = path.join(TMP, "f093_slash_arc.exe");
  const r = run(["-o", exe, src]);
  check("slash_arc 刀光探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("slash_arc 刀光探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                   
                                                       
                                      
{
  const src = path.join(__dirname, "facts", "f094_slash_sdf.fl");
  const exe = path.join(TMP, "f094_slash_sdf.exe");
  const r = run(["-o", exe, src]);
  check("slash_sdf 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("slash_sdf 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                
                                                    
                                                                        
{
  const src = path.join(__dirname, "facts", "f095_s3_arc.fl");
  const exe = path.join(TMP, "f095_s3_arc.exe");
  const r = run(["-o", exe, src]);
  check("s3_arc 3D 刀光探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("s3_arc 3D 刀光探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                     
                                                     
                                                                  
{
  const src = path.join(__dirname, "facts", "f096_slashfx.fl");
  const exe = path.join(TMP, "f096_slashfx.exe");
  const r = run(["-o", exe, src]);
  check("slashfx 特效池探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("slashfx 特效池探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                           
                                                     
                                                        
{
  const src = path.join(__dirname, "facts", "f097_hitstun.fl");
  const exe = path.join(TMP, "f097_hitstun.exe");
  const r = run(["-o", exe, src]);
  check("受击反应探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("受击反应探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                              
                                                  
                                                   
                                                           
{
  const src = path.join(__dirname, "facts", "f098_enum.fl");
  const exe = path.join(TMP, "f098_enum.exe");
  const r = run(["-o", exe, src]);
  check("enum 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("enum 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                        
                                                   
                                                              
                                                   
                                             
{
  const src = path.join(__dirname, "facts", "f099_2darr.fl");
  const exe = path.join(TMP, "f099_2darr.exe");
  const r = run(["-o", exe, src]);
  check("二维数组探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("二维数组探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                      
                                                      
                                            
{
  const cases = [
    ["d2_bad_char.fl", "int main() { char c[4][5]; return 0; }\n",
      /二维数组暂只支持 int/, "char 二维 → 编译期硬错（只开 int）"],
    ["d2_bad_3d.fl", "int main() { int t[2][3][4]; return 0; }\n",
      /三维数组暂不支持/, "三维 → 编译期硬错"],
    ["d2_bad_colvar.fl", "int main() { int n = 5; int m[4][n]; return 0; }\n",
      /列数须为数字常量/, "变量列数 → 编译期硬错（帧槽必须在编译期算死）"],
    ["d2_bad_onesub.fl", "int main() { int m[4][5]; m[2] = 9; return 0; }\n",
      /需要两个下标/, "只写一维下标 → 编译期硬错（不静默读错行）"],
    ["d2_bad_global.fl", "int g[4][5];\nint main() { return 0; }\n",
      /全局二维数组暂不支持/, "全局二维 → 编译期硬错（只开局部）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const rr = run([path.join(TMP, name)]);
    check(`二维数组负例：${label}`, !rr.ok && re.test(rr.stderr || ""),
      (rr.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
  }
                                                  
  const d2o = path.join(TMP, "d2_strict_oob.fl");
  fs.writeFileSync(d2o, "int main() { int m[4][5]; m[1][20] = 1; return m[1][0]; }\n");
  const rd1 = run(["-strict", "-o", path.join(TMP, "d2_strict_oob.exe"), d2o]);
  check("二维数组负例：-strict 常量列下标越界被拦（E-STRICT-BOUNDS）",
    !rd1.ok && /E-STRICT-BOUNDS/.test(rd1.stderr || ""), (rd1.stderr || "").trim().slice(0, 160));
  const rd0 = run(["-o", path.join(TMP, "d2_strict_ok.exe"), d2o]);
  check("二维数组负例：不带 -strict 时同一文件照常编译（「默认静默」的定义）", rd0.ok,
    (rd0.stderr || "").trim().slice(0, 160));
}

                                                                
                                                           
                                                                   
                                                                         
                                                                                 
{
  const src = path.join(__dirname, "facts", "f100_nested_struct.fl");
  const exe = path.join(TMP, "f100_nested_struct.exe");
  const r = run(["-o", exe, src]);
  check("嵌套 struct 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("嵌套 struct 探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                                      
                                                            
                        
                                                                   
                                                                         
                                                        
{
  const cases = [
    ["ns_bad_undef.fl", "struct A { struct B b; }\nint main() { struct A a; a.b.x = 1; return 0; }\n",
      /未定义的结构体类型 'B'/, "内层未定义 → 编译期硬错"],
    ["ns_bad_self.fl", "struct A { int v; struct A a; }\nint main() { return 0; }\n",
      /不能把自身作为值字段/, "自嵌套值字段 → 编译期硬错（指针形态仍合法）"],
    ["ns_bad_arr2d.fl", "struct B { int x; }\nstruct A { struct B b[2][3]; }\nint main() { return 0; }\n",
      /只支持一维/, "二维 struct 数组字段 → 编译期硬错（一维 es[N] 已开放）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const rr = run([path.join(TMP, name)]);
    check(`嵌套 struct 负例：${label}`, !rr.ok && re.test(rr.stderr || ""),
      (rr.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
  }
}

                                                                     
                                                        
                                                                
                                
                                                      
{
  const src = path.join(__dirname, "facts", "f101_array_init.fl");
  const exe = path.join(TMP, "f101_array_init.exe");
  const r = run(["-o", exe, src]);
  check("数组整体初始化探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("数组整体初始化探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                           
                                                           
                                                     
                                                   
                                                 
{
  const src = path.join(__dirname, "facts", "f102_funcptr_array.fl");
  const exe = path.join(TMP, "f102_funcptr_array.exe");
  const r = run(["-o", exe, src]);
  check("函数指针数组探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("函数指针数组探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                                                    
                                                           
                                                       
                                                    
                                                              
                                    
                                                   
{
  const src = path.join(__dirname, "facts", "f145_globalfuncptr.fl");
  const exe = path.join(TMP, "f145_globalfuncptr.exe");
  const r = run(["-o", exe, src]);
  check("全局函数指针探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 160));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("全局函数指针探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                                      
                                                       
                                                                           
                                           
                                                    
                                                          
{
  const src = path.join(__dirname, "facts", "f146_lay_stack.fl");
  const exe = path.join(TMP, "f146_lay_stack.exe");
  const r = run(["-o", exe, src]);
  check("布局栈探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 160));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("布局栈探针：深嵌套 + 超限配对 + 复位全过", res.code === 42, "实际 " + res.code + " " + (res.stdout || "").trim().slice(0, 120));
  }
}

                                             
                                                 
                                                                     
                                          
{
  const src = path.join(__dirname, "facts", "f103_hud.fl");
  const exe = path.join(TMP, "f103_hud.exe");
  const r = run(["-o", exe, src]);
  check("HUD 文字探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("HUD 文字探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                 
                                                    
                                                         
                             
{
  const src = path.join(__dirname, "facts", "f104_camera.fl");
  const exe = path.join(TMP, "f104_camera.exe");
  const r = run(["-o", exe, src]);
  check("相机探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("相机探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                        
                                                        
                                                     
                             
{
  const src = path.join(__dirname, "facts", "f105_enemy_pool.fl");
  const exe = path.join(TMP, "f105_enemy_pool.exe");
  const r = run(["-o", exe, src]);
  check("敌人系统探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("敌人系统探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                        
                                                        
                                                                           
                                             
{
  const src = path.join(__dirname, "facts", "f106_const_case.fl");
  const exe = path.join(TMP, "f106_const_case.exe");
  const r = run(["-o", exe, src]);
  check("编译期常量探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("编译期常量探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                            
                                                        
                                                                        
                             
{
  const src = path.join(__dirname, "facts", "f107_enemy_kind.fl");
  const exe = path.join(TMP, "f107_enemy_kind.exe");
  const r = run(["-o", exe, src]);
  check("敌人类型探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("敌人类型探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                  
                                                 
                                                                  
                                                 
{
  const src = path.join(__dirname, "facts", "f109_bgm.fl");
  const exe = path.join(TMP, "f109_bgm.exe");
  const r = run(["-o", exe, src]);
  check("BGM 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("BGM 探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                           
                                                   
                                                          
                                                                     
{
  const src = path.join(__dirname, "facts", "f110_scene.fl");
  const exe = path.join(TMP, "f110_scene.exe");
  const r = run(["-o", exe, src]);
  check("场景探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("场景探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                  
                                                    
                                                                 
{
  const src = path.join(__dirname, "facts", "f111_actor2.fl");
  const exe = path.join(TMP, "f111_actor2.exe");
  const r = run(["-o", exe, src]);
  check("第 2 角色探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("第 2 角色探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                
                                                    
                                                                  
{
  const src = path.join(__dirname, "facts", "f108_hud_cn.fl");
  const exe = path.join(TMP, "f108_hud_cn.exe");
  const r = run(["-o", exe, src]);
  check("中文 HUD 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("中文 HUD 探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                         
                                                        
                                                                  
                                                               
{
  const src = path.join(__dirname, "facts", "f112_flgui_pace.fl");
  const exe = path.join(TMP, "f112_flgui_pace.exe");
  const r = run(["-o", exe, src]);
  check("帧限速探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("帧限速探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                            
                                                       
                                                                           
{
  const src = path.join(__dirname, "facts", "f113_shockwave.fl");
  const exe = path.join(TMP, "f113_shockwave.exe");
  const r = run(["-o", exe, src]);
  check("冲击波探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("冲击波探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                 
                                                   
                                                                                                 
{
  const src = path.join(__dirname, "facts", "f114_layer.fl");
  const exe = path.join(TMP, "f114_layer.exe");
  const r = run(["-o", exe, src]);
  check("图层探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("图层探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                                
                                                     
                                                                   
                                                                 
{
  const src = path.join(__dirname, "facts", "f115_dataseg.fl");
  const exe = path.join(TMP, "f115_dataseg.exe");
  const r = run(["-o", exe, src]);
  check("全局大初值探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("全局大初值探针：8 位掩码全亮", res.code === 42, "实际 " + res.code);
  }
}

                                                                 
                                          
                                 
                                                    
                                                         
                                                               
{
  const n = 4096;
  const vals = Array.from({ length: n }, (_, i) => i % 7);
  const tail =
    "  if (g[0] != 0) { return 1; }\n" +
    "  if (g[2048] != 4) { return 1; }\n" +
    "  if (g[4095] != 0) { return 1; }\n";
  const staticSrc = path.join(TMP, "dataseg_static.fl");
  const assignSrc = path.join(TMP, "dataseg_assign.fl");
  fs.writeFileSync(staticSrc, `int g[${n}] = {${vals.join(",")}};\nint main() {\n${tail}  return 42;\n}\n`);
  let a = `int g[${n}];\nint main() {\n`;
  for (let i = 0; i < n; i++) a += `  g[${i}] = ${vals[i]};\n`;
  a += tail + "  return 42;\n}\n";
  fs.writeFileSync(assignSrc, a);
  const staticExe = path.join(TMP, "dataseg_static.exe");
  const assignExe = path.join(TMP, "dataseg_assign.exe");
  const rs = run(["-o", staticExe, staticSrc]);
  const ra = run(["-o", assignExe, assignSrc]);
  const szS = rs.ok && fs.existsSync(staticExe) ? fs.statSync(staticExe).size : -1;
  const szA = ra.ok && fs.existsSync(assignExe) ? fs.statSync(assignExe).size : -1;
  const cS = szS > 0 ? runExe(staticExe) : null;
  const cA = szA > 0 ? runExe(assignExe) : null;
  check("尺寸判据：4096 元素全局初值进 .data（<40000 字节且至少小 4 倍）",
    szS > 0 && szA > 0 && cS === 42 && cA === 42 && szS < 40000 && szS * 4 < szA,
    `静态 ${szS} 字节(退 ${cS}) / 逐元素赋值 ${szA} 字节(退 ${cA})`);
}

                                     
                                                         
                                        
{
  const mk = (n) => "int main() { return " + "(".repeat(n) + "1" + ")".repeat(n) + "; }\n";
  const deep = path.join(TMP, "depth600.fl");
  fs.writeFileSync(deep, mk(600));
  const r = run([deep]);
  check("嵌套深度：600 层响亮报错（不崩）", !r.ok && /嵌套过深/.test(r.stderr || ""),
    (r.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
  const ok = path.join(TMP, "depth300.fl");
  fs.writeFileSync(ok, mk(300));
  const r2 = run([ok]);
  check("嵌套深度：300 层仍能编译（上限内不误伤）", r2.ok, r2.ok ? "" : (r2.stderr || "").trim().slice(0, 120));
}

                               
                                                                              
                                                         
{
  const ifDeep = path.join(TMP, "if2000.fl");
  fs.writeFileSync(ifDeep, "int main() { " + "if (1) ".repeat(2000) + "return 0; }\n");
  const ri = run([ifDeep]);
  check("嵌套深度：2000 层 if 链响亮报错（不崩）", !ri.ok && /嵌套过深/.test(ri.stderr || ""),
    (ri.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
}

                                             
{
  const cases = [
    ["fp_neg_sig.fl",
      "int add(int a,int b){return a+b;}\nint one(int a){return a;}\nint main(){ int (*ops[2])(int,int) = {&add,&one}; return 0; }\n",
      /元素签名不一致/, "元素签名与数组声明不同 → 编译期硬错"],
    ["fp_neg_val.fl",
      "int add(int a,int b){return a+b;}\nint main(){ int (*ops[2])(int,int) = {&add,5}; return 0; }\n",
      /初值只能是/, "整数作元素初值 → 编译期硬错"],
    ["fp_neg_oob.fl",
      "int add(int a,int b){return a+b;}\nint main(){ int (*ops[2])(int,int) = {&add,&add}; return ops[5](1,2); }\n",
      /常量下标 5 越界/, "常量下标越界 → 编译期硬错（不许静默读野地址）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const rr = run([path.join(TMP, name)]);
    check(`函数指针数组负例：${label}`, !rr.ok && re.test(rr.stderr || ""),
      (rr.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
  }
}

                                                    
                                             
{
  const cases = [
    ["nu_narrow.fl", "int main() { uint_64 u = 0 - 1; int i = u; return i; }\n",
      /不能把 uint_64 赋给 int/, "uint_64 → int 隐式收窄 → 编译期硬错"],
    ["nu_dblasgn.fl", "int main() { double d = 1.5; uint_32 u = d; return u; }\n",
      /不能把 double 赋给 uint_32/, "double → uint_32 隐式转换 → 编译期硬错（只走显式转型）"],
    ["nu_dblarg.fl", "int f(uint_32 x) { return x; }\nint main() { double d = 1.5; return f(d); }\n",
      /double 实参不支持/, "double 实参传给 uint_32 形参 → 编译期硬错"],
    ["nu_dblmix.fl", "int main() { uint_32 u = 1; double d = 2.0; return (u + d); }\n",
      /不能隐式转 double|不支持 double/, "uint_32 与 double 混算 → 编译期硬错"],
    ["nu_ref.fl", "int main() { uint_64 u = 1; uint_64 &r = u; return 0; }\n",
      /引用暂不支持/, "uint_64 引用 → 编译期硬错（引用读是 32 位解引用）"],
    ["nu_new.fl", "int main() { uint_64 *p = new uint_64; return 0; }\n",
      /new uint_64.*暂不支持|堆上要 64 位/, "new uint_64 → 编译期硬错（堆负载按类型分派未做）"],
    ["nu_switch.fl", "int main() { uint_64 u = 1; switch (u) { case 1: return 1; } return 0; }\n",
      /switch 的条件暂不支持 64 位/, "switch 条件是 uint_64 → 编译期硬错（跳转表 32 位）"],
    ["nu_pow.fl", "int main() { uint_64 u = 2; uint_64 v = u ^^ 3; return v; }\n",
      /\^\^ 暂不支持 64 位/, "uint_64 的 ^^ → 编译期硬错（快速幂是 32 位累加器）"],
    ["nu_apiarg.fl",
      "api user32 int MessageBoxA(int, int, int, int);\nint main() { uint_64 u = 1; return MessageBoxA(0, 0, 0, u); }\n",
      /声明的是 int.*显式收窄/, "uint_64 实参传给 int 形参的 api → 编译期硬错（v1.11.0 起按声明类型判，文案指向显式收窄）"],
    ["nu_apiarg64.fl",
      "api user32 int MessageBoxA(int, int, int, int);\nint main() { int_64 x = 1; return MessageBoxA(0, 0, 0, x); }\n",
      /声明的是 int.*显式收窄/, "int_64 实参传给 int 形参的 api → 编译期硬错（不再笼统说'暂不支持'）"],
    ["nu_apiptr.fl",
      "api kernel32 int GetModuleHandleA(ptr);\nint main() { int_64 x = 1; return GetModuleHandleA(x); }\n",
      /地址 ≠ 整数/, "64 位整数实参传给 ptr 形参的 api → 编译期硬错（地址 ≠ 整数）"],
    ["nu_apidbl.fl",
      "api msvcrt int printf(int, double);\nint main() { int_64 x = 1; return printf(0, x); }\n",
      /不能隐式转 double/, "int_64 实参传给 double 形参的 api → 编译期硬错（跨浮点只走显式转型）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const rr = run([path.join(TMP, name)]);
    check(`无符号负例：${label}`, !rr.ok && re.test(rr.stderr || ""),
      (rr.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
  }
}

                                                            
                                                           
                                                  
                                                       
                                                         
{
  const cases = [
    ["nc_struct.fl", "struct S { int a; }\nint main() { struct S s; s.a = 1; return (struct S)s; }\n",
      /不支持 struct 转型/, "(struct S)值 → 编译期硬错"],
    ["nc_void.fl", "int main() { int x = 5; return (void)x; }\n",
      /不支持 \(void\) 转型/, "(void)值 → 编译期硬错（没有 void 值）"],
    ["nc_addr2int.fl", "int main() { int x = 5; int *p = &x; return (int)p; }\n",
      /地址值不能装进 int/, "(int)指针 → 编译期硬错（T1：地址值不能装进 int）"],
    ["nc_int2ptr.fl", "int main() { int x = 5; int *q = (int*)x; return *q; }\n",
      /整数不能转指针/, "(int*)整数 → 编译期硬错（T1 的反向）"],
    ["nc_arrcast.fl", "int main() { int a[3]; return (int[3])a; }\n",
      /不支持数组转型/, "(int[3])值 → 编译期硬错（数组没有整体值语义）"],
    ["nc_chardbl.fl", "int main() { return (char)1.5; }\n",
      /不支持 \(char\)double/, "(char)double → 编译期硬错（v1 未列入，要求两步写清）"],
    ["nc_funcptr.fl", "int f(int a) { return a; }\nint main() { int (*fp)(int) = &f; int *p = (int*)fp; return 0; }\n",
      /函数指针不能转型/, "函数指针转型 → 编译期硬错（代码地址带签名，转成数据指针会丢）"],
    ["nc_div0.fl", "int main() { int x = 1 / 0; return x; }\n",
      /除数是字面量 0/, "1/0 → 编译期硬错（运行期是 #DE 崩，不许静默放行）"],
    ["nc_mod0.fl", "int main() { int x = 1 % 0; return x; }\n",
      /除数是字面量 0/, "1%0 → 编译期硬错（同族）"],
    ["nc_div0assign.fl", "int main() { int x = 6; x /= 0; return x; }\n",
      /除数是字面量 0/, "x /= 0 → 编译期硬错（复合赋值是同一条判据）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const r = run([path.join(TMP, name)]);
    check(`负例：${label}`, !r.ok && re.test(r.stderr || ""), (r.stderr || "").split("\n")[1] || "");
  }
                                                                   
                                                             
  for (const [name, src, label] of [
    ["ok_div0_dbl.fl", "int main() { double d = 1.0 / 0.0; return 0; }\n", "double 除零不拦（IEEE inf/nan）"],
    ["ok_div0_var.fl", "int main() { int z = 0; return 1 / z; }\n", "变量除数不拦（不可判定）"],
    ["ok_div1.fl", "int main() { return 1 / 1; }\n", "非零字面量照常编过"],
  ]) {
    fs.writeFileSync(path.join(TMP, name), src);
    const r = run([path.join(TMP, name)]);
    check(`正例：${label}`, r.ok, (r.stderr || "").trim().slice(0, 100));
  }
}

                                            
                                              
                                                                 
{
  const modCases = [
    ["apimod_lit.fl", 'api "cabridge.dll" int cs_add(int, int);\nint main() { return cs_add(2, 3); }\n', "cabridge.dll"],
    ["apimod_path.fl", 'api "E:/x/y/cabridge.dll" int cs_add(int, int);\nint main() { return cs_add(2, 3); }\n', "E:/x/y/cabridge.dll"],
    ["apimod_bare.fl", "api cabridge int cs_add(int, int);\nint main() { return cs_add(2, 3); }\n", "cabridge.dll"],
  ];
  for (const [sample, src, wantMod] of modCases) {
    const srcPath = path.join(TMP, sample);
    fs.writeFileSync(srcPath, src);
    const exe = path.join(TMP, sample.replace(/\.fl$/, ".exe"));
    const r = run(["-o", exe, srcPath]);
    const label = `apimod ${sample}`;
    if (!r.ok) { check(label, false, r.stderr.trim().slice(0, 120)); continue; }
                                                
    const bytes = fs.readFileSync(exe).toString("latin1");
    check(`${label} 导入表含 "${wantMod}"`, bytes.includes(wantMod));
    check(`${label} 未双补 .dll`, !bytes.includes(wantMod + ".dll"));
  }
                                              
  const badSrc = path.join(TMP, "apimod_bad.fl");
  fs.writeFileSync(badSrc, "api 123 int f(int);\nint main() { return 0; }\n");
  const rb = run([badSrc]);
  check("负例：api 后跟数字被拒", !rb.ok && /模块名/.test(rb.stderr || ""));
}

                  
{
          
  fs.writeFileSync(path.join(TMP, "syn1.fl"), "int main() {\n  return (1 + 2;\n}\n");
  let r = run([path.join(TMP, "syn1.fl")]);
  check("语法错误: 未闭合括号报错", !r.ok);
  check("语法错误: 定位第 2 行", !r.ok && /第 2 行/.test(r.stderr), r.stderr);
  check("语法错误: 报错头含列号", !r.ok && /第 2 行第 \d+ 列/.test(r.stderr), r.stderr);
  check("语法错误: 报错头含文件名", !r.ok && /syn1\.fl/.test(r.stderr), r.stderr);

                             
  fs.writeFileSync(path.join(TMP, "syn2.fl"), "int main() {\n  return 1;\n}\nint foo() { return 0; }\n");
  r = run(["-o", path.join(TMP, "syn2.exe"), path.join(TMP, "syn2.fl")]);
  check("多函数: main 后可跟其他函数", r.ok);
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn2.exe"));
    check("多函数: main 返回值 1", got === 1, `实际 ${got}`);
  }

              
  fs.writeFileSync(path.join(TMP, "syn3.fl"), "int foo() {\n  return 1;\n}\n");
  r = run([path.join(TMP, "syn3.fl")]);
  check("语法错误: 缺少 main 函数被拒", !r.ok && /缺少 main/.test(r.stderr), r.stderr);

                    
          
  fs.writeFileSync(path.join(TMP, "syn4.fl"), "int main() {\n  a = 5;\n  return 1;\n}\n");
  r = run([path.join(TMP, "syn4.fl")]);
  check("语法错误: 未声明变量被拒", !r.ok && /未声明/.test(r.stderr), r.stderr);

         
  fs.writeFileSync(path.join(TMP, "syn5.fl"), "int main() {\n  int a = 1;\n  int a = 2;\n  return a;\n}\n");
  r = run([path.join(TMP, "syn5.fl")]);
  check("语法错误: 重复声明被拒", !r.ok && /重复声明/.test(r.stderr), r.stderr);

             
  fs.writeFileSync(path.join(TMP, "syn6.fl"), "int main() {\n  (1 + 2) = 5;\n  return 1;\n}\n");
  r = run([path.join(TMP, "syn6.fl")]);
  check("语法错误: 赋值左值非法被拒", !r.ok && /赋值左边/.test(r.stderr), r.stderr);

                    
  fs.writeFileSync(path.join(TMP, "syn7.fl"), "int main() {\n  int a = 5;\n}\n");
  r = run(["-o", path.join(TMP, "syn7.exe"), path.join(TMP, "syn7.fl")]);
  check("语法: 无 return 编译成功", r.ok);
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn7.exe"));
    check("语法: 无 return 隐式退出码 0", got === 0, `实际 ${got}`);
  }

                      
                                                                                 
                                                               
  fs.writeFileSync(path.join(TMP, "syn8.fl"),
    "int six(int a, int b, int c, int d, int e, int f) { return a * 1 + b * 2 + c * 4 + d * 8 + e * 16 + f * 32; }\n" +
    "int main() { if (six(1, 2, 3, 4, 5, 6) == 321) { return 42; } return 7; }\n");
  r = run([path.join(TMP, "syn8.fl")]);
  check("语法: 6 参数可编译（第 5/6 个走栈参）", r.ok, r.stderr);
  if (r.ok) {
    const got6 = runExe(path.join(TMP, "syn8.exe"));
    check("运行: 6 参数传参正确（哨兵权重和 321 ⇒ 退 42）", got6 === 42, `实际 ${got6}`);
  }
                              
  fs.writeFileSync(path.join(TMP, "syn8b.fl"),
    "int f(" + Array.from({ length: 33 }, (_, i) => `int p${i + 1}`).join(", ") + ") { return 0; }\nint main() { return 1; }\n");
  r = run([path.join(TMP, "syn8b.fl")]);
  check("语法错误: 33 参数被拒（上限 32）", !r.ok && /参数最多 32 个/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn9.fl"), "int main(int x) { return 1; }\n");
  r = run([path.join(TMP, "syn9.fl")]);
  check("语法错误: main 带参数被拒", !r.ok && /main 函数不需要参数/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn10.fl"), "int main() { return nosuch(1); }\n");
  r = run([path.join(TMP, "syn10.fl")]);
  check("语法错误: 未定义函数调用被拒", !r.ok && /未声明/.test(r.stderr), r.stderr);

           
  fs.writeFileSync(path.join(TMP, "syn11.fl"), "int main() { int a = 1; return a(); }\n");
  r = run([path.join(TMP, "syn11.fl")]);
  check("语法错误: 变量不可调用", !r.ok && /不可调用/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn12.fl"), "int f() { return 1; }\nint main() { return f; }\n");
  r = run([path.join(TMP, "syn12.fl")]);
  check("语法错误: 函数名需带括号", !r.ok && /需带括号/.test(r.stderr), r.stderr);

                            
                       
  fs.writeFileSync(path.join(TMP, "syn13.fl"), "void f() { return 1; }\nint main() { return 0; }\n");
  r = run([path.join(TMP, "syn13.fl")]);
  check("语法错误: void 函数 return 表达式被拒", !r.ok && /void 函数不能 return/.test(r.stderr), r.stderr);

                            
  fs.writeFileSync(path.join(TMP, "syn14.fl"), "void f() { }\nint main() { return f(); }\n");
  r = run([path.join(TMP, "syn14.fl")]);
  check("语法错误: void 调用用于表达式被拒", !r.ok && /void 函数调用不能用于表达式/.test(r.stderr), r.stderr);

                   
  fs.writeFileSync(path.join(TMP, "syn15.fl"), "int main() { return; }\n");
  r = run([path.join(TMP, "syn15.fl")]);
  check("语法错误: int 函数 return; 被拒", !r.ok && /只能用在 void/.test(r.stderr), r.stderr);

           
  fs.writeFileSync(path.join(TMP, "syn16.fl"), "int main() { int x = 1; int &r; return x; }\n");
  r = run([path.join(TMP, "syn16.fl")]);
  check("语法错误: 引用未初始化被拒", !r.ok && /引用必须初始化/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn17.fl"), "int main() { int x = 1; int &r = x + 1; return x; }\n");
  r = run([path.join(TMP, "syn17.fl")]);
  check("语法错误: 引用绑定非变量被拒", !r.ok && /引用只能绑定变量/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn18.fl"), "void f(void a) { }\nint main() { return 0; }\n");
  r = run([path.join(TMP, "syn18.fl")]);
  check("语法错误: void 参数被拒", !r.ok && /void 不能作参数/.test(r.stderr), r.stderr);

              
  fs.writeFileSync(path.join(TMP, "syn19.fl"), "void f(int &a) { }\nint main() { f(5); return 0; }\n");
  r = run([path.join(TMP, "syn19.fl")]);
  check("语法错误: 引用形参实参非变量被拒", !r.ok && /引用形参需要变量实参/.test(r.stderr), r.stderr);

              
  fs.writeFileSync(path.join(TMP, "syn20.fl"), "void main() { }\n");
  r = run([path.join(TMP, "syn20.fl")]);
  check("语法错误: void main 被拒", !r.ok && /main 必须返回 int/.test(r.stderr), r.stderr);

                         
          
  fs.writeFileSync(path.join(TMP, "syn21.fl"), "int main() { int *p; p = &(1 + 2); return 0; }\n");
  r = run([path.join(TMP, "syn21.fl")]);
  check("语法错误: & 非变量被拒", !r.ok && /& 需要变量/.test(r.stderr), r.stderr);

               
  fs.writeFileSync(path.join(TMP, "syn22.fl"), "int main() { int x; x = 5; return x[0]; }\n");
  r = run([path.join(TMP, "syn22.fl")]);
  check("语法错误: int 变量下标被拒", !r.ok && /下标对象须为数组或指针/.test(r.stderr), r.stderr);

                                                   
  fs.writeFileSync(path.join(TMP, "syn23.fl"), "int main() { int a[3] = 1; return 0; }\n");
  r = run([path.join(TMP, "syn23.fl")]);
  check("语法错误: 数组标量初值被拒", !r.ok && /整体初始化必须写成/.test(r.stderr), r.stderr);

          
  fs.writeFileSync(path.join(TMP, "syn24.fl"), "int main() { int a[3]; a = 1; return 0; }\n");
  r = run([path.join(TMP, "syn24.fl")]);
  check("语法错误: 数组名赋值被拒", !r.ok && /赋值左边必须/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn25.fl"), "int main() { int a[]; return 0; }\n");
  r = run([path.join(TMP, "syn25.fl")]);
  check("语法错误: 数组长度非法被拒", !r.ok && /数组长度须为数字常量/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn26.fl"), "int main() { int &*x; return 0; }\n");
  r = run([path.join(TMP, "syn26.fl")]);
  check("语法错误: &* 组合被拒", !r.ok && /引用与指针不能组合/.test(r.stderr), r.stderr);

                         
              
  fs.writeFileSync(path.join(TMP, "syn27.fl"), "int main() { int a; a = 1; return a.x; }\n");
  r = run([path.join(TMP, "syn27.fl")]);
  check("语法错误: int 变量 . 字段被拒", !r.ok && /'[.]' 左侧须为结构体变量/.test(r.stderr), r.stderr);

              
  fs.writeFileSync(path.join(TMP, "syn28.fl"), "int main() { int a; a = 1; return a->x; }\n");
  r = run([path.join(TMP, "syn28.fl")]);
  check("语法错误: int 变量 -> 被拒", !r.ok && /'->' 左侧须为指向结构体的指针/.test(r.stderr), r.stderr);

         
  fs.writeFileSync(path.join(TMP, "syn29.fl"), "struct P { int x; }\nint main() { struct P p; return p.y; }\n");
  r = run([path.join(TMP, "syn29.fl")]);
  check("语法错误: 无此字段被拒", !r.ok && /无字段/.test(r.stderr), r.stderr);

                
  fs.writeFileSync(path.join(TMP, "syn30.fl"), "struct P { int x; }\nvoid f(struct P p) { }\nint main() { return 0; }\n");
  r = run([path.join(TMP, "syn30.fl")]);
  check("语法错误: struct 值传参被拒", !r.ok && /按值传参暂不支持/.test(r.stderr), r.stderr);

                
  fs.writeFileSync(path.join(TMP, "syn31.fl"), "struct P { int x; }\nstruct P { int y; }\nint main() { return 0; }\n");
  r = run([path.join(TMP, "syn31.fl")]);
  check("语法错误: struct 重复定义被拒", !r.ok && /重复定义/.test(r.stderr), r.stderr);

                  
  fs.writeFileSync(path.join(TMP, "syn32.fl"), "int main() { struct Q p; return 0; }\n");
  r = run([path.join(TMP, "syn32.fl")]);
  check("语法错误: 未定义 struct 被拒", !r.ok && /未定义的结构体类型/.test(r.stderr), r.stderr);

                          
  fs.writeFileSync(path.join(TMP, "syn33.fl"), "struct P { int x; }\nint main() { struct P p; return p.x.z; }\n");
  r = run([path.join(TMP, "syn33.fl")]);
  check("语法错误: 嵌套字段被拒", !r.ok && /'[.]' 左侧须为结构体变量/.test(r.stderr), r.stderr);

                                                          
                                                     
                                              
  const syn34a = path.join(TMP, "syn34a.fl");
  const syn34aExe = path.join(TMP, "syn34a.exe");
  fs.writeFileSync(syn34a, "struct P { int x; }\nint main() { struct P p; struct P q; q.x = 7; p = q; return p.x; }\n");
  const r34a = run(["-o", syn34aExe, syn34a]);
  const r34aRun = r34a.ok ? runExe(syn34aExe) : "<编译失败>";
  fs.writeFileSync(path.join(TMP, "syn34b.fl"),
    "struct A { int a; }\nstruct B { int b; }\nint main() { struct A x; x.a = 1; struct B y = x; return 0; }\n");
  const r34b = run([path.join(TMP, "syn34b.fl")]);
  fs.writeFileSync(path.join(TMP, "syn34c.fl"),
    "struct P { int x; }\nint main() { struct P q = {1, 2}; return q.x; }\n");
  const r34c = run([path.join(TMP, "syn34c.fl")]);
  fs.writeFileSync(path.join(TMP, "syn34d.fl"),
    "struct P { int x; int y; }\nint main() { struct P p = {0}; return p.x + p.y; }\n");
  const r34d = run([path.join(TMP, "syn34d.fl")]);
  check("struct 值语义：同类型整体赋值 / {0} 通过，跨类型 / {1,2} 被拒",
    r34a.ok && r34aRun === 7 && r34d.ok
      && !r34b.ok && /同一个 struct 类型/.test(r34b.stderr || "")
      && !r34c.ok && /只支持 \{0\}/.test(r34c.stderr || ""),
    `assign=${r34a.ok}/${r34aRun} zero=${r34d.ok} cross=${r34b.ok} list=${r34c.ok}`);

                         
           
  fs.writeFileSync(path.join(TMP, "syn35.fl"), "int main() { return \"abc; }\n");
  r = run([path.join(TMP, "syn35.fl")]);
  check("语法错误: 字符串未闭合被拒", !r.ok && /字符串未闭合/.test(r.stderr), r.stderr);

             
  fs.writeFileSync(path.join(TMP, "syn36.fl"), "int main() { return 'ab'; }\n");
  r = run([path.join(TMP, "syn36.fl")]);
  check("语法错误: 字符字面量多字符被拒", !r.ok && /只能含一个字符/.test(r.stderr), r.stderr);

         
  fs.writeFileSync(path.join(TMP, "syn37.fl"), "int main() { return \"a\\qb\"; }\n");
  r = run([path.join(TMP, "syn37.fl")]);
  check("语法错误: 未知转义被拒", !r.ok && /未知转义/.test(r.stderr), r.stderr);

                            
              
  fs.writeFileSync(path.join(TMP, "syn38.fl"), "int main() {\n  int *own p = new int;\n  int *own q = p;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn38.fl")]);
  check("语法错误: own 拷贝初始化被拒", !r.ok && /禁止拷贝/.test(r.stderr), r.stderr);

             
  fs.writeFileSync(path.join(TMP, "syn39.fl"), "int main() {\n  int *own p = new int;\n  p = 0;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn39.fl")]);
  check("语法错误: own 重新赋值被拒", !r.ok && /不能重新赋值/.test(r.stderr), r.stderr);

                  
  fs.writeFileSync(path.join(TMP, "syn40.fl"), "int main() {\n  int x = 1;\n  int *own p = &x;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn40.fl")]);
  check("语法错误: own 非 new 初始化被拒", !r.ok && /只能由 new 初始化/.test(r.stderr), r.stderr);

             
  fs.writeFileSync(path.join(TMP, "syn41.fl"), "int main() {\n  int *own p;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn41.fl")]);
  check("语法错误: own 无初始化被拒", !r.ok && /必须由 new 初始化/.test(r.stderr), r.stderr);

              
  fs.writeFileSync(path.join(TMP, "syn42.fl"), "int main() {\n  if (1) {\n    int *own p = new int;\n  }\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn42.fl")]);
  check("语法错误: 嵌套作用域 own 被拒", !r.ok && /函数顶层作用域/.test(r.stderr), r.stderr);

           
  fs.writeFileSync(path.join(TMP, "syn43.fl"), "int main() {\n  int *p = new int[2];\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn43.fl")]);
  check("语法错误: 数组 new 被拒", !r.ok && /数组 new 暂不支持/.test(r.stderr), r.stderr);

            
  fs.writeFileSync(path.join(TMP, "syn44.fl"), "int f(int *q) { return 0; }\nint main() {\n  int *own p = new int;\n  return f(p);\n}\n");
  r = run([path.join(TMP, "syn44.fl")]);
  check("语法错误: own 作实参被拒", !r.ok && /不能作实参/.test(r.stderr), r.stderr);

                          
                     
  fs.writeFileSync(path.join(TMP, "syn45.fl"), "int main() {\n  int x = 1;\n  int *share p = &x;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn45.fl")]);
  check("语法错误: share 非 new/share 初始化被拒", !r.ok && /只能由 new 或 share/.test(r.stderr), r.stderr);

               
  fs.writeFileSync(path.join(TMP, "syn46.fl"), "int main() {\n  int *share p;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn46.fl")]);
  check("语法错误: share 无初始化被拒", !r.ok && /必须初始化/.test(r.stderr), r.stderr);

                
  fs.writeFileSync(path.join(TMP, "syn47.fl"), "int main() {\n  if (1) {\n    int *share p = new int;\n  }\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn47.fl")]);
  check("语法错误: 嵌套作用域 share 被拒", !r.ok && /函数顶层作用域/.test(r.stderr), r.stderr);

               
  fs.writeFileSync(path.join(TMP, "syn48.fl"), "int main() {\n  int *share p = new int;\n  p = 0;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn48.fl")]);
  check("语法错误: share 重新赋值被拒", !r.ok && /不能重新赋值/.test(r.stderr), r.stderr);

              
  fs.writeFileSync(path.join(TMP, "syn49.fl"), "int f(int *q) { return 0; }\nint main() {\n  int *share p = new int;\n  return f(p);\n}\n");
  r = run([path.join(TMP, "syn49.fl")]);
  check("语法错误: share 作实参被拒", !r.ok && /不能作实参/.test(r.stderr), r.stderr);

                        
  fs.writeFileSync(path.join(TMP, "syn50.fl"), "int main() {\n  int *share p = new int;\n  int *q = p;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn50.fl")]);
  check("语法错误: share 拷贝给裸指针被拒", !r.ok && /不能拷贝给裸指针/.test(r.stderr), r.stderr);

                                  
                           
  fs.writeFileSync(path.join(TMP, "syn51.fl"), "int main() {\n  int *own p = new int;\n  int *share q = new int;\n  *(p) = 1;\n  *(q) = 2;\n  if (*(p) != 1) return 1;\n  if (*(q) != 2) return 2;\n  return 0;\n}\n");
  r = run(["-safe", "-o", path.join(TMP, "syn51.exe"), path.join(TMP, "syn51.fl")]);
  check("safe 模式: own/share 接管 new 编译成功", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn51.exe"));
    check("safe 模式: 合法程序运行 EXIT=0", got === 0, `实际 ${got}`);
  }

              
  fs.writeFileSync(path.join(TMP, "syn52.fl"), "int main() {\n  int *p = new int;\n  return 0;\n}\n");
  r = run(["-safe", path.join(TMP, "syn52.fl")]);
  check("safe 模式: 裸声明持 new 被拒", !r.ok && /安全模式/.test(r.stderr), r.stderr);

              
  fs.writeFileSync(path.join(TMP, "syn53.fl"), "int main() {\n  int *p;\n  p = new int;\n  return 0;\n}\n");
  r = run(["-safe", path.join(TMP, "syn53.fl")]);
  check("safe 模式: 裸赋值持 new 被拒", !r.ok && /安全模式/.test(r.stderr), r.stderr);

             
  fs.writeFileSync(path.join(TMP, "syn54.fl"), "int main() {\n  new int;\n  return 0;\n}\n");
  r = run(["-safe", path.join(TMP, "syn54.fl")]);
  check("safe 模式: new 丢弃被拒", !r.ok && /安全模式/.test(r.stderr), r.stderr);

                                 
  fs.writeFileSync(path.join(TMP, "syn55.fl"), "int main() {\n  int *p = new int;\n  *(p) = 3;\n  return 0;\n}\n");
  r = run(["-o", path.join(TMP, "syn55.exe"), path.join(TMP, "syn55.fl")]);
  check("默认模式: 裸 new 仍允许（手动管理）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn55.exe"));
    check("默认模式: 裸 new 程序运行 EXIT=0", got === 0, `实际 ${got}`);
  }

                                                               
  fs.writeFileSync(path.join(TMP, "syn56.fl"), "int main() {\n  return 99999999999;\n}\n");
  r = run([path.join(TMP, "syn56.fl")]);
  check("语法错误: 十进制溢出被拒（不再静默饱和）", !r.ok && /超出/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn57.fl"), "int main() {\n  return 2147483647;\n}\n");
  r = run(["-o", path.join(TMP, "syn57.exe"), path.join(TMP, "syn57.fl")]);
  check("边界: 十进制 INT32_MAX 编译成功", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn57.exe"));
    check("边界: 十进制 INT32_MAX 退出码 2147483647", got === 2147483647, `实际 ${got}`);
  }

  fs.writeFileSync(path.join(TMP, "syn58.fl"), "int main() {\n  return 0xFFFFFFFF;\n}\n");
  r = run(["-o", path.join(TMP, "syn58.exe"), path.join(TMP, "syn58.fl")]);
  check("边界: 十六进制 0xFFFFFFFF（32 位位型 -1）编译成功", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn58.exe"));
    check("边界: 十六进制 0xFFFFFFFF 退出码 -1", got === -1, `实际 ${got}`);
  }

  fs.writeFileSync(path.join(TMP, "syn59.fl"), "int main() {\n  return 0x100000000;\n}\n");
  r = run([path.join(TMP, "syn59.fl")]);
  check("语法错误: 十六进制超 32 位被拒", !r.ok && /超出/.test(r.stderr), r.stderr);

                                                             
  fs.writeFileSync(path.join(TMP, "syn60.fl"), "int f(int *q) { return 0; }\nint main() {\n  return f(new int);\n}\n");
  r = run(["-safe", path.join(TMP, "syn60.fl")]);
  check("safe 模式: f(new int) 实参泄漏被拒", !r.ok && /安全模式/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn61.fl"), "int f() {\n  return new int;\n}\nint main() { return 0; }\n");
  r = run(["-safe", path.join(TMP, "syn61.fl")]);
  check("safe 模式: return new int 泄漏被拒", !r.ok && /安全模式/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn62.fl"), "int main() {\n  if (new int) return 1;\n  return 0;\n}\n");
  r = run(["-safe", path.join(TMP, "syn62.fl")]);
  check("safe 模式: if 条件里 new 泄漏被拒", !r.ok && /安全模式/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn63.fl"), "int main() {\n  for (new int; 1; ) return 1;\n  return 0;\n}\n");
  r = run(["-safe", path.join(TMP, "syn63.fl")]);
  check("safe 模式: for 初始化里 new 泄漏被拒", !r.ok && /安全模式/.test(r.stderr), r.stderr);

                                 
  fs.writeFileSync(path.join(TMP, "syn64.fl"), "int f(int *q) { return 0; }\nint main() {\n  return f(new int);\n}\n");
  r = run(["-o", path.join(TMP, "syn64.exe"), path.join(TMP, "syn64.fl")]);
  check("默认模式: f(new int) 仍允许（C 式自由）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn64.exe"));
    check("默认模式: f(new int) 程序运行 EXIT=0", got === 0, `实际 ${got}`);
  }

                                              
  fs.writeFileSync(path.join(TMP, "syn65.fl"), "void f() { }\nint main() {\n  int x = f() + 1;\n  return x;\n}\n");
  r = run([path.join(TMP, "syn65.fl")]);
  check("语法错误: void 误用带行号定位", !r.ok && /第 3 行第 \d+ 列/.test(r.stderr), r.stderr);

                                                      
  fs.writeFileSync(path.join(TMP, "syn66.fl"), "struct S { int a; int *p; }\nint main() {\n  struct S s;\n  s.p++;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn66.fl")]);
  check("语法错误: 指针字段 ++ 被拒", !r.ok && /指针字段暂不支持/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn67.fl"), "struct S { int a; int *p; }\nint main() {\n  struct S s;\n  s.p += 8;\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn67.fl")]);
  check("语法错误: 指针字段复合赋值被拒", !r.ok && /指针字段暂不支持/.test(r.stderr), r.stderr);

                                                   
  fs.writeFileSync(path.join(TMP, "syn68.fl"), "struct S { int n; int *p; }\nint main() {\n  struct S s;\n  return s.n[0];\n}\n");
  r = run([path.join(TMP, "syn68.fl")]);
  check("语法错误: 非指针字段下标被拒", !r.ok && /下标对象须为数组或指针/.test(r.stderr), r.stderr);

                                                          
                                                  
                                       
  fs.writeFileSync(path.join(TMP, "syn69.fl"), "struct S { int n; int *p; }\nint main() {\n  struct S s;\n  return s[0];\n}\n");
  r = run([path.join(TMP, "syn69.fl")]);
  check("语法错误: 结构体值下标被拒", !r.ok && /不是数组，不能下标/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn70.fl"), "int main() {\n  return 1[0];\n}\n");
  r = run([path.join(TMP, "syn70.fl")]);
  check("语法错误: 字面量下标被拒", !r.ok && /下标需要数组名或指针变量/.test(r.stderr), r.stderr);
}

                                                           
{
                                       
  fs.writeFileSync(path.join(TMP, "syn_char1.fl"), "int main() { char c = 1; char &r = c; return 0; }\n");
  let r = run([path.join(TMP, "syn_char1.fl")]);
  check("char 引用被拒（B 档边界）", !r.ok && /char 引用暂不支持/.test(r.stderr), r.stderr);

                                     
  fs.writeFileSync(path.join(TMP, "syn_char2.fl"), "int main() { char *own p = new int; return 0; }\n");
  r = run([path.join(TMP, "syn_char2.fl")]);
  check("char own 被拒（所有权只修饰 int*）", !r.ok && /只能修饰 int\*/.test(r.stderr), r.stderr);

                                
  fs.writeFileSync(path.join(TMP, "syn_char3.fl"), "char main() { return 0; }\n");
  r = run([path.join(TMP, "syn_char3.fl")]);
  check("char main 被拒（main 必须 int）", !r.ok && /main 必须返回 int/.test(r.stderr), r.stderr);

                                                                  
                                                       
                                                        
  fs.writeFileSync(path.join(TMP, "syn_char4.fl"),
    "struct S { char *p; int n; }\nint main() {\n  struct S s;\n  s.p = \"ok\";\n  s.n = 1;\n"
    + "  if (s.p[0] != 'o') return 2;\n  return s.n;\n}\n");
  const char4exe = path.join(TMP, "syn_char4.exe");
  r = run(["-o", char4exe, path.join(TMP, "syn_char4.fl")]);
  fs.writeFileSync(path.join(TMP, "syn_char4b.fl"), "struct S { char *p[2]; }\nint main() { return 0; }\n");
  let r4b = run([path.join(TMP, "syn_char4b.fl")]);
  check("char 指针字段已支持（v2.12.0：编译 + 字段读；指针数组字段仍被拒）",
        r.ok && runExe(char4exe) === 1
        && !r4b.ok && /struct 指针字段暂不支持数组形态/.test(r4b.stderr),
        r.stderr + r4b.stderr);
}

                                                                          
{
                             
  fs.writeFileSync(path.join(TMP, "syn_rt1.fl"), "int *main() { return 0; }\n");
  let r = run([path.join(TMP, "syn_rt1.fl")]);
  check("int* main 被拒（main 必须返回 int）", !r.ok && /main 必须返回 int/.test(r.stderr), r.stderr);

                                                         
  fs.writeFileSync(path.join(TMP, "syn_rt2.fl"),
    "struct P { int x; int y; }\nstruct P mk(int a, int b) { struct P p; p.x = a; p.y = b; return p; }\n" +
    "int main() { struct P q = mk(3, 4); if (q.x == 3 && q.y == 4) return 42; return 1; }\n");
  r = run(["-run", "-o", path.join(TMP, "syn_rt2.exe"), path.join(TMP, "syn_rt2.fl")]);
  check("struct 按值返回可编译且值正确（v2.14.0）", !r.ok && r.code === 42, r.stderr || ("exit=" + r.code));

             
  fs.writeFileSync(path.join(TMP, "syn_rt3.fl"), "void *f() { }\nint main() { return 0; }\n");
  r = run([path.join(TMP, "syn_rt3.fl")]);
  check("void* 返回被拒", !r.ok && /void 不能返回指针/.test(r.stderr), r.stderr);
}

                                                             
{
  fs.writeFileSync(path.join(TMP, "syn_a3u.fl"), "int *mk() {\n  int *own p = new int;\n  return p;\n}\nint main() { return 0; }\n");
  let r = run([path.join(TMP, "syn_a3u.fl")]);
  check("return own 指针被拒（出口释放 → 悬垂）", !r.ok && /own 指针不能作 return/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn_a3s.fl"), "int *mk() {\n  int *share p = new int;\n  return p;\n}\nint main() { return 0; }\n");
  r = run([path.join(TMP, "syn_a3s.fl")]);
  check("return share 指针被拒（caller 无 +1 → 悬垂）", !r.ok && /share 指针不能作 return/.test(r.stderr), r.stderr);
}

                                                        
{
  fs.writeFileSync(path.join(TMP, "syn_a6z.fl"), "int main() {\n  int a[0];\n  return 0;\n}\n");
  let r = run([path.join(TMP, "syn_a6z.fl")]);
  check("数组长 0 被拒（数组长度须为正数）", !r.ok && /数组长度须为正数/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn_a6n.fl"), "int main() {\n  int a[-3];\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn_a6n.fl")]);
  check("数组长负数被拒（长度须为数字常量）", !r.ok, r.stderr);

  fs.writeFileSync(path.join(TMP, "syn_a6c.fl"), "int main() {\n  char a[0];\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn_a6c.fl")]);
  check("char 数组长 0 被拒", !r.ok && /数组长度须为正数/.test(r.stderr), r.stderr);

  fs.writeFileSync(path.join(TMP, "syn_a6h.fl"), "int main() {\n  int a[2000000000];\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn_a6h.fl")]);
  check("巨长数组被拒（帧槽累计超 2GB 上限）", !r.ok && /总长过大/.test(r.stderr), r.stderr);
}

                                                 
{
  fs.writeFileSync(path.join(TMP, "syn_pow1.fl"), "int main() {\n  int x = 2;\n  x ^^= 3;\n  return x;\n}\n");
  const r = run([path.join(TMP, "syn_pow1.fl")]);
  check("^^= 复合赋值未支持被拒（语法错）", !r.ok && /期望数字\/变量/.test(r.stderr), r.stderr);
}

                                                          
{
                      
  fs.writeFileSync(path.join(TMP, "syn_p1.fl"), "int main() {\n  int a[3];\n  print([a]);\n  return 0;\n}\n");
  let r = run([path.join(TMP, "syn_p1.fl")]);
  check("print: int 数组整体打印被拒", !r.ok && /int 数组不能整体打印/.test(r.stderr), r.stderr);

                             
  fs.writeFileSync(path.join(TMP, "syn_p2.fl"), "int main() {\n  int x = 5;\n  int *p = &x;\n  print([p]);\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn_p2.fl")]);
  check("print: int* 直接打印被拒", !r.ok && /该指针暂不支持直接打印/.test(r.stderr), r.stderr);

                  
  fs.writeFileSync(path.join(TMP, "syn_p3.fl"), "int main() {\n  int k = 1;\n  print([\"x\"], k);\n  return 0;\n}\n");
  r = run([path.join(TMP, "syn_p3.fl")]);
  check("print: 换行参数须 0/1 常量", !r.ok && /换行参数须为 0\/1 常量/.test(r.stderr), r.stderr);

                                    
  fs.writeFileSync(path.join(TMP, "syn_p4.fl"), "int main() {\n  print([\"ok\\n\"]);\n  print([1, 2, 3]);\n  return 0;\n}\n");
  r = run(["-o", path.join(TMP, "syn_p4.exe"), path.join(TMP, "syn_p4.fl")]);
  check("print: 多段编译成功", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
}

                                                                          
{
                                       
  fs.writeFileSync(path.join(TMP, "syn_api1.fl"), "api kernel32 int GetTickCount();\napi kernel32 int GetTickCount();\nint main() { return 0; }\n");
  let r = run(["-o", path.join(TMP, "syn_api1.exe"), path.join(TMP, "syn_api1.fl")]);
  check("api 同名同签名幂等忽略（编译成功）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));

                             
  fs.writeFileSync(path.join(TMP, "syn_api2.fl"), "api kernel32 int GetTickCount();\napi kernel32 int GetTickCount(int);\nint main() { return 0; }\n");
  r = run([path.join(TMP, "syn_api2.fl")]);
  check("api 同名不同签名报冲突", !r.ok && /签名不一致/.test(r.stderr), r.stderr);

                                                                   
  fs.writeFileSync(path.join(TMP, "syn_api3.fl"), "api kernel32 int WriteFile(int, int, int, int, int);\nint main() {\n  print([\"x\\n\"]);\n  return 0;\n}\n");
  r = run(["-o", path.join(TMP, "syn_api3.exe"), path.join(TMP, "syn_api3.fl")]);
  check("print 注入与用户自带同名 api 共存（编译成功）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
}

                                   
{
                                               
  const mfCases = [
    { files: ["mf_main.fl", "mf_lib.fl"], expect: 34, note: "跨文件函数调用" },
    { files: ["mf_api_main.fl", "mf_api_lib.fl"], expect: 7, note: "库文件自带 api 声明被前移" },
    { files: ["mf_struct_lib.fl", "mf_struct_main.fl"], expect: 42, note: "结构体定义+使用分文件" },
  ];
  let mi = 0;
  for (const c of mfCases) {
    const exe = path.join(TMP, `mfcase${mi++}.exe`);
    const srcs = c.files.map((f) => path.join(SAMPLES, f));
    const r = run(["-o", exe, ...srcs]);
    const label = c.files.join(" + ");
    check(`多文件编译 ${label}`, r.ok, r.stderr && r.stderr.trim().slice(0, 120));
    if (!r.ok) continue;
    check(`多文件产物 MZ 头 ${label}`, fs.readFileSync(exe).slice(0, 2)[0] === 0x4d);
    const got = runExe(exe);
    check(`多文件运行 ${c.note} 退出码`, got === c.expect, `实际 ${got}`);
  }

                                     
  {
    const exe = path.join(TMP, "inc_main.exe");
    const r = run(["-o", exe, path.join(SAMPLES, "inc_main.fl")]);
    check("include 编译成功（inc_lib.fl 被拼接）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
    if (r.ok) {
      const got = runExe(exe);
      check("include 运行退出码 21", got === 21, `实际 ${got}`);
    }
  }

                                       
  {
    const r = run([path.join(SAMPLES, "inc_err_main.fl")]);
    check("include 库内语法错被拒", !r.ok);
    check("include 库内错误定位到 inc_err_lib.fl", !r.ok && /inc_err_lib\.fl/.test(r.stderr), r.stderr);
  }

                                    
  {
    fs.writeFileSync(path.join(TMP, "inc_missing.fl"), 'include "no_such_lib.fl"\nint main() { return 0; }\n');
    const r = run([path.join(TMP, "inc_missing.fl")]);
    check("include 缺失文件被拒", !r.ok && /include 文件不存在/.test(r.stderr), r.stderr);
    check("include 缺失报错定位到 include 行", !r.ok && /inc_missing\.fl 第 1 行/.test(r.stderr), r.stderr);
  }

                                               
  {
    const r = run([path.join(SAMPLES, "inc_cycle_a.fl")]);
    check("B2v 循环 include 被拒", !r.ok && /循环引用/.test(r.stderr), r.stderr && r.stderr.trim().slice(0, 120));
  }
}

                                
{
                                    
  const exe = path.join(TMP, "edge5.exe");
  const size = fs.statSync(exe).size;
  check("产物大小合理 (>900B)", size > 900, `实际 ${size}B`);
}

                                       
{
  const exe1 = fs.readFileSync(path.join(TMP, "str1.exe"));
  check("数据段含 AB\\0C\\0 序列", exe1.indexOf(Buffer.from([0x41, 0x42, 0, 0x43, 0])) >= 0);
  const exe3 = fs.readFileSync(path.join(TMP, "str3.exe"));
  check("数据段含 A\\nB\\0 序列（转义已解码）", exe3.indexOf(Buffer.from([0x41, 10, 0x42, 0])) >= 0);
}

                      
{
                                                          
  const exe1 = path.join(TMP, "api1.exe");
  const r1 = run(["-o", exe1, path.join(SAMPLES, "api1.fl")]);
  check("api1 编译成功（user32!MessageBoxA）", r1.ok, r1.stderr && r1.stderr.trim().slice(0, 120));
  if (r1.ok) {
    const buf1 = fs.readFileSync(exe1).toString("latin1");
    check("api1 导入表含 user32.dll", buf1.includes("user32.dll"));
    check("api1 导入表含 MessageBoxA", buf1.includes("MessageBoxA"));
    check("api1 导入表仍含 ExitProcess", buf1.includes("ExitProcess"));
    check("api1 字符串进数据段", buf1.includes("FLINT v0.8"));
  }
}

                                            
{
  const exe1 = fs.readFileSync(path.join(TMP, "new1.exe"));
  check("new1 导入表含 VirtualAlloc（new 懒登记）", exe1.toString("latin1").includes("VirtualAlloc"));
  check("new1 导入表含 VirtualFree（own 出口清理）", exe1.toString("latin1").includes("VirtualFree"));
  const exe2 = fs.readFileSync(path.join(TMP, "str7.exe"));
  check("纯算数 exe 不导入堆 API（懒登记零污染）", !exe2.toString("latin1").includes("VirtualAlloc"));
}

                                             
                                                       
                              
{
                                        
  {
    const exe = path.join(TMP, "rev1.exe");
    const r = run(["-o", exe, path.join(SAMPLES, "rev1.fl")]);
    check("rev1 编译成功（地址链 int 在左）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
    if (r.ok) {
      const got = runExe(exe);
      check("rev1 退出码 63（6 项地址链符号扩展全对）", got === 63, `实际 ${got}`);
    }
  }
                           
  {
    const exe = path.join(TMP, "rev2.exe");
    const r = run(["-o", exe, path.join(SAMPLES, "rev2.fl")]);
    check("rev2 编译成功（64 位混合比较）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
    if (r.ok) {
      const got = runExe(exe);
      check("rev2 退出码 7（负 int 与栈地址比较方向正确）", got === 7, `实际 ${got}`);
    }
  }
                                            
                                                 
                                                             
                                                                  
                                                                         
                                                          
                                                            
                                                                    
                                                 
  {
    const exe = path.join(TMP, "rev3.exe");
    const r = run(["-o", exe, path.join(SAMPLES, "rev3.fl")]);
    check("rev3 编译成功（g() + g()）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
    if (r.ok) {
      const b = fs.readFileSync(exe);
      const countSeq = (seq) => {
        let n = 0;
        for (let i = 0; i + seq.length <= b.length; i++) {
          let hit = true;
          for (let j = 0; j < seq.length; j++) if (b[i + j] !== seq[j]) { hit = false; break; }
          if (hit) n++;
        }
        return n;
      };
                                                             
                                                              
      const pushPadCall = [0x50, 0x48, 0x83, 0xec, 0x28, 0xe8];                                    
      const padSub28    = [0x48, 0x83, 0xec, 0x28];                              
      const padAdd28    = [0x48, 0x83, 0xc4, 0x28];                              
      const shadowSub   = [0x48, 0x83, 0xec, 0x20];                              
      const shadowAdd   = [0x48, 0x83, 0xc4, 0x20];                              
      const nPushPad = countSeq(pushPadCall);
      const nSub28 = countSeq(padSub28), nAdd28 = countSeq(padAdd28);
      const nSub20 = countSeq(shadowSub), nAdd20 = countSeq(shadowAdd);
      check("rev3 「先压栈再调用」处预留 shadow+垫（rsp≡0）", nPushPad === 1, `组合序列 ${nPushPad} 处`);
      check("rev3 调用点 shadow/垫成对回收（不泄漏栈调整）",
            nSub28 === nAdd28 && nSub20 === nAdd20 && nSub28 >= 1 && nSub20 >= 1,
            `shadow ${nSub20}/${nAdd20}，带垫 ${nSub28}/${nAdd28}`);
      check("rev3 运行退出码 0", runExe(exe) === 0);
    }
  }
                                     
  {
    const src = path.join(TMP, "hang.fl");
    const exe = path.join(TMP, "hang.exe");
    fs.writeFileSync(src, "int main() {\n  int i = 0;\n  while (1) { i = i + 1; }\n  return 0;\n}\n");
    const r = run(["-o", exe, src]);
    check("假绿自检样本编译成功", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
    if (r.ok) {
      const got = _runExeTimed(exe, 1500, false).code;               
      check("超时被判失败而非退出码 0（假绿防线）", got === TIMEOUT_SENTINEL, `实际 ${got}`);
    }
  }
}

                                                       
{
                                                  
  const exe = path.join(TMP, "rev4.exe");
  const r = run(["-o", exe, path.join(SAMPLES, "rev4.fl")]);
  check("rev4 编译成功（int 装地址自动适配）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(exe);
    check("rev4 退出码 127（存满/读满/转手/符号扩展/地址链/地址差 7 项全对）", got === 127, `实际 ${got}`);
  }
                                            
  const negs = [
    ["间接 int 元素装地址被拒（4 字节装不下）", 'int main() { int a[4]; a[0] = "AB"; return 0; }\n', /装不进 4 字节/],
    ["结构体 int 字段装地址被拒", 'struct S { int f; }\nint main() { struct S s; s.f = "AB"; return 0; }\n', /装不进 4 字节/],
    ["未标记 int 当指针用被拒（会读到残渣）", "int main() { int n = 5; int *p = n; return *p; }\n", /指针目标只能接/],
    ["int 返回函数当指针用被拒（跨函数只有低 32 位）", "int f() { return 5; }\nint main() { int *q = f(); return *q; }\n", /指针目标只能接/],
                                                                      
    ["int 参与算术的地址链当指针用被拒（按 32 位算）", 'int main() { int s = 0; int *q = s + 8; return *q; }\n', /指针目标只能接/],
  ];
  negs.forEach(([name, src, re], i) => {
    const p = path.join(TMP, `t1neg${i}.fl`);
    fs.writeFileSync(p, src);
    const rr = run([p]);
    check(`T1 负例：${name}`, !rr.ok && re.test(rr.stderr || ""), (rr.stderr || "").split("\n")[1] || "");
  });
}

                                                  
                                                            
{
  const exe = path.join(TMP, "rev5.exe");
  const r = run(["-o", exe, path.join(SAMPLES, "rev5.fl")]);
  check("rev5 编译成功（地址链解引用宽度）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(exe);
    check("rev5 退出码 255（链上读 1 字节 + 链上写不踩邻居 8 项全对）", got === 255, `实际 ${got}`);
  }
}

                                                               
                                                                          
                                                                            
{
  fs.writeFileSync(path.join(TMP, "syn_d1.fl"), "int main() { int n = 7.5; return 0; }\n");
  let r = run([path.join(TMP, "syn_d1.fl")]);
  check("声明带初始化：int n = 7.5; 必须编译期报错（不能静默截断/漏位模式）",
    !r.ok && /不能把 double 赋给 int/.test(r.stderr || ""), (r.stderr || "").split("\n")[1] || "");

  fs.writeFileSync(path.join(TMP, "syn_d2.fl"), "int main() { char c = 2.5; return 0; }\n");
  r = run([path.join(TMP, "syn_d2.fl")]);
  check("声明带初始化：char c = 2.5; 同样必须报错（同一条路径）",
    !r.ok && /不能把 double 赋给 int/.test(r.stderr || ""), (r.stderr || "").split("\n")[1] || "");

                                              
  fs.writeFileSync(path.join(TMP, "syn_d3.fl"), "int main() { double d = 2; d = d + 1; return to_int(d); }\n");
  r = run(["-o", path.join(TMP, "syn_d3.exe"), path.join(TMP, "syn_d3.fl")]);
  check("反向不误伤：double d = 2; 仍自动提升（编译成功）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(path.join(TMP, "syn_d3.exe"));
    check("反向不误伤：to_int(d) = 3", got === 3, `实际 ${got}`);
  }
}

                                                  
                                                                                
                                                                             
{
  const exe = path.join(TMP, "loopctl1.exe");
  const r = run(["-o", exe, path.join(SAMPLES, "loopctl1.fl")]);
  check("loopctl1 编译成功（break/continue）", r.ok, r.stderr && r.stderr.trim().slice(0, 120));
  if (r.ok) {
    const got = runExe(exe);
    check("loopctl1 退出码 255（8 项位掩码全中；含 for 的 continue 走增量、嵌套只管最内层）",
      got === 255, `实际 ${got}`);
  }

                            
  fs.writeFileSync(path.join(TMP, "nb_break1.fl"), "int main() {\n  break;\n  return 0;\n}\n");
  let rr = run([path.join(TMP, "nb_break1.fl")]);
  check("负例：循环外 break 编译期报错", !rr.ok && /break 只能用在循环/.test(rr.stderr || ""),
    (rr.stderr || "").split("\n")[1] || "");

  fs.writeFileSync(path.join(TMP, "nb_cont1.fl"), "int f() {\n  continue;\n  return 0;\n}\nint main() { return f(); }\n");
  rr = run([path.join(TMP, "nb_cont1.fl")]);
  check("负例：循环外 continue 编译期报错", !rr.ok && /continue 只能用在循环里/.test(rr.stderr || ""),
    (rr.stderr || "").split("\n")[1] || "");

                                                         
  fs.writeFileSync(path.join(TMP, "for_cont.fl"),
    "int main() {\n  int s = 0;\n  int i = 0;\n  for (i = 0; i < 6; i = i + 1) {\n    if (i % 2 == 1) continue;\n    s = s + i;\n  }\n  return s;\n}\n");
  const r2 = run(["-o", path.join(TMP, "for_cont.exe"), path.join(TMP, "for_cont.fl")]);
  check("for 里 continue 编译成功", r2.ok, r2.stderr && r2.stderr.trim().slice(0, 120));
  if (r2.ok) {
    const got2 = runExe(path.join(TMP, "for_cont.exe"));                                  
    check("for 里 continue 先执行增量（退出码 6，不是死循环）", got2 === 6, `实际 ${got2}`);
  }
}

                                                         
                                                                               
{
  const checks = [
    ["dblret1", 127, "函数返回 double：直接返回 / int 自动提升 / 参与算术 / 作实参 / 返回值比较 / 隐式返回 0.0"],
    ["dblconst1", 127, "同一 double 常量出现多次：每处 movsd 的 disp 都要各自回填（曾静默读成 0.0）"],
  ];
  for (const [name, expect, note] of checks) {
    const exe = path.join(TMP, name + ".exe");
    const r = run(["-o", exe, path.join(SAMPLES, name + ".fl")]);
    check(`${name} 编译成功（${note}）`, r.ok, r.stderr && r.stderr.trim().slice(0, 140));
    if (r.ok) {
      const got = runExe(exe);
      check(`${name} 退出码 ${expect}（${note}）`, got === expect, `实际 ${got}`);
    }
  }

                                                 
  fs.writeFileSync(path.join(TMP, "nb_dblret1.fl"), "int f() { return 1.5; }\nint main() { return f(); }\n");
  let rr = run([path.join(TMP, "nb_dblret1.fl")]);
  check("负例：int 返回函数 return double → 编译期报错（不静默截断）",
    !rr.ok && /不能把 double 值 return 给 int 返回函数/.test(rr.stderr || ""),
    (rr.stderr || "").split("\n")[1] || "");

                                   
  fs.writeFileSync(path.join(TMP, "dblret_ok.fl"),
    "int f() { return to_int(1.5); }\nint main() { return f(); }\n");
  rr = run(["-o", path.join(TMP, "dblret_ok.exe"), path.join(TMP, "dblret_ok.fl")]);
  check("反向不误伤：return to_int(1.5) 编译成功", rr.ok, rr.stderr && rr.stderr.trim().slice(0, 120));
  if (rr.ok) {
    const got = runExe(path.join(TMP, "dblret_ok.exe"));
    check("反向不误伤：to_int(1.5) = 1", got === 1, `实际 ${got}`);
  }

                                                                            
                                                                         
                                                                         
  {
    const exe = path.join(TMP, "dblparam1.exe");
    const r = run(["-o", exe, path.join(SAMPLES, "dblparam1.fl")]);
    check("dblparam1 编译成功（double 形参：值走 XMM0-3，int 形参走 rcx/rdx/r8/r9）", r.ok,
      r.stderr && r.stderr.trim().slice(0, 140));
    if (r.ok) {
      const got = runExe(exe);
      check("dblparam1 退出码 255（8 项位掩码全中）", got === 255, `实际 ${got}`);
    }
  }

                                                  
                                                           
  fs.writeFileSync(path.join(TMP, "dblparam_fwd.fl"),
    "int main() { return to_int(half(5)); }\ndouble half(double x) { return x / 2.0; }\n");
  rr = run(["-o", path.join(TMP, "dblparam_fwd.exe"), path.join(TMP, "dblparam_fwd.fl")]);
  check("前向调用 double 形参函数：编译成功（预扫描记形参类型）", rr.ok,
    rr.stderr && rr.stderr.trim().slice(0, 140));
  if (rr.ok) {
    const got = runExe(path.join(TMP, "dblparam_fwd.exe"));
    check("前向调用：to_int(half(5)) = 2（形参真拿到 5，不是垃圾）", got === 2, `实际 ${got}`);
  }

                                                                       
                                                                                
                                                                   

                                                                   
  fs.writeFileSync(path.join(TMP, "nb_dblarg2.fl"),
    "int put(int x) { return x; }\nint main() { double d = 1.5; return put(d); }\n");
  rr = run([path.join(TMP, "nb_dblarg2.fl")]);
  check("负例：double 实参传给 int 形参 → 编译期报错（不静默截断）",
    !rr.ok && /这个形参是 int/.test(rr.stderr || ""), (rr.stderr || "").split("\n")[1] || "");

                                                            
                                                                   

                                                                          
                                                                           
}

                                                             
                                                    
                                                                 
{
  const cases = [
    ["nb_dbl_mod.fl", "int main() { double d = 4.0; d %= 2.0; return 0; }\n",
      /double 只支持 \+= -= \*= \//, "double 的 %= → 编译期报错（浮点无取模）"],
    ["nb_dbl_bit.fl", "int main() { double d = 4.0; d &= 2.0; return 0; }\n",
      /double 只支持 \+= -= \*= \//, "double 的 &= → 编译期报错（位运算只对整数）"],
    ["nb_int_dbladd.fl", "int main() { int n = 1; n += 1.5; return n; }\n",
      /不能把 double 赋给 int/, "int 左值复合赋值收 double 右值 → 编译期报错（不静默截断）"],
    ["nb_dbl_inc1.fl", "int main() { double d = 1.0; d++; return 0; }\n",
      /double 的 \+\+\/-- 暂不支持/, "double 变量 ++ → 编译期报错（否则走整数 32 位路径 = 静默错值）"],
    ["nb_dbl_inc2.fl", "int main() { double a[2]; a[0] = 1.0; a[0]++; return 0; }\n",
      /double 的 \+\+\/-- 暂不支持/, "double 数组元素 ++ → 编译期报错"],
    ["nb_dbl_inc3.fl", "struct S { double d; }\nint main() { struct S s; s.d = 1.0; --s.d; return 0; }\n",
      /double 的 \+\+\/-- 暂不支持/, "double 字段 -- → 编译期报错"],
                                                                
    ["nb_dblptr_intvar.fl", "int main() { int n = 0; double *p = n; return 0; }\n",
      /指针目标只能接/, "double* ← int 变量（32 位值当指针）→ 编译期报错"],
    ["nb_dblptr_val.fl", "int main() { double d = 1.5; double *p = d; return 0; }\n",
      /不能把 double 赋给 int|指针目标只能接/, "double* ← double 值（值不是地址）→ 编译期报错"],
    ["nb_dblref_intvar.fl", "int main() { int n = 3; double &r = n; return 0; }\n",
      /double 引用只能绑定 double 变量/, "double& 绑 int 变量（按 8 字节读会读到别的位型）→ 编译期报错"],
    ["nb_intref_dblvar.fl", "int main() { double d = 1.5; int &r = d; return 0; }\n",
      /int 引用不能绑定 double 变量/, "int& 绑 double 变量（按 32 位读错值）→ 编译期报错"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const r = run([path.join(TMP, name)]);
    check(`负例：${label}`, !r.ok && re.test(r.stderr || ""), (r.stderr || "").split("\n")[1] || "");
  }
}

                      
                                                  
                                                       
{
  const cases = [
    ["ng_dup.fl", "int g = 1;\nint g = 2;\nint main() { return g; }\n",
      /全局变量 'g' 重复声明/, "同名全局变量重复声明 → 编译期报错"],
    ["ng_nonconst.fl", "int n = 3;\nint g = n;\nint main() { return g; }\n",
      /初值必须是编译期常量/, "全局初值用变量（运行时才有值）→ 编译期报错"],
    ["ng_call_init.fl", "int f() { return 1; }\nint g = f();\nint main() { return g; }\n",
      /初值必须是编译期常量/, "全局初值用函数调用 → 编译期报错"],
    ["ng_fn_conflict.fl", "int f() { return 1; }\nint f = 2;\nint main() { return f; }\n",
      /与同名全局变量冲突/, "全局变量与同名函数冲突（函数在前）→ 编译期报错"],
                                                          
                                                                   
    ["ng_fn_conflict2.fl", "int f = 2;\nint f() { return 1; }\nint main() { return f; }\n",
      /与同名全局变量冲突/, "全局变量与同名函数冲突（变量在前，反序）→ 编译期报错"],
    ["ng_arr_len0.fl", "int a[0];\nint main() { return 0; }\n",
      /长度必须为正/, "全局数组长度为 0 → 编译期报错"],
    ["ng_arr_many.fl", "int a[2] = {1, 2, 3};\nint main() { return a[0]; }\n",
      /初值元素比声明长度多/, "全局数组初值元素多于声明长度 → 编译期报错（不静默丢弃）"],
                                               
                                                     
    ["ng_ptr_arr.fl", "int *gp[4];\nint main() { return 0; }\n",
      /指针全局不支持数组形式/, "指针全局写成数组形式 → 编译期明确报错"],
                                                                               
                                                      
                                                          
    ["ng_struct_init.fl", "struct S { int x; }\nstruct S g = {1};\nint main() { return g.x; }\n",
      /struct 全局变量暂不支持整体初始化/, "struct 全局带初值 → 编译期明确报错（只开 .bss 语义）"],
    ["ng_dbl_intinit.fl", "double gd = 1;\nint main() { return 0; }\n",
      /初值必须是浮点字面量/, "int 字面量当 double 全局初值 → 编译期报错（位型会读成 5e-324）"],
    ["ng_len_kw.fl", "int a[n];\nint main() { return 0; }\n",
      /长度必须是正整数常量/, "全局数组长度用变量 → 编译期报错（长度编译期就得定）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const r = run([path.join(TMP, name)]);
    check(`负例：${label}`, !r.ok && re.test(r.stderr || ""), (r.stderr || "").split("\n")[1] || "");
  }
}

                                                    
                                            
{
  const src = [
    "int buf[4];",
    "int *gp;",
    "char *gs;",
    "int main() {",
    "  gp = buf;",
    "  gp[1] = 7;",
    "  if (buf[1] != 7) { return 1; }",
    "  gp = buf + 8;",
    "  *gp = 9;",
    "  if (buf[2] != 9) { return 2; }",
    '  gs = "OK";',
    "  if (gs[0] != 79) { return 3; }",
    "  if (gs[1] != 75) { return 4; }",
    "  gp = buf;",
    "  if (gp != &buf[0]) { return 5; }",
    "  return 42;",
    "}",
    "",
  ].join("\n");
  const f = path.join(TMP, "pg_global_ptr.fl");
  fs.writeFileSync(f, src);
  const r = run([f]);
  if (!r.ok) {
    check("正例：全局指针可赋值/下标读写", false, (r.stderr || "").split("\n")[1] || "");
  } else {
    const exe = f.replace(/\.fl$/, ".exe");
    const code = runExe(exe);
    check("正例：全局指针可赋值/下标读写（决策 40 字节步进）", code === 42, "exit=" + code);
  }
}

                                 
                                                  
                                                                              
{
  const cases = [
    ["nt_dupcase.fl", "int main() { int n = 1; switch (n) { case 1: return 1; case 1: return 2; } return 0; }\n",
      /case 常量 1 重复/, "同一 case 常量写两次 → 编译期报错（先写的段永远选不中）"],
    ["nt_casevar.fl", "int main() { int n = 1; int k = 1; switch (n) { case k: return 1; } return 0; }\n",
      /case 标签必须是整型常量/, "case 用变量（值运行时才有）→ 编译期报错"],
    ["nt_caseexpr.fl", "int main() { int n = 1; switch (n) { case 1 + 1: return 2; } return 0; }\n",
      /case 只能跟一个\*\*整型常量\*\*/, "case 用表达式 → 编译期报错（编译期要按常量发比较）"],
    ["nt_beforecase.fl", "int main() { int n = 1; switch (n) { n = 5; case 1: return 1; } return 0; }\n",
      /之前的语句永远执行不到/, "case 之前的语句 → 编译期报错（不可达，不静默丢弃也不猜归属）"],
    ["nt_dupdefault.fl", "int main() { int n = 1; switch (n) { default: return 1; default: return 2; } return 0; }\n",
      /switch 里只能有一个 default/, "两个 default → 编译期报错"],
    ["nt_switch_cont.fl", "int main() { int n = 1; switch (n) { case 1: continue; } return 0; }\n",
      /continue 在 switch 里没有意义/, "switch 里的 continue 但没有外层循环 → 编译期报错（不猜跳哪里）"],
    ["nt_switch_dbl.fl", "int main() { double d = 1.0; switch (d) { case 1: return 1; } return 0; }\n",
      /switch 的条件不支持 double/, "switch 条件用 double → 编译期报错（浮点不能按位型判相等）"],
    ["nt_tern_mix.fl", "int main() { int x = 1; int *p = &x; return x ? p : 3; }\n",
      /三元两分支类型不一致/, "三元一支指针一支整数 → 编译期报错（不猜宽度，防 64 位地址被截断）"],
    ["nt_tern_ptrmix.fl",
      "int main() { int x = 1; char c = 'a'; int *p = &x; char *q = &c; return (x ? p : q) == p; }\n",
      /三元两分支的指针指向类型不一致/, "三元两支指针指向类型不同（int* / char*）→ 编译期报错"],
    ["nt_kw_var.fl", "int main() { int switch = 1; return switch; }\n",
      /不能作变量名/, "switch/case/default 已成关键字 → 不能再当变量名"],
    ["nt_tern_nocolon.fl", "int main() { int x = 1; return (x ? 1); }\n",
      /三元 \?: 缺少 ':'/, "三元少了 ':' → 编译期报错（不猜假分支）"],
    ["nt_switch_brace.fl", "int main() { int n = 1; switch (n) { case 1: return 1;\n",
      /switch 缺少右花括号/, "switch 缺右花括号 → 编译期报错"],
    ["nt_case_outside.fl", "int main() { case 1: return 1; }\n",
      /意外的关键字 'case'/, "case 出现在 switch 外 → 编译期报错（标签没有归属）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const r = run([path.join(TMP, name)]);
    check(`负例：${label}`, !r.ok && re.test(r.stderr || ""), (r.stderr || "").split("\n")[1] || "");
  }
}

                      
                                                   
                                    
{
  const cases = [
    ["nf_sig_mismatch.fl",
      "double half(double d) { return d / 2.0; }\nint main() { int (*fp)(int) = &half; return 0; }\n",
      /签名不一致/, "初始化时签名不一致（int(int) ← double(double)）→ 编译期报错"],
    ["nf_sig_assign.fl",
      "int dbl(int v) { return v + v; }\ndouble half(double d) { return d / 2.0; }\n"
      + "int main() { int (*fp)(int) = &dbl; fp = &half; return 0; }\n",
      /签名不一致/, "赋值时签名不一致 → 编译期报错"],
    ["nf_arity.fl",
      "int sub(int a, int b) { return a - b; }\nint main() { int (*f)(int, int) = &sub; return f(1); }\n",
      /需要 2 个实参/, "实参个数少于函数指针声明的形参 → 编译期报错"],
    ["nf_arity2.fl",
      "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = &dbl; return f(1, 2); }\n",
      /实参个数超过这个函数指针/, "实参个数多于函数指针声明的形参 → 编译期报错"],
    ["nf_dblarg.fl",
      "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = &dbl; return f(1.5); }\n",
      /这个形参是 int/, "double 实参传给 int 形参的函数指针 → 编译期报错（不静默截断）"],
    ["nf_cbparam_sig.fl",
      "double half(double d) { return d / 2.0; }\n"
      + "int apply(int (*cb)(int), int v) { return cb(v); }\n"
      + "int main() { return apply(&half, 3); }\n",
      /签名与形参不一致/, "传给函数指针形参的函数签名不对 → 编译期报错"],
    ["nf_cbparam_int.fl",
      "int apply(int (*cb)(int), int v) { return cb(v); }\nint main() { return apply(3, 1); }\n",
      /收的是函数指针/, "函数指针形参收到整数 → 编译期报错"],
    ["nf_bare_name.fl",
      "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = dbl; return 0; }\n",
      /需带括号调用/, "裸函数名当函数指针（不写 &）→ 编译期报错（FLINT 要求显式 &）"],
    ["nf_to_int.fl",
      "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = &dbl; int x = f; return x; }\n",
      /函数指针不能赋给非函数指针/, "函数指针赋给 int → 编译期报错（不静默截断地址）"],
    ["nf_deref.fl",
      "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = &dbl; return *f; }\n",
      /函数指针不能解引用/, "解引用函数指针 → 编译期报错（要调用请写 f(...)）"],
    ["nf_incr.fl",
      "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = &dbl; f++; return 0; }\n",
      /函数指针不支持 \+\+\/--/, "函数指针 ++ → 编译期报错（地址不能当整数算）"],
    ["nf_field.fl",
      "struct S { int (*cb)(int); }\nint main() { return 0; }\n",
      /结构体暂不支持函数指针字段/, "结构体里的函数指针字段 → 编译期明确报错（第一版边界）"],
    ["nf_array.fl",
      "int dbl(int v) { return v + v; }\nvoid run(int (*t[2])(int), int n) { }\nint main() { return 0; }\n",
      /函数指针数组作函数形参暂不支持/, "函数指针数组作形参 → 编译期明确报错（v2.6.0 边界；数组本身已支持，见上面 v2.6.0 正/负例块）"],
    ["nf_tern.fl",
      "int dbl(int v) { return v + v; }\nint triple(int v) { return v * 3; }\n"
      + "int main() { int (*a)(int) = &dbl; int (*b)(int) = &triple; int c = 1; int (*z)(int) = c ? a : b; return 0; }\n",
      /三元的函数指针分支暂不支持/, "三元里的函数指针 → 编译期报错（签名会丢）"],
    ["nf_print.fl",
      "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = &dbl; print([f]); return 0; }\n",
      /函数指针不能直接打印/, "打印函数指针 → 编译期报错（存的是代码地址）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const r = run([path.join(TMP, name)]);
    check(`负例：${label}`, !r.ok && re.test(r.stderr || ""), (r.stderr || "").split("\n")[1] || "");
  }
}

                                          
                                                     
                                                         
{
  const p17 = Array(17).fill("int").join(", ");
  const p16 = Array(16).fill("int").join(", ");
  fs.writeFileSync(path.join(TMP, "na_args17.fl"),
    `api kernel32 int GetTickCount(${p17});\nint main() { return 0; }\n`);
  const r17 = run([path.join(TMP, "na_args17.fl")]);
  check("负例：api 声明 17 个参数被拒（上限 16）",
    !r17.ok && /API 参数最多 16 个/.test(r17.stderr || ""), (r17.stderr || "").split("\n")[1] || "");

  fs.writeFileSync(path.join(TMP, "na_args16.fl"),
    `api kernel32 int GetTickCount(${p16});\nint main() { print(["ok\\n"]); return 0; }\n`);
  const r16 = run([path.join(TMP, "na_args16.fl")]);
  check("正侧：api 声明 16 个参数可编译（新上限就是 16）", r16.ok, (r16.stderr || "").trim().slice(0, 120));
}

                                      
                                                        
                                                         
                                                       
                                                
                                                 
{
  const SK = path.join(__dirname, "strict-samples");
  let mc = 0;
  const matrixCase = (label, src, want) => {
    const name = `mx${mc++}`;
    const f = path.join(TMP, `${name}.fl`);
    const exe = path.join(TMP, `${name}.exe`);
    fs.writeFileSync(f, src);
    const r = run(["-o", exe, f]);
    check(`矩阵 ${label}：编译通过`, r.ok, (r.stderr || "").trim().slice(0, 140));
    if (!r.ok) return;
    const got = runExe(exe);
    check(`矩阵 ${label}：退出码 ${want}`, got === want, `实际 ${got}`);
  };

                        
  const strictNeg = [
    ["neg-inttoptr.fl", "E-T1-INTTOPTR"],
    ["neg-uninit.fl", "E-STRICT-UNINIT"],
    ["neg-width-arg.fl", "E-STRICT-WIDTH"],
    ["neg-width-ret.fl", "E-STRICT-WIDTH"],
    ["neg-bounds-local.fl", "E-STRICT-BOUNDS"],
    ["neg-bounds-global.fl", "E-STRICT-BOUNDS"],
                                                              
                                                         
    ["neg-ptrstep.fl", "E-STRICT-PTRSTEP"],
  ];
                                                               
                                               
                                               
                                                                 
                                         
  const defaultClosed = {
    "neg-inttoptr.fl": "地址形参需要指针",
    "neg-width-arg.fl": "地址值不能装进 int 形参",
  };
  for (const [f, code] of strictNeg) {
    const src = path.join(SK, f);
    const rs = run(["-strict", "-o", path.join(TMP, `sn_${f}.exe`), src]);
    check(`-strict 负例：${f} 被拦下（${code}）`,
      !rs.ok && (rs.stderr || "").includes(code), (rs.stderr || "").split("\n")[1] || "");
    const rp = run(["-o", path.join(TMP, `sp_${f}.exe`), src]);
    const kw = defaultClosed[f];
    if (kw) {
      check(`v1.4.27 默认档硬错：${f} 不带开关也被拦（文案含「${kw}」）`,
        !rp.ok && (rp.stderr || "").includes(kw), (rp.stderr || "").trim().slice(0, 140));
    } else {
      check(`-strict 负例：${f} 不带开关照常编译（"默认静默"的定义）`,
        rp.ok, (rp.stderr || "").trim().slice(0, 140));
    }
  }
                                                                            
                                                                 
                                                                  
                                         
  const strictPos = ["pos-basic.fl", "pos-outparam.fl", "pos-mainptr.fl",
                     "pos-apiaddr.fl", "pos-t1int.fl", "pos-loopwrite.fl",
                     "pos-ptrstep-elem.fl", "pos-ptrstep-char.fl"];
  {
    const src = path.join(SK, "pos-share.fl");
    const rs = run(["-strict", "-o", path.join(TMP, "pp_share.exe"), src]);
    check("-strict 第五类例外：pos-share.fl 被拦下（share 头 *(a-8) = 决策 40 字节步进，真阳性）",
      !rs.ok && (rs.stderr || "").includes("E-STRICT-PTRSTEP"), (rs.stderr || "").trim().slice(0, 140));
  }
  for (const f of strictPos) {
    const src = path.join(SK, f);
    const pa = path.join(TMP, `q_${f}.exe`);
    const pb = path.join(TMP, `qt_${f}.exe`);
    const ra = run(["-o", pa, src]);
    const rb = run(["-strict", "-o", pb, src]);
    check(`-strict 正例：${f} 在 -strict 下无告警编译（不误报）`,
      ra.ok && rb.ok, (rb.stderr || "").trim().slice(0, 140));
    if (ra.ok && rb.ok) {
      const same = fs.readFileSync(pa).equals(fs.readFileSync(pb));
      check(`-strict 正例：${f} 开关开/关产物逐字节相同（诊断档不改产物）`, same);
    }
  }

                                                 
  const BIN = [["+", (a, b) => a + b], ["-", (a, b) => a - b], ["*", (a, b) => a * b],
               ["/", (a, b) => Math.trunc(a / b)], ["%", (a, b) => a % b],
               ["&", (a, b) => a & b], ["|", (a, b) => a | b], ["^", (a, b) => a ^ b],
               ["<<", (a, b) => a << b], [">>", (a, b) => a >> b]];
  for (const [op, fn] of BIN) {
    const want = fn(17, 5) & 255;
    matrixCase(`17 ${op} 5（变量,变量）`,
      `int main() { int a = 17; int b = 5; return (a ${op} b) & 255; }\n`, want);
    matrixCase(`17 ${op} 5（变量,常量）`,
      `int main() { int a = 17; return (a ${op} 5) & 255; }\n`, want);
    matrixCase(`17 ${op} 5（常量,常量）`,
      `int main() { return (17 ${op} 5) & 255; }\n`, want);
  }
                     
  matrixCase("3 ^^ 4", "int main() { return 3 ^^ 4; }\n", 81);
  matrixCase("2 ^^ 10", "int main() { return (2 ^^ 10) & 255; }\n", 1024 & 255);
  matrixCase("5 - 17（负数 & 255）", "int main() { return (5 - 17) & 255; }\n", (5 - 17) & 255);
  matrixCase("-17 取模 5", "int main() { return (-17 % 5) & 255; }\n", (-17 % 5) & 255);
  matrixCase("-17 整除 5（向零截断）", "int main() { return (-17 / 5) & 255; }\n", (Math.trunc(-17 / 5)) & 255);

                                  
  const CMP = [["==", (a, b) => a === b], ["!=", (a, b) => a !== b], ["<", (a, b) => a < b],
               ["<=", (a, b) => a <= b], [">", (a, b) => a > b], [">=", (a, b) => a >= b]];
  for (const [op, fn] of CMP) {
    matrixCase(`17 ${op} 5`, `int main() { return (17 ${op} 5) ? 1 : 0; }\n`, fn(17, 5) ? 1 : 0);
    matrixCase(`5 ${op} 17`, `int main() { return (5 ${op} 17) ? 1 : 0; }\n`, fn(5, 17) ? 1 : 0);
  }
  matrixCase("逻辑与 1&&0", "int main() { return (1 && 0) ? 1 : 0; }\n", 0);
  matrixCase("逻辑或 1||0", "int main() { return (1 || 0) ? 1 : 0; }\n", 1);
  matrixCase("逻辑非 !0", "int main() { return (!0) ? 1 : 0; }\n", 1);
  matrixCase("逻辑非 !5", "int main() { return (!5) ? 1 : 0; }\n", 0);
  matrixCase("短路求值（&& 右侧不求值）",
    "int main() { int c = 0; int r = (0 && (c = 1)); return c + r; }\n", 0);
  matrixCase("短路求值（|| 右侧不求值）",
    "int main() { int c = 0; int r = (1 || (c = 1)); return c + r; }\n", 1);
  const CMPD = [["+=", (a, b) => a + b], ["-=", (a, b) => a - b], ["*=", (a, b) => a * b],
                ["/=", (a, b) => Math.trunc(a / b)], ["%=", (a, b) => a % b],
                ["&=", (a, b) => a & b], ["|=", (a, b) => a | b], ["^=", (a, b) => a ^ b],
                ["<<=", (a, b) => a << b], [">>=", (a, b) => a >> b]];
  for (const [op, fn] of CMPD) {
    matrixCase(`a ${op} 5`, `int main() { int a = 17; a ${op} 5; return a & 255; }\n`, fn(17, 5) & 255);
  }
  matrixCase("后缀 x++ 值 = 旧", "int main() { int x = 5; int y = x++; return y * 10 + x; }\n", 56);
  matrixCase("前缀 ++x 值 = 新", "int main() { int x = 5; int y = ++x; return y * 10 + x; }\n", 66);
  matrixCase("后缀 x-- 值 = 旧", "int main() { int x = 5; int y = x--; return y * 10 + x; }\n", 54);
  matrixCase("前缀 --x 值 = 新", "int main() { int x = 5; int y = --x; return y * 10 + x; }\n", 44);

                
  matrixCase("while 累加 1..10",
    "int main() { int i = 1; int s = 0; while (i <= 10) { s = s + i; i = i + 1; } return s; }\n", 55);
  matrixCase("for 累加 1..100（&255）",
    "int main() { int s = 0; for (int i = 1; i <= 100; i = i + 1) { s = s + i; } return s & 255; }\n", 5050 & 255);
  matrixCase("嵌套 for 9 格",
    "int main() { int s = 0; for (int i = 1; i <= 3; i = i + 1) { for (int j = 1; j <= 3; j = j + 1) { s = s + i * j; } } return s; }\n", 36);
  matrixCase("break 跳出 while",
    "int main() { int i = 0; while (1) { i = i + 1; if (i == 7) break; } return i; }\n", 7);
  matrixCase("continue 跳过偶数",
    "int main() { int s = 0; for (int i = 1; i <= 9; i = i + 1) { if (i % 2 == 0) continue; s = s + i; } return s; }\n", 25);
  matrixCase("switch fallthrough",
    "int main() { int r = 0; switch (2) { case 1: r = 1; case 2: r = 2; case 3: r = 3; break; default: r = 9; } return r; }\n", 3);
  matrixCase("switch default", "int main() { int r = 0; switch (7) { case 1: r = 1; break; default: r = 9; } return r; }\n", 9);
  matrixCase("if/else 链",
    "int main() { int x = 7; if (x < 3) { return 1; } else if (x < 6) { return 2; } else { return 3; } }\n", 3);
  matrixCase("嵌套三元",
    "int main() { int x = 5; return (x > 3 ? (x > 4 ? 41 : 42) : 43); }\n", 41);
  matrixCase("递归 fact(5)",
    "int fact(int n) { if (n <= 1) { return 1; } return n * fact(n - 1); }\nint main() { return fact(5); }\n", 120);

                      
  matrixCase("数组写读", "int main() { int a[4]; a[2] = 7; return a[2]; }\n", 7);
  matrixCase("数组求和",
    "int main() { int a[5]; a[0]=1; a[1]=2; a[2]=3; a[3]=4; a[4]=5; int s=0; for (int i=0;i<5;i=i+1){ s=s+a[i]; } return s; }\n", 15);
  matrixCase("指针解引用写",
    "int main() { int x = 9; int *p = &x; *p = 12; return x; }\n", 12);
  matrixCase("struct 字段读写（int+char）",
    "struct S { int n; char c; }\nint main() { struct S s; s.n = 300; s.c = 65; return (s.n + s.c) & 255; }\n", (300 + 65) & 255);
  matrixCase("struct 数组字段",
    "struct S { int buf[3]; }\nint main() { struct S s; s.buf[1] = 5; return s.buf[1]; }\n", 5);
                                                                      
  matrixCase("struct 数组写读",
    "struct S { int n; int m; }\nint main() { struct S a[3]; a[1].n = 7; a[2].m = 5; return a[1].n + a[2].m; }\n", 12);
  matrixCase("struct 数组循环填读（12B 元素 = 16B 步长）",
    "struct S { int x; int y; int z; }\nint main() { struct S a[4]; int s = 0;"
    + " for (int i = 0; i < 4; i = i + 1) { a[i].z = i * 2; }"
    + " for (int i = 0; i < 4; i = i + 1) { s = s + a[i].z; } return s; }\n", 12);
  matrixCase("struct 指针形参 p->n",
    "struct S { int n; }\nint get(struct S *p) { return p->n; }\nint main() { struct S s; s.n = 33; return get(&s); }\n", 33);
  matrixCase("char 数组逐字节",
    "int main() { char b[4]; b[0] = 65; b[1] = 66; return b[0] + b[1]; }\n", 131);
  matrixCase("全局 int 变量",
    "int g = 7;\nint main() { g = g + 1; return g; }\n", 8);
  matrixCase("全局 int 数组初值",
    "int g[3] = {1, 2, 3};\nint main() { return g[0] + g[1] + g[2]; }\n", 6);
  matrixCase("全局 char 数组初值",
    "char s[4] = {70, 76, 78, 84};\nint main() { return (s[0] + s[1] + s[2] + s[3]) & 255; }\n", 308 & 255);
  matrixCase("全局 double 变量",
    "double d = 2.5;\nint main() { return to_int(d * 2.0); }\n", 5);
  matrixCase("全局数组运行时累加",
    "int g[4];\nint main() { for (int i = 0; i < 4; i = i + 1) { g[i] = i * 2; } return g[3]; }\n", 6);

                 
  matrixCase("函数指针间接调用",
    "int dbl(int v) { return v + v; }\nint main() { int (*f)(int) = &dbl; return f(6); }\n", 12);
  matrixCase("引用形参 swap",
    "void swap(int &a, int &b) { int t = a; a = b; b = t; }\nint main() { int x = 3; int y = 9; swap(x, y); return x * 10 + y; }\n", 93);
  matrixCase("4 个形参",
    "int add4(int a, int b, int c, int d) { return a + b + c + d; }\nint main() { return add4(1, 2, 3, 4); }\n", 10);
  matrixCase("指针 out 形参",
    "void set(int *p) { *p = 44; }\nint main() { int v = 0; set(&v); return v; }\n", 44);
  matrixCase("嵌套调用做实参",
    "int dbl(int v) { return v + v; }\nint add4(int a, int b, int c, int d) { return a + b + c + d; }\nint main() { return add4(dbl(1), 2, 3, 4); }\n", 11);
  matrixCase("void 函数 + 全局副作用",
    "int g = 0;\nvoid bump() { g = g + 5; }\nint main() { bump(); bump(); return g; }\n", 10);
  matrixCase("char 返回截断到 0..255",
    "char cr() { return 300; }\nint main() { return cr(); }\n", 300 & 255);
  matrixCase("前向调用（先调用后定义）",
    "int main() { return later(5); }\nint later(int v) { return v + 1; }\n", 6);

                      
  matrixCase("double 加法 + to_int", "int main() { return to_int(7.5 + 2.5); }\n", 10);
  matrixCase("double 乘除", "int main() { return to_int(1.0 / 4.0 * 8.0); }\n", 2);
  matrixCase("double 比较", "int main() { double d = 3.5; return (d > 3.0) ? 1 : 0; }\n", 1);
  matrixCase("double 形参", "int f(double d) { return to_int(d * 2.0); }\nint main() { return f(3.5); }\n", 7);
  matrixCase("int→double 自动提升",
    "int main() { double d = 3.0; int n = 2; return to_int(d * n); }\n", 6);
  matrixCase("double 数组元素",
    "int main() { double a[2]; a[0] = 1.5; a[1] = 2.5; return to_int(a[0] + a[1]); }\n", 4);
  matrixCase("double struct 字段",
    "struct S { double d; }\nint main() { struct S s; s.d = 2.25; return to_int(s.d * 4.0); }\n", 9);
  matrixCase("double 负数截断（向零）",
    "int main() { return to_int(-2.5); }\n", -2);

  console.log(`矩阵与 -strict 家族合计 ${mc} 个编译样本`);
}

                                           
{
  const cases = [
    ["try_bad_lhs.fl", "int main() { int e = 0; int a[2]; try a[0] = e; return 0; }\n",
      /左值只能是单个变量/, "左值是数组元素 → 编译期硬错（展开会把它求值两次）"],
    ["try_bad_void.fl", "void f() { int e = 0; try e = 1; }\nint main() { return 0; }\n",
      /void 函数里不能用 try/, "void 函数 → 编译期硬错（没有返回值可带错误码）"],
    ["try_bad_ret.fl", "int *f() { int e = 0; try e = 1; return 0; }\nint main() { return 0; }\n",
      /只能用在返回 int 的函数/, "返回指针的函数 → 编译期硬错（错误码约定是 int）"],
    ["try_bad_undecl.fl", "int main() { try zz = 1; return 0; }\n",
      /未声明/, "目标变量未声明 → 编译期硬错"],
    ["try_bad_64.fl", "int main() { int_64 e = 0; try e = 1; return 0; }\n",
      /32 位整数/, "64 位目标变量 → 编译期硬错（return 给 int 函数会静默截断）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const rr = run([path.join(TMP, name)]);
    check(`try 负例：${label}`, !rr.ok && re.test(rr.stderr || ""),
      (rr.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
  }
}

                                             
                                                                 
                                                         
                                                                         
                                                                 
compileCases.push(
  ["starr1.fl", 42],
);

                                           
                                                  
                                                                    
{
  const cases = [
    ["starr_bad_len0.fl", "struct S { int n; }\nint main() { struct S a[0]; return 0; }\n",
      /struct 数组长度须为正数/, "长度 0 → 编译期硬错"],
    ["starr_bad_lenvar.fl", "struct S { int n; }\nint main() { int n = 3; struct S a[n]; return 0; }\n",
      /struct 数组长度须为数字常量/, "非常量长度 → 编译期硬错（帧槽必须在编译期算死）"],
    ["starr_bad_scalar.fl", "struct S { int n; }\nint main() { struct S s; s[0].n = 1; return 0; }\n",
      /不是数组，不能下标/, "标量 struct 下标 → 编译期硬错（文案点名「不是数组」）"],
    ["starr_bad_init.fl", "struct S { int n; }\nint main() { struct S a[2] = 1; return 0; }\n",
      /struct 数组暂不支持整体初始化/, "struct 数组整体初始化 → 编译期硬错"],
    ["starr_bad_assign.fl", "struct S { int n; }\nint main() { struct S a[2]; struct S b; a[0] = b; return 0; }\n",
      /赋值左边必须是变量或/, "元素整体赋值 → 编译期硬错（struct 没有整体值语义）"],
    ["starr_bad_method.fl", "struct S { int n; }\nint S_go(struct S *p) { return p->n; }\n"
      + "int main() { struct S a[2]; a[0].n = 1; return a[0].go(); }\n",
      /方法调用点糖暂不支持/, "元素上的方法调用点糖 → 编译期硬错（手写 S_go(&a[0]) 等价）"],
  ];
  for (const [name, src, re, label] of cases) {
    fs.writeFileSync(path.join(TMP, name), src);
    const rr = run([path.join(TMP, name)]);
    check(`struct 数组负例：${label}`, !rr.ok && re.test(rr.stderr || ""),
      (rr.stderr || "").split("\n").slice(1, 3).join(" ").slice(0, 160));
  }
                                                     
  const sbo = path.join(TMP, "starr_oob.fl");
  const sbs = path.join(TMP, "starr_oob.s.exe");
  fs.writeFileSync(sbo, "struct S { int n; }\nint main() { struct S a[2]; a[2].n = 1; return a[0].n; }\n");
  const rs1 = run(["-strict", "-o", sbs, sbo]);
  check("struct 数组负例：-strict 常量下标越界被拦（E-STRICT-BOUNDS）",
    !rs1.ok && /E-STRICT-BOUNDS/.test(rs1.stderr || ""), (rs1.stderr || "").trim().slice(0, 160));
  const rs0 = run(["-o", path.join(TMP, "starr_oob.exe"), sbo]);
  check("struct 数组负例：不带 -strict 时同一文件照常编译（「默认静默」的定义）", rs0.ok,
    (rs0.stderr || "").trim().slice(0, 160));
}

                                              
                                                             
{
  const rf = path.join(TMP, "runflag.fl");
  fs.writeFileSync(rf, "int main() { return 7; }\n");
  const r = run(["-run", "-o", path.join(TMP, "runflag.exe"), rf]);
  check("hlc -run：退出码 = 程序退出码", !r.ok && r.code === 7,
    (r.stderr || "").trim().slice(0, 160));
  const bad = path.join(TMP, "runflag_bad.fl");
  fs.writeFileSync(bad, "int main() { return 0 }\n");
  const rb = run(["-run", "-o", path.join(TMP, "runflag_bad.exe"), bad]);
  check("hlc -run：编译失败不运行（退 1）", !rb.ok && rb.code === 1 && /编译错误/.test(rb.stderr || ""),
    (rb.stderr || "").trim().slice(0, 160));
  const rd = run(["-o", path.join(TMP, "runflag2.exe"), rf]);
  check("hlc 默认档不运行（退 0）", rd.ok, (rd.stderr || "").trim().slice(0, 160));
}

                                                                  
{
  const l = path.join(TMP, "subcmd.fl");
  fs.writeFileSync(l, "int main() { return 5; }\n");
  const r1 = runIn(TMP, ["build", "subcmd.fl"]);
  check("hlc build：产物进 build\\ 目录",
    r1.ok && fs.existsSync(path.join(TMP, "build", "subcmd.exe")),
    (r1.stderr || "").trim().slice(0, 160));
  const r2 = runIn(TMP, ["run", "subcmd.fl"]);
  check("hlc run：返回程序退出码", !r2.ok && r2.code === 5,
    (r2.stderr || "").trim().slice(0, 160));
}

                                          
                                                    
{
  const src = path.join(__dirname, "facts", "f117_base64.fl");
  const exe = path.join(TMP, "f117_base64.exe");
  const r = run(["-o", exe, src]);
  check("base64 编解码探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("base64 编解码探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                   
                                                  
{
  const src = path.join(__dirname, "facts", "f116_time.fl");
  const exe = path.join(TMP, "f116_time.exe");
  const r = run(["-o", exe, src]);
  check("time 时间探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("time 时间探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                  
                                                  
{
  const src = path.join(__dirname, "facts", "f118_rand.fl");
  const exe = path.join(TMP, "f118_rand.exe");
  const r = run(["-o", exe, src]);
  check("rand 随机数探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("rand 随机数探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                         
                                                 
{
  const src = path.join(__dirname, "facts", "f119_env.fl");
  const exe = path.join(TMP, "f119_env.exe");
  const r = run(["-o", exe, src]);
  check("env 环境变量探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("env 环境变量探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                 
                                                  
{
  const src = path.join(__dirname, "facts", "f120_hash.fl");
  const exe = path.join(TMP, "f120_hash.exe");
  const r = run(["-o", exe, src]);
  check("hash 摘要探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("hash 摘要探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                     
                                                   
{
  const src = path.join(__dirname, "facts", "f121_crc32.fl");
  const exe = path.join(TMP, "f121_crc32.exe");
  const r = run(["-o", exe, src]);
  check("crc32 校验探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("crc32 校验探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                   
                                                  
{
  const src = path.join(__dirname, "facts", "f122_path.fl");
  const exe = path.join(TMP, "f122_path.exe");
  const r = run(["-o", exe, src]);
  check("path 路径探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("path 路径探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                             
                                                 
{
  const src = path.join(__dirname, "facts", "f124_utf.fl");
  const exe = path.join(TMP, "f124_utf.exe");
  const r = run(["-o", exe, src]);
  check("utf 编码转换探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("utf 编码转换探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                     
                                                 
{
  const src = path.join(__dirname, "facts", "f125_bmp.fl");
  const exe = path.join(TMP, "f125_bmp.exe");
  const r = run(["-o", exe, src]);
  check("image BMP 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("image BMP 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                        
                                                 
{
  const src = path.join(__dirname, "facts", "f123_sys.fl");
  const exe = path.join(TMP, "f123_sys.exe");
  const r = run(["-o", exe, src]);
  check("sys 目录/剪贴板探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("sys 目录/剪贴板探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                              
                                                 
{
  const src = path.join(__dirname, "facts", "f126_reg.fl");
  const exe = path.join(TMP, "f126_reg.exe");
  const r = run(["-o", exe, src]);
  check("sys 注册表探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("sys 注册表探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                    
                                                                          
{
  const src = path.join(__dirname, "facts", "f127_tcp.fl");
  const exe = path.join(TMP, "f127_tcp.exe");
  const r = run(["-o", exe, src]);
  check("net TCP 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("net TCP 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                               
                                                  
{
  const src = path.join(__dirname, "facts", "f128_proc.fl");
  const exe = path.join(TMP, "f128_proc.exe");
  const r = run(["-o", exe, src]);
  check("sys 进程探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("sys 进程探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                             
                                                  
{
  const src = path.join(__dirname, "facts", "f130_http.fl");
  const exe = path.join(TMP, "f130_http.exe");
  const r = run(["-o", exe, src]);
  check("http POST/解析探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("http POST/解析探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                       
                                                 
{
  const src = path.join(__dirname, "facts", "f129_udp.fl");
  const exe = path.join(TMP, "f129_udp.exe");
  const r = run(["-o", exe, src]);
  check("net UDP/DNS 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("net UDP/DNS 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                             
                                                   
{
  const src = path.join(__dirname, "facts", "f134_https.fl");
  const exe = path.join(TMP, "f134_https.exe");
  const r = run(["-o", exe, src]);
  check("http HTTPS 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("http HTTPS 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                                
                                                                                      
{
  const src = path.join(__dirname, "facts", "f135_both.fl");
  const exe = path.join(TMP, "f135_both.exe");
  const r = run(["-o", exe, src]);
  check("http+net 同单元探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("http+net 同单元探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                           
                                                  
{
  const src = path.join(__dirname, "facts", "f131_sys3.fl");
  const exe = path.join(TMP, "f131_sys3.exe");
  const r = run(["-o", exe, src]);
  check("sys 递归删/文件时间探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("sys 递归删/文件时间探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                        
                                                  
{
  const src = path.join(__dirname, "facts", "f132_json.fl");
  const exe = path.join(TMP, "f132_json.exe");
  const r = run(["-o", exe, src]);
  check("json 解析探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("json 解析探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                        
                                                 
{
  const src = path.join(__dirname, "facts", "f133_png.fl");
  const exe = path.join(TMP, "f133_png.exe");
  const r = run(["-o", exe, src]);
  check("image PNG 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("image PNG 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                          
                                                    
                                                                      
                                                    
                                                    
{
  const src = path.join(__dirname, "facts", "f136_sizeof.fl");
  const exe = path.join(TMP, "f136_sizeof.exe");
  const r = run(["-o", exe, src]);
  check("sizeof 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("sizeof 探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                               
                                                     
                                                                       
                                                                 
{
  const src = path.join(__dirname, "facts", "f137_api_i64.fl");
  const exe = path.join(TMP, "f137_api_i64.exe");
  const r = run(["-o", exe, src]);
  check("api 64 位通道探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("api 64 位通道探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                              
                                                       
                                                          
                                                                
                                                 
                                                 
                                                                  
{
  const src = path.join(__dirname, "facts", "f138_fmath.fl");
  const exe = path.join(TMP, "f138_fmath.exe");
  const r = run(["-o", exe, src]);
  check("fmath 精度探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("fmath 精度探针：34 项容差内（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                                               
                                                  
                                                            
                                      
                                        
                                                          
{
  const src = path.join(__dirname, "facts", "f139_persp.fl");
  const exe = path.join(TMP, "f139_persp.exe");
  const r = run(["-o", exe, src]);
  check("persp 2.5D 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("persp 2.5D 探针：31 项全过（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                                    
                                                 
                                                     
                                                     
                                                  
{
  const src = path.join(__dirname, "facts", "f140_vecfx.fl");
  const exe = path.join(TMP, "f140_vecfx.exe");
  const r = run(["-o", exe, src]);
  check("vecfx 矢量层探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("vecfx 矢量层探针：9 项全过（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                                          
                                              
                                    
                                                       
                                     
                                                  
{
  const src = path.join(__dirname, "facts", "f141_vg.fl");
  const exe = path.join(TMP, "f141_vg.exe");
  const r = run(["-o", exe, src]);
  check("vg 矢量填充探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("vg 矢量填充探针：6 项全过（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                          
                                                   
                                           
                                            
                                        
                                                  
{
  const src = path.join(__dirname, "facts", "f142_compose.fl");
  const exe = path.join(TMP, "f142_compose.exe");
  const r = run(["-o", exe, src]);
  check("compose 双分辨率探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("compose 双分辨率探针：9 项全过（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                             
                                                         
                                                  
                                               
                                                                        
                            
{
  const src = path.join(__dirname, "facts", "f143_m7_selfcall.fl");
  const exe = path.join(TMP, "f143_m7_selfcall.exe");
  const r = run(["-o", exe, src]);
  check("M7 自反调用融合探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("M7 自反调用融合探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                            
                                                        
                                                                
                                                              
                                           
{
  const src = path.join(__dirname, "facts", "f144_loop_carry.fl");
  const exe = path.join(TMP, "f144_loop_carry.exe");
  const r = run(["-o", exe, src]);
  check("循环携带变量探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("循环携带变量探针：8 位掩码全亮", res.code === 42, `实际 ${res.code}`);
  }
}

                                                                               
                                                         
                                                                          
                                                              
                                                            
                                                           
                                                                  
                                      
                                                          
{
  const src = path.join(__dirname, "facts", "f147_exp_log.fl");
  const exe = path.join(TMP, "f147_exp_log.exe");
  const r = run(["-o", exe, src]);
  check("exp/log/pow/atan2 精度探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("exp/log/pow/atan2 精度探针：56 项容差内（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                                 
                                                       
                                                                         
                                                                     
                                                               
                                                          
                                                  
{
  const src = path.join(__dirname, "facts", "f148_api_ptr_arg.fl");
  const exe = path.join(TMP, "f148_api_ptr_arg.exe");
  const r = run(["-o", exe, src]);
  check("api 指针实参探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("api 指针实参探针：int 形参不截断（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                              
                                                
                                                     
                                                   
                                                    
                                                       
                                                                          
{
  const src = path.join(__dirname, "facts", "f149_svc2.fl");
  const exe = path.join(TMP, "f149_svc2.exe");
  const r = run(["-o", exe, src]);
  check("IDE 服务层 v2 探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("IDE 服务层 v2 探针：六组数据源全对（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                          
                                                         
                                                        
                                                       
                                                               
                                                      
                                                         
                                                 
                           
{
  const src = path.join(__dirname, "facts", "f150_movabs_window.fl");
  const exe = path.join(TMP, "f150_movabs_window.exe");
  const r = run(["-o", exe, src]);
  check("镜像窗口大立即数：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("镜像窗口大立即数：8 组边界值全对（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                    
                                                                                                    
                                                                                   
                                                            
                                             
{
  const fixtureDir = path.join(__dirname, "..", "tmp", "flsvc");
  fs.mkdirSync(fixtureDir, { recursive: true });
  fs.writeFileSync(path.join(fixtureDir, "t_good.fl"), "int main() { return 42; }");
  fs.writeFileSync(path.join(fixtureDir, "t_bad.fl"), "int main()\n{\n  y = 1;\n  return 0;\n}");
  const src = path.join(__dirname, "..", "apps", "ide", "main.fl");
  const exe = path.join(TMP, "ide6.exe");
  const r = run(["-o", exe, src]);
  check("IDE 文件树：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const a = runExeArgsOut(exe, ["-filetest"]);
    check("IDE 文件树：扫真目录（退 42）", a.code === 42, `实际 ${a.code}`);
    const b = runExeArgsOut(exe, ["-treetest"]);
    check("IDE 文件树：建树不撞 511 上限（退 42）", b.code === 42, `实际 ${b.code}`);
                                                          
                                                      
                                                                
                                                                      
    const c = runExeArgsOut(exe, ["-opentest"]);
    check("IDE 文件树：树节点→路径→真读盘（退 42）", c.code === 42, `实际 ${c.code}`);
  }
}

                                                    
                                                                 
                                                               
                                             
                                       
                                                                   
                                                               
{
  const src = path.join(__dirname, "facts", "f151_tui.fl");
  const exe = path.join(TMP, "f151_tui.exe");
  const r = run(["-o", exe, src]);
  check("TUI 库：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("TUI 库：差分与列宽契约全对（退 42）", res.code === 42, `实际 ${res.code}`);
  }
}

                                                                 
                                                    
                                        
           
                                                       
                                                           
                                                           
{
  const src = path.join(__dirname, "..", "apps", "tui", "main.fl");
  const exe = path.join(TMP, "tui.exe");
  const r = run(["-o", exe, src]);
  check("tui：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const st = runExeArgsOut(exe, ["-selftest"]);
    check("tui：六栏自检（退 42）", st.code === 42, `实际 ${st.code}`);

                                                                        
    const statPath = path.join(TMP, "tui_stat_sample.fl");
    fs.writeFileSync(statPath, "// comment\n\nint main()\n{\n  return 0;\n}\n");
    const stat = runExeArgsOut(exe, ["stat", statPath]);
    check("tui stat：空行 1", stat.out.includes("空行    1"), stat.out.slice(0, 160));
    check("tui stat：注释行 1", stat.out.includes("注释行  1"), stat.out.slice(0, 160));

                                           
    const find = runExeArgsOut(exe, ["find", "svc_tsv_at", path.join(__dirname, "..", "lib")]);
    check("tui find：命中 lib/flsvc.fl 且带行号", /lib\/flsvc\.fl:\d+:/.test(find.out), find.out.slice(0, 200));

                            
    const badPath = path.join(TMP, "flt_bad_sample.fl");
    fs.writeFileSync(badPath, "int main()\n{\n  y = 1;\n  return 0;\n}\n");
    const err = runExeArgsOut(exe, ["err", badPath]);
    check("tui err：坏样本退 1", err.code === 1, `实际 ${err.code}`);
    check("tui err：报位置 3:3", err.out.includes("3:3"), err.out.slice(0, 200));
    check("tui err：诊断码与修法同现", err.out.includes("E-SEM-") && err.out.includes("fix"), err.out.slice(0, 300));

                                
    const usage = runExeArgsOut(exe, []);
    check("tui：管道下无参数退 2（不进交互）", usage.code === 2, `实际 ${usage.code}`);
    const miss = runExeArgsOut(exe, ["find", "zzz_no_such_token_xyz", path.join(__dirname, "..", "lib")]);
    check("tui find：无命中退 1", miss.code === 1, `实际 ${miss.code}`);

                                                
                                                
    const d1 = runExeArgsOut(exe, ["-dump", "1"]);
    check("tui -dump 1：主菜单露出功能项", d1.out.includes("选择文件") && d1.out.includes("反汇编"), d1.out.slice(-300));
    const d2 = runExeArgsOut(exe, ["-dump", "2"]);
    check("tui -dump 2：文件清单列出真路径", d2.out.includes("apps/"), d2.out.slice(-300));
    const d3 = runExeArgsOut(exe, ["-dump", "3", "ide/main.fl"]);
    check("tui -dump 3：代码画面出行号", d3.out.includes("\u001b[") && /\d/.test(d3.out), d3.out.slice(-300));
    const d4 = runExeArgsOut(exe, ["-dump", "4", "ide/main.fl"]);
    check("tui -dump 4：符号画面出种类标签", /(fn|var|api)/.test(d4.out), d4.out.slice(-300));
    const d6 = runExeArgsOut(exe, ["-dump", "6", "apps/tui/main.fl"]);
    check("tui -dump 6：反汇编画面出真 va", d6.out.includes("0x14"), d6.out.slice(-300));
    const d7 = runExeArgsOut(exe, ["-dump", "7", "apps/tui/main.fl"]);
    check("tui -dump 7：帧表画面出函数数", d7.out.includes("函数数"), d7.out.slice(-300));
  }
}

                                                                      
                                                            
                                                          
                                                     
                                     
                                         
                                       
{
  const src = path.join(__dirname, "..", "apps", "flt", "main.fl");
  const exe = path.join(TMP, "flt_cmd.exe");
  const r = run(["-o", exe, src]);
  check("flt：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const usageOut = runExeArgsOut(exe, []);
    check("flt：无参数退 2 且打用法（不进交互）",
          usageOut.code === 2 && usageOut.out.includes("flt list"), `实际 ${usageOut.code}`);
    const unknown = runExeArgsOut(exe, ["zzz"]);
    check("flt：未知命令退 2", unknown.code === 2, `实际 ${unknown.code}`);

                                                      
    const txt = fs.readFileSync(src, "utf8");
    let blank = 0;
    let cmt = 0;
    for (const ln of txt.split("\n")) {
      const t = ln.replace(/^\s+/, "").replace(/\r$/, "");
      if (t === "") blank++; else if (t.startsWith("//")) cmt++;
    }
    const statOut = runExeArgsOut(exe, ["stat", src]);
    check(`flt stat：空行 ${blank}`, statOut.out.includes(`空行    ${blank}`), statOut.out.slice(0, 160));
    check(`flt stat：注释行 ${cmt}`, statOut.out.includes(`注释行  ${cmt}`), statOut.out.slice(0, 160));

                                              
    const bad = path.join(TMP, "flt_bad2.fl");
    fs.writeFileSync(bad, "int main()\n{\n  y = 1;\n  return 0;\n}\n");
    const errOut = runExeArgsOut(exe, ["err", bad]);
    check("flt err：坏样本退 1", errOut.code === 1, `实际 ${errOut.code}`);
    check("flt err：位置 3:3 + 诊断码 + 修法",
          errOut.out.includes("3:3") && errOut.out.includes("E-SEM-") && errOut.out.includes("fix"),
          errOut.out.slice(0, 300));

                                                       
    const good = path.join(TMP, "flt_good2.fl");
    fs.writeFileSync(good, "int main() { return 7; }\n");
    const disOk = runExeArgsOut(exe, ["dis", good]);
    check("flt dis：可编源退 0 且记录数非 0",
          disOk.code === 0 && /\d+ 条记录/.test(disOk.out) && !disOk.out.includes("0 条记录"),
          `退 ${disOk.code}｜${disOk.out.slice(0, 200)}`);
    const disBad = runExeArgsOut(exe, ["dis", bad]);
    check("flt dis：编译失败退 4 且说明原因",
          disBad.code === 4 && disBad.out.includes("原因"), `退 ${disBad.code}｜${disBad.out.slice(0, 200)}`);
    const dbgBad = runExeArgsOut(exe, ["dbg", bad]);
    check("flt dbg：编译失败退 4 且说明原因",
          dbgBad.code === 4 && dbgBad.out.includes("原因"), `退 ${dbgBad.code}｜${dbgBad.out.slice(0, 200)}`);

                                    
    const p42 = path.join(TMP, "flt_p42.fl");
    fs.writeFileSync(p42, "int main() { return 42; }\n");
    const pr = runExeArgsOut(exe, ["probe", p42]);
    check("flt probe：透传程序退出码 42", pr.code === 42, `实际 ${pr.code}｜${pr.out.slice(0, 200)}`);
    const pb = runExeArgsOut(exe, ["probe", bad]);
    check("flt probe：编译失败退 4 且打 COMPILE FAIL",
          pb.code === 4 && pb.out.includes("COMPILE FAIL"), `退 ${pb.code}｜${pb.out.slice(0, 200)}`);
  }
}

                                                                          
                                                            
                                                               
                                                             
                                                                                    
                                                                                       
{
  const src = path.join(__dirname, "facts", "f152_flgui_widgets2.fl");
  const exe = path.join(TMP, "f152_widgets2.exe");
  const r = run(["-o", exe, src]);
  check("f152 flgui 第二批控件：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("f152：14 位判据全亮退 42", res.code === 42, `实际 ${res.code}｜${res.out.slice(0, 200)}`);
    const negSrc = path.join(TMP, "f152_neg.fl");
    fs.writeFileSync(negSrc, fs.readFileSync(src, "utf8").replace("!= 250", "!= 251"));
    const negExe = path.join(TMP, "f152_neg.exe");
    run(["-o", negExe, negSrc]);
    if (fs.existsSync(negExe)) {
      const neg = runExeOut(negExe);
      check("f152 负例：改错一条期望必须变红（判据有效性）", neg.code === 2, `实际 ${neg.code}`);
    }
  }
}

                                                                                             
                                                   
                                                                               
                                                                                                
                                   
                                    
                                                         
                                                                                   
                                                                                  
{
  const src = path.join(__dirname, "facts", "f153_numlib.fl");
  const exe = path.join(TMP, "f153_numlib.exe");
  const r = run(["-o", exe, src]);
  check("f153 num_lib 数值文本探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("f153：8 位判据全亮退 42", res.code === 42, `实际 ${res.code}｜${res.out.slice(0, 200)}`);
    const negSrc = path.join(TMP, "f153_neg.fl");
    fs.writeFileSync(negSrc, fs.readFileSync(src, "utf8").replace("!= 255", "!= 254"));
    const negExe = path.join(TMP, "f153_neg.exe");
    run(["-o", negExe, negSrc]);
    if (fs.existsSync(negExe)) {
      const neg = runExeOut(negExe);
      check("f153 负例：改错一条期望必须变红（判据有效性）", neg.code === 255, `实际 ${neg.code}`);
    }
  }
}

                                                                                      
                                                   
                                                                     
                                                                       
                                                   
                                                   
{
  const src = path.join(__dirname, "facts", "f154_memlib.fl");
  const exe = path.join(TMP, "f154_memlib.exe");
  const r = run(["-o", exe, src]);
  check("f154 mem_lib 字节块探针：编译", r.ok, r.ok ? "" : (r.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(exe)) {
    const res = runExeOut(exe);
    check("f154：8 位判据全亮退 42", res.code === 42, `实际 ${res.code}｜${res.out.slice(0, 200)}`);
    const negSrc = path.join(TMP, "f154_neg.fl");
    fs.writeFileSync(negSrc, fs.readFileSync(src, "utf8").replace("!= 255", "!= 254"));
    const negExe = path.join(TMP, "f154_neg.exe");
    run(["-o", negExe, negSrc]);
    if (fs.existsSync(negExe)) {
      const neg = runExeOut(negExe);
      check("f154 负例：改错一条期望必须变红（判据有效性）", neg.code === 255, `实际 ${neg.code}`);
    }
  }
}
                                              
                                                                                   
                                                                       
                                                           
                                                    
                                                                          
                                                                    
                                           
                                                                        
                                                                 
                                                          
                                        
                                                   
{
  const f155 = require("./facts/f155_src.js");
  const labRoot = path.join(__dirname, "..");
  const ex = f155.extract(labRoot);
  check("f155 源码抽取：6 个字段上限站点各恰好命中预期次数", ex.errors.length === 0, ex.errors.join("｜"));
  if (ex.errors.length === 0) {
    const V = ex.values;
                                                                    
                                             
                                                       
    const spawnC = (exe, args) => {
      try {
        return { code: 0, out: execFileSync(exe, args, { encoding: "utf8", timeout: 20000, windowsHide: true, stdio: ["ignore", "pipe", "pipe"] }) };
      } catch (e) {
        return {
          code: (e.status === null || e.status === undefined) ? TIMEOUT_SENTINEL : e.status,
          out: ((e.stdout || "") + (e.stderr || "")).toString(),
        };
      }
    };
                                                 
    const maskProbe = (vals, tag) => {
      const p = path.join(TMP, `f155_${tag}.fl`);
      fs.writeFileSync(p, f155.render(vals));
      const e = path.join(TMP, `f155_${tag}.exe`);
      if (fs.existsSync(e)) fs.unlinkSync(e);
      const c = run(["-o", e, p]);
      if (!fs.existsSync(e)) return { code: "编译失败", out: (c.stderr || "").slice(0, 120) };
      return runExeOut(e);
    };
    const pos = maskProbe(V, "pos");
    check("f155：字段上限两端相等（5 位掩码全亮退 42）", pos.code === 42, `实际 ${pos.code}｜${(pos.out || "").slice(0, 120)}`);

    const nb = maskProbe(Object.assign({}, V, { BOOT_FIELD_MAX: V.BOOT_FIELD_MAX + 1 }), "negboot");
    check("f155 负例②：只改 boot 字段上限 → 必须红（只灭 bit0 = 30）", nb.code === 30, `实际 ${nb.code}`);
    const nh = maskProbe(Object.assign({}, V, { HDR_FIELDS_N: V.HDR_FIELDS_N + 1 }), "neghdr");
    check("f155 负例③：只改 fields[N] → 必须红（灭 bit0/1/2 = 24）", nh.code === 24, `实际 ${nh.code}`);
    const au = maskProbe(Object.assign({}, V, {
      BOOT_FIELD_MAX: V.BOOT_FIELD_MAX + 1, HDR_FIELDS_N: V.HDR_FIELDS_N + 1,
      PARSEC_NF1: V.PARSEC_NF1 + 1, PARSEC_NF2: V.PARSEC_NF2 + 1,
    }), "allup");
    check("f155 负例④：两侧同时 +1（关系仍成立）→ 必须仍绿（守关系不守 128）", au.code === 42, `实际 ${au.code}`);
    const zz = maskProbe(Object.assign({}, V, {
      BOOT_FIELD_MAX: 0, HDR_FIELDS_N: 0, PARSEC_NF1: 0, PARSEC_NF2: 0,
    }), "zeros");
    check("f155 负例⑤：字段侧一起改 0 → 必须红（反空转，bit4 灭 = 15）", zz.code === 15, `实际 ${zz.code}`);

                                                    
    const twoEnd = (n, tag) => {
      const box = {};
      for (const k of [n, n + 1]) {
        const p = path.join(TMP, `f155_struct_${tag}_${k}.fl`);
        fs.writeFileSync(p, f155.structSource(k));
        const exe = path.join(TMP, `f155_struct_${tag}_${k}.exe`);
        if (fs.existsSync(exe)) fs.unlinkSync(exe);
        const h = spawnC(FLINT, ["-o", exe, p]);
        const b = spawnC(path.join(labRoot, "boot", "b1_emit.exe"), [p]);
        box[k] = { hlc: !!(h.code === 0 && fs.existsSync(exe)), boot: b.code === 0, err197: /err=-197/.test(b.out) };
      }
      return {
        hlc_n: box[n].hlc, hlc_n1: box[n + 1].hlc, boot_n: box[n].boot, boot_n1: box[n + 1].boot,
        err197: box[n + 1].err197,
      };
    };
    const leg = twoEnd(V.HDR_FIELDS_N, "n");
    check("f155 行为面：两端都在 N 接受、N+1 拒绝（boot 报 -197）",
      leg.hlc_n && !leg.hlc_n1 && leg.boot_n && !leg.boot_n1 && leg.err197, JSON.stringify(leg));
    const legBad = twoEnd(V.HDR_FIELDS_N - 1, "bad");
    check("f155 负例⑥：行为面把边界喂成 N-1 → 必须判不一致",
      !(legBad.hlc_n && !legBad.hlc_n1 && legBad.boot_n && !legBad.boot_n1 && legBad.err197),
      JSON.stringify(legBad));

                                                         
                          
    const rawProbe = path.join(TMP, "f155_raw.fl");
    fs.copyFileSync(path.join(__dirname, "facts", "f155_struct_ceiling.fl"), rawProbe);
    const rawExe = path.join(TMP, "f155_raw.exe");
    if (fs.existsSync(rawExe)) fs.unlinkSync(rawExe);
    const rawC = spawnC(FLINT, ["-o", rawExe, rawProbe]);
    check("f155 负例⑦：塔模板未注入数字时必须编不过（不许空转绿）",
      rawC.code !== 0 && !fs.existsSync(rawExe), `实际 code=${rawC.code}`);
  }
}
                                         
                                                                               
                                                                                
                                                                         
                                                       
                                                                  
                   
                                                                
                                                                         
                                                          
                                                                            
                                                              
                                                        
                                                 
{
  const f156 = require("./facts/f156_cli_contract.js");
  const probeTmp = path.join(TMP, "f156");
  const r = f156.judge(FLINT, { tmp: probeTmp });
  check("f156 hlc CLI 契约：7 位判据全亮（mask=127）", r.ok,
    `mask=${r.mask}｜灭=${r.bits.filter(b => !b.on).map(b => "bit" + b.bit + " " + b.name).join("；")}`);
                                           
  const n1 = f156.judge(FLINT, { tmp: probeTmp, expect: { noArgExit: 0 } });
  check("f156 负例①：无参退出码期望翻成 0 → 必须红（只灭 bit1 = 125）", n1.mask === 125, `实际 mask=${n1.mask}`);
                              
  const n2 = f156.judge(path.join(TMP, "f156_no_such_hlc.exe"), { tmp: probeTmp });
  check("f156 负例②：hlc 不存在 → 必须红（缺失不许当绿）", !n2.ok, `实际 mask=${n2.mask}`);
                                    
  const shell = path.join(TMP, "f156_shell.exe");
  fs.writeFileSync(shell, "MZ-not-really-an-exe");
  const n3 = f156.judge(shell, { tmp: probeTmp });
  check("f156 负例③：空壳 exe → 必须红（反空转，mask=0）", !n3.ok && n3.mask === 0, `实际 mask=${n3.mask}`);
}
                              
                                                          
                                                                   
                                                        
                                                              
                                                   
// ---- 模块系统 v0：module 声明 + import + 限定名 ----
{
  const mdir = path.join(__dirname, "modules");
  const m1 = path.join(TMP, "mod_app.exe");
  const r1 = run(["-o", m1, path.join(mdir, "mod_app.fl")]);
  check("module: import \"path\" + 限定调用 编译", r1.ok, r1.ok ? "" : (r1.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(m1)) {
    const res = runExeOut(m1);
    check("module: 限定/同模块非限定调用 输出 7 退出码 10",
      res.code === 10 && String(res.out || "").trim() === "7",
      `code=${res.code} out=${JSON.stringify(res.out)}`);
  }
  const m2 = path.join(TMP, "mod_app2.exe");
  const r2 = run(["-o", m2, path.join(mdir, "mod_app2.fl")]);
  check("module: import 名字形式 编译", r2.ok, r2.ok ? "" : (r2.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(m2)) {
    const res = runExeOut(m2);
    check("module: import 名字形式 退出码 3", res.code === 3, `code=${res.code}`);
  }
  const r3 = run(["-o", path.join(TMP, "mod_bad.exe"), path.join(mdir, "mod_bad.fl")]);
  check("module: 外部未限定访问必须编译失败", !r3.ok);
  const m4 = path.join(TMP, "mod_types.exe");
  const r4 = run(["-o", m4, path.join(mdir, "mod_types.fl")]);
  check("module: 跨模块 struct/全局/enum 限定访问 编译", r4.ok, r4.ok ? "" : (r4.stderr || "").trim().slice(0, 120));
  if (fs.existsSync(m4)) {
    const res = runExeOut(m4);
    check("module: 跨模块 struct/全局/enum 输出 5 10 0 10 退出码 5",
      res.code === 5 && String(res.out || "").trim() === "5 10 0 10",
      `code=${res.code} out=${JSON.stringify(res.out)}`);
  }
}
{
  const node = process.execPath;
  const entry = path.join(__dirname, "入口.mjs");
  const runEntry = (args) => {
    try { return { code: 0, out: execFileSync(node, [entry, ...args], { encoding: "utf8", timeout: 120000, windowsHide: true }) }; }
    catch (e) { return { code: e.status, out: String((e.stdout || "") + (e.stderr || "")) }; }
  };
  const g = runEntry(["图"]);
  check("站: 图 VERDICT consistent", g.code === 0 && /VERDICT consistent/.test(g.out), `code=${g.code} out=${(g.out || "").slice(-120)}`);
  const b = runEntry(["报", "f292#3"]);
  check("站: 报 位域给塔指针", b.code === 0 && /f292#3/.test(b.out) && /tower:\s+test\/facts\/f292_intel_station\.fl/.test(b.out), `code=${b.code} out=${(b.out || "").slice(-160)}`);
  const t = runEntry(["潮", "--tower", "f292_intel_station"]);
  check("站: 潮 跑塔 exit42", t.code === 0 && /OK f292_intel_station/.test(t.out) && /tide towers=1 ok=1 red=0/.test(t.out), `code=${t.code} out=${(t.out || "").slice(-160)}`);
  const n = runEntry(["报"]);
  check("站: 无参数退出码 2", n.code === 2, `code=${n.code}`);
  const jj = path.join(TMP, "jumpjoy_probe.exe");
  const jc = run(["-o", jj, path.join(__dirname, "..", "apps", "jumpjoy", "main.fl")]);
  check("jumpjoy: 编译", jc.ok, jc.ok ? "" : (jc.stderr || "").trim().slice(0, 120));
  if (jc.ok) {
    const jr = runExeArgsOut(jj, ["-probe"]);
    check("jumpjoy: probe pass=10 fail=0 exit 42", jr.code === 42 && /PROBE pass=10 fail=0/.test(jr.out || ""), `code=${jr.code} out=${JSON.stringify((jr.out || "").slice(-120))}`);
  }
}
console.log("==== FLINT v0.9 野路子测试 ====");
console.log(results.join("\n"));
console.log(`----\n通过 ${pass} / 失败 ${fail}`);

               
try {
  fs.rmSync(TMP, { recursive: true, force: true });
} catch (e) {
  console.log(`(清理 ${TMP} 失败，不影响判定：${String((e && e.message) || e).split("\n")[0]})`);
}

process.exit(fail > 0 ? 1 : 0);
