                                                                                       
  
                                                                                   
                                                                                     
                                                                                  
                                 
  
                                                                                               
                                                                                           
                                                             
                                                            
                                                         
                                                                                         
                                                                                       
  
                                                                                          
"use strict";

import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";
import { fileURLToPath } from "node:url";

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const SPR = path.join(ROOT, "sprites");
const OUTDIR = path.join(ROOT, "tmp", "toh");

                                                                       
const PAL = {
  1: [0x0e, 0x0c, 0x16],                                         
  2: [0x24, 0x1a, 0x33],                            
  3: [0xf0, 0xe2, 0xc8],                             
  4: [0xb0, 0x2b, 0x2b],                     
  5: [0xe8, 0xa3, 0x3c],                                   
  6: [0x2e, 0x5d, 0x7a],                                     
  7: [0x7f, 0xe0, 0xe8],                                        
  8: [0x3f, 0x7a, 0x4a],                      
  9: [0xff, 0xff, 0xff],         
};

                                                
const mk = (w, h) => Array.from({ length: h }, () => Array(w).fill("."));

function put(g, x, y, c) {
  x = Math.round(x); y = Math.round(y);
  if (y < 0 || y >= g.length) return;
  if (x < 0 || x >= g[0].length) return;
  if (c === ".") return;
  g[y][x] = c;
}
function rect(g, x, y, w, h, c) {
  for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) put(g, x + i, y + j, c);
}
function ell(g, cx, cy, rx, ry, c) {
  for (let y = Math.floor(cy - ry); y <= Math.ceil(cy + ry); y++) {
    for (let x = Math.floor(cx - rx); x <= Math.ceil(cx + rx); x++) {
      const dx = (x - cx) / rx, dy = (y - cy) / ry;
      if (dx * dx + dy * dy <= 1.0) put(g, x, y, c);
    }
  }
}
function line(g, x0, y0, x1, y1, c) {
  x0 = Math.round(x0); y0 = Math.round(y0); x1 = Math.round(x1); y1 = Math.round(y1);
  const dx = Math.abs(x1 - x0), dy = Math.abs(y1 - y0);
  const sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  let err = dx - dy;
  for (;;) {
    put(g, x0, y0, c);
    if (x0 === x1 && y0 === y1) break;
    const e2 = 2 * err;
    if (e2 > -dy) { err -= dy; x0 += sx; }
    if (e2 < dx) { err += dx; y0 += sy; }
  }
}

function toText(frames, w, h, header) {
  const out = [header];
  for (let f = 0; f < frames.length; f++) {
    out.push(`# frame ${f}`);
    for (let y = 0; y < h; y++) out.push(frames[f][y].join(""));
    out.push("");
  }
  return out.join("\n");
}

                                                                             
                                         
                                                           
                                             
                             
                                      
                                     
const HERO_W = 24, HERO_H = 32;

function heroLeg(g, x, yTop, lift, col) {
                                                                  
  const kneeY = yTop + 4;
  const footY = 31 - Math.max(0, lift);
  rect(g, x, yTop, 3, kneeY - yTop, col);
  if (lift > 0) {
    rect(g, x + 1, kneeY, 3, Math.max(1, footY - kneeY), col);
    rect(g, x + 1, footY, 3, 1, "1");
  } else {
    const back = -Math.min(0, lift);
    rect(g, x - back, kneeY, 3, Math.max(1, 31 - kneeY), col);
    rect(g, x - back, 31, 3, 1, "1");
  }
}

                                                                               
                                                 
                                                                     
                                                                         
                                                         
                                        
function heroFrame(o) {
  const bob = o.bob | 0;
  const g = mk(HERO_W, HERO_H);

                                                
  heroLeg(g, 13, 23 + bob, o.legB || 0, "3");
  heroLeg(g, 9, 23 + bob, o.legF || 0, "3");

                    
  rect(g, 9, 14 + bob, 7, 9, "4");
  rect(g, 8, 20 + bob, 9, 3, "4");                     
  rect(g, 8, 22 + bob, 9, 1, "1");                     
  rect(g, 10, 14 + bob, 5, 2, "3");                
  rect(g, 9, 19 + bob, 7, 2, "5");               
  rect(g, 11, 19 + bob, 2, 2, "3");                

                   
  const aL = o.armL || 0, aR = o.armR || 0;
  rect(g, 8, 15 + bob + aL, 2, 6, "4");
  rect(g, 15, 15 + bob + aR, 2, 6, "4");
  ell(g, 9, 21 + bob + aL, 1.5, 1.5, "3");
  ell(g, 16, 21 + bob + aR, 1.5, 1.5, "3");

                                                             
  const hy = 7 + bob;
  ell(g, 12, hy, 6.5, 6.5, "1");                 
  ell(g, 6.5, hy + 4, 1.8, 4, "2");                     
  ell(g, 17.5, hy + 4, 1.8, 4, "2");                    
  ell(g, 12, hy + 2.5, 4, 4, "3");               
  rect(g, 7, hy - 3, 10, 2, "2");                 
  rect(g, 7, hy - 1, 3, 1, "2");                        

                                                      
  rect(g, 15, hy - 6, 4, 2, "4");
  rect(g, 16, hy - 4, 2, 2, "4");
  put(g, 19, hy - 5, "5");

                           
  if (o.hurt) {
    line(g, 9, hy + 2, 11, hy + 3, "1");
    line(g, 9, hy + 3, 11, hy + 2, "1");
    line(g, 13, hy + 2, 15, hy + 3, "1");
    line(g, 13, hy + 3, 15, hy + 2, "1");
  } else {
    put(g, 10, hy + 2, "7"); put(g, 10, hy + 3, "7");
    put(g, 14, hy + 2, "7"); put(g, 14, hy + 3, "7");
    put(g, 10, hy + 2, "9");
  }
  rect(g, 11, hy + 5, 2, 1, o.atk ? "1" : "2");

                                                                    
  if (o.blade !== undefined && o.blade !== null) {
    const ax = 16, ay = 21 + bob + aR;
    const rad = (o.blade * Math.PI) / 180;
    const len = o.bladeLen || 11;
    const ex = ax + Math.cos(rad) * len, ey = ay + Math.sin(rad) * len;
    line(g, ax, ay, ex, ey, "7");
    if (o.atk) {
                                                                    
      line(g, ax, ay - 1, ex, ey - 1, "7");
      line(g, ax, ay + 1, ex, ey + 1, "8");
    }
    line(g, ax, ay, ax - Math.cos(rad) * 3, ay - Math.sin(rad) * 3, "5");
  }
  return g;
}

function heroFrames() {
  const f = [];
                                    
  f.push(heroFrame({ bob: 0, blade: -60 }));
  f.push(heroFrame({ bob: 0, blade: -62, armR: 0 }));
  f.push(heroFrame({ bob: 1, blade: -58, armR: 1, armL: 1 }));
  f.push(heroFrame({ bob: 1, blade: -60, armR: 0 }));
                                                            
  const run = [
    { legF: 4, legB: 0, bob: 0, blade: -30 },
    { legF: 3, legB: 1, bob: 1, blade: -35 },
    { legF: 1, legB: 3, bob: 0, blade: -45 },
    { legF: 0, legB: 4, bob: 1, blade: -60 },
    { legF: 2, legB: 2, bob: 0, blade: -55 },
    { legF: 3, legB: 1, bob: 1, blade: -40 },
  ];
  for (const r of run) f.push(heroFrame(r));
                         
  f.push(heroFrame({ bob: -1, blade: -20, armR: -1, legF: 3, legB: 3 }));
                             
  f.push(heroFrame({ bob: 0, legF: 2, legB: -1, blade: -100, armR: 1 }));
                                                                                   
  f.push(heroFrame({ bob: 0, blade: -140, bladeLen: 10, atk: 1, armR: -2 }));
  f.push(heroFrame({ bob: 0, blade: -10, bladeLen: 15, atk: 1, armR: -1 }));
  f.push(heroFrame({ bob: 1, blade: 35, bladeLen: 14, atk: 1, armR: 1 }));
                                       
  f.push(heroFrame({ bob: 1, blade: 60, bladeLen: 12, atk: 1, armR: 1 }));
  f.push(heroFrame({ bob: 0, blade: -30, bladeLen: 15, atk: 1, armR: -1 }));
  f.push(heroFrame({ bob: 0, blade: -120, bladeLen: 14, atk: 1, armR: -2 }));
                                     
  f.push(heroFrame({ bob: 1, legF: 3, legB: 2, blade: -120, bladeLen: 10 }));
  f.push(heroFrame({ bob: 1, legF: 2, legB: 3, blade: -130, bladeLen: 10 }));
            
  f.push(heroFrame({ bob: 1, hurt: true, blade: -80, armR: 1 }));
  return f;
}

                                                                  
const WISP_W = 20, WISP_H = 24;
function wispFrame(t) {
  const g = mk(WISP_W, WISP_H);
  const bob = Math.round(Math.sin(t * Math.PI / 2) * 1);
         
  ell(g, 10, 9 + bob, 6, 7, "6");
  ell(g, 10, 9 + bob, 5, 6, "8");
                
  for (let i = 0; i < 5; i++) {
    const x = 5 + i * 2.5;
    const len = 5 + ((i + t) % 3) * 2;
    rect(g, Math.round(x), 14 + bob, 2, len, "6");
  }
                            
  ell(g, 8, 8 + bob, 1.5, 2, "1");
  ell(g, 12, 8 + bob, 1.5, 2, "1");
  put(g, 8, 8 + bob, "7"); put(g, 12, 8 + bob, "7");
          
  rect(g, 9, 12 + bob, 2, 1, "1");
  return g;
}

                                                                 
const ZOM_W = 20, ZOM_H = 28;
function zombieFrame(t) {
  const g = mk(ZOM_W, ZOM_H);
  const bob = t % 2;
         
  const l1 = (t === 0 || t === 3) ? 0 : 2;
  const l2 = (t === 0 || t === 3) ? 2 : 0;
  rect(g, 6, 21, 3, 7 - l1, "6");
  rect(g, 11, 21, 3, 7 - l2, "6");
  rect(g, 6, 27 - l1, 3, 1, "1");
  rect(g, 11, 27 - l2, 3, 1, "1");
                          
  rect(g, 5, 13 + bob, 10, 9, "6");
  rect(g, 5, 13 + bob, 10, 2, "2");
  rect(g, 8, 18 + bob, 2, 2, "1");          
                          
  rect(g, 14, 14 + bob, 5, 2, "6");
  rect(g, 3, 15 + bob, 3, 2, "6");
  put(g, 19, 14 + bob, "8"); put(g, 2, 15 + bob, "8");          
         
  ell(g, 10, 6 + bob, 6, 6, "3");
  rect(g, 4, 3 + bob, 12, 2, "2");          
                                 
  line(g, 7, 6 + bob, 9, 8 + bob, "1");
  line(g, 7, 8 + bob, 9, 6 + bob, "1");
  line(g, 12, 6 + bob, 14, 8 + bob, "1");
  line(g, 12, 8 + bob, 14, 6 + bob, "1");
  rect(g, 9, 10 + bob, 3, 2, "1");
  return g;
}

                                                           
const BAT_W = 16, BAT_H = 16;
function batFrame(t) {
  const g = mk(BAT_W, BAT_H);
                                                                           
  const up = (t % 2) === 0;
  const wy = up ? 2 : 8;
  ell(g, 4, wy + 2, 4, 3, "6");
  ell(g, 12, wy + 2, 4, 3, "6");
  rect(g, 6, 6, 4, 6, "6");            
  ell(g, 8, 5, 3, 3, "6");             
         
  put(g, 6, 1, "2"); put(g, 9, 1, "2");
         
  put(g, 7, 5, "4"); put(g, 9, 5, "4");
          
  put(g, 7, 8, "9"); put(g, 8, 8, "9");
                        
  put(g, 3, wy + 1, "7"); put(g, 13, wy + 1, "7");
  return g;
}

                                                                         
const BOSS_W = 40, BOSS_H = 48;
function bossFrame(kind) {
  const g = mk(BOSS_W, BOSS_H);
  const bob = kind === "idle2" ? 1 : 0;
                          
  rect(g, 10, 34, 7, 13, "6");
  rect(g, 22, 34, 7, 13, "6");
  rect(g, 9, 45, 9, 3, "2");
  rect(g, 21, 45, 9, 3, "2");
                                      
  rect(g, 9, 18 + bob, 21, 17, "6");
  rect(g, 9, 18 + bob, 21, 3, "5");
  rect(g, 17, 24 + bob, 5, 5, "4");                   
  rect(g, 9, 31 + bob, 21, 2, "5");
              
  ell(g, 8, 20 + bob, 5, 4, "2");
  ell(g, 31, 20 + bob, 5, 4, "2");
  rect(g, 6, 18 + bob, 4, 2, "5");
  rect(g, 30, 18 + bob, 4, 2, "5");
                          
  ell(g, 20, 11 + bob, 8, 8, "3");
  rect(g, 12, 3 + bob, 16, 3, "2");
          
  line(g, 14, 4 + bob, 10, 0 + bob, "5");
  line(g, 26, 4 + bob, 30, 0 + bob, "5");
                 
  rect(g, 15, 10 + bob, 3, 2, "4");
  rect(g, 22, 10 + bob, 3, 2, "4");
  put(g, 16, 10 + bob, "7"); put(g, 23, 10 + bob, "7");
  rect(g, 16, 15 + bob, 8, 2, "1");
  put(g, 17, 16 + bob, "3"); put(g, 22, 16 + bob, "3");

                                        
  if (kind === "raise") {
    line(g, 31, 22, 36, 8, "5");
    rect(g, 32, 2, 8, 7, "6");
    rect(g, 33, 3, 6, 2, "5");
  } else if (kind === "slam") {
    line(g, 31, 24, 37, 26, "5");
    rect(g, 33, 24, 7, 9, "6");
    rect(g, 34, 25, 5, 2, "5");
                                
    line(g, 30, 46, 38, 46, "7");
    line(g, 34, 42, 34, 46, "7");
  } else if (kind === "recover") {
    line(g, 31, 26, 35, 34, "5");
    rect(g, 33, 34, 7, 7, "6");
  } else if (kind === "rage") {
    line(g, 31, 20, 38, 12, "5");
    rect(g, 34, 6, 7, 7, "6");
                  
    put(g, 4, 30, "4"); put(g, 36, 40, "4"); put(g, 2, 12, "4"); put(g, 38, 20, "4");
  } else {
    line(g, 31, 24, 34, 36, "5");
    rect(g, 32, 36, 7, 7, "6");
  }
  return g;
}

                                                                        
const TILE = 16;
function tileGrassTop() {
  const g = mk(TILE, TILE);
  rect(g, 0, 0, 16, 16, "2");
  rect(g, 0, 0, 16, 4, "8");
  for (let x = 0; x < 16; x += 3) put(g, x, 4, "8");
  for (let x = 1; x < 16; x += 4) put(g, x, 0, "1");
  for (let i = 0; i < 6; i++) put(g, (i * 5 + 3) % 16, 6 + (i * 3) % 9, "1");
  rect(g, 0, 0, 16, 1, "1");
  return g;
}
function tileDirt() {
  const g = mk(TILE, TILE);
  rect(g, 0, 0, 16, 16, "2");
  for (let i = 0; i < 10; i++) put(g, (i * 7 + 2) % 16, (i * 5 + 1) % 16, "1");
                                                                              
  put(g, 3, 3, "6"); put(g, 9, 6, "6"); put(g, 13, 12, "5");
  put(g, 5, 11, "6"); put(g, 11, 14, "1");
  rect(g, 0, 0, 1, 16, "1");
  return g;
}
function tileStone() {
  const g = mk(TILE, TILE);
  rect(g, 0, 0, 16, 16, "6");
  rect(g, 0, 0, 15, 1, "2");
  rect(g, 0, 7, 16, 1, "2");
  rect(g, 0, 15, 16, 1, "2");
  rect(g, 7, 1, 1, 6, "2");
  rect(g, 3, 8, 1, 7, "2");
  rect(g, 12, 8, 1, 7, "2");
  put(g, 2, 3, "9"); put(g, 13, 11, "9");
  return g;
}
function tilePlank() {
  const g = mk(TILE, TILE);
  rect(g, 0, 0, 16, 5, "5");
  rect(g, 0, 0, 16, 1, "9");
  rect(g, 0, 4, 16, 1, "2");
  rect(g, 3, 1, 1, 3, "2"); rect(g, 11, 1, 1, 3, "2");
  return g;
}
function tileLantern() {
  const g = mk(TILE, TILE);
  rect(g, 6, 0, 1, 3, "5");
  ell(g, 8, 8, 5, 5, "4");
  rect(g, 6, 7, 5, 2, "7");
  rect(g, 5, 3, 7, 1, "5");
  rect(g, 5, 13, 7, 1, "5");
  rect(g, 7, 14, 3, 2, "5");
  put(g, 8, 2, "5");
  return g;
}
function tilePillar() {
  const g = mk(TILE, TILE);
  rect(g, 4, 0, 8, 16, "6");
  rect(g, 4, 0, 1, 16, "1");
  rect(g, 11, 0, 1, 16, "1");
  rect(g, 3, 0, 10, 2, "5");
  rect(g, 3, 14, 10, 2, "5");
  return g;
}
function tileStair() {
  const g = mk(TILE, TILE);
                                                                   
  rect(g, 0, 6, 16, 10, "6");
  rect(g, 0, 6, 16, 1, "9");
  rect(g, 0, 11, 16, 1, "2");
  rect(g, 0, 15, 16, 1, "2");
  rect(g, 0, 0, 16, 6, "2");
  rect(g, 0, 0, 16, 1, "1");
  put(g, 4, 8, "9"); put(g, 11, 13, "9");
  return g;
}
function tileCrack() {
  const g = mk(TILE, TILE);
  rect(g, 0, 0, 16, 16, "2");
  line(g, 2, 2, 8, 9, "1");
  line(g, 8, 9, 6, 15, "1");
  line(g, 8, 9, 14, 11, "1");
  put(g, 7, 8, "7"); put(g, 8, 8, "7");                                    
  put(g, 3, 6, "6"); put(g, 12, 3, "6");
  return g;
}

                                                              
function crc32(buf) {
  let c, crc = 0xffffffff;
  for (let n = 0; n < buf.length; n++) {
    c = (crc ^ buf[n]) & 0xff;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    crc = c ^ (crc >>> 8);
  }
  return (crc ^ 0xffffffff) >>> 0;
}
function chunk(type, data) {
  const len = Buffer.alloc(4); len.writeUInt32BE(data.length, 0);
  const t = Buffer.from(type, "ascii");
  const body = Buffer.concat([t, data]);
  const crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(body), 0);
  return Buffer.concat([len, body, crc]);
}
function writePng(file, w, h, rgb) {
  const raw = Buffer.alloc((w * 3 + 1) * h);
  for (let y = 0; y < h; y++) {
    raw[y * (w * 3 + 1)] = 0;
    rgb.copy(raw, y * (w * 3 + 1) + 1, y * w * 3, (y + 1) * w * 3);
  }
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(w, 0); ihdr.writeUInt32BE(h, 4);
  ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
  const png = Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    chunk("IHDR", ihdr),
    chunk("IDAT", zlib.deflateSync(raw, { level: 9 })),
    chunk("IEND", Buffer.alloc(0)),
  ]);
  fs.writeFileSync(file, png);
}

                                                  
function preview(sheets, file, zoom = 4) {
  const PAD = 6;
  const cols = sheets.map((s) => s.frames.length);
  const maxCols = Math.max(...sheets.map((s, i) => s.frames.length));
  const cellW = Math.max(...sheets.map((s) => s.w)) + PAD;
  const cellH = Math.max(...sheets.map((s) => s.h)) + PAD;
  const W = maxCols * cellW + PAD, H = sheets.length * cellH + PAD;
  const rgb = Buffer.alloc(W * H * 3);
                       
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const v = ((x >> 2) + (y >> 2)) % 2 ? 0x30 : 0x28;
    const o = (y * W + x) * 3;
    rgb[o] = v; rgb[o + 1] = v; rgb[o + 2] = v + 6;
  }
  sheets.forEach((s, row) => {
    s.frames.forEach((fr, col) => {
      const ox = PAD + col * cellW, oy = PAD + row * cellH;
      for (let y = 0; y < s.h; y++) for (let x = 0; x < s.w; x++) {
        const c = fr[y][x];
        if (c === ".") continue;
        const p = PAL[c]; if (!p) continue;
        const o = ((oy + y) * W + ox + x) * 3;
        rgb[o] = p[0]; rgb[o + 1] = p[1]; rgb[o + 2] = p[2];
      }
    });
  });
                    
  const ZW = W * zoom, ZH = H * zoom;
  const out = Buffer.alloc(ZW * ZH * 3);
  for (let y = 0; y < ZH; y++) for (let x = 0; x < ZW; x++) {
    const so = ((y / zoom | 0) * W + (x / zoom | 0)) * 3;
    const o = (y * ZW + x) * 3;
    out[o] = rgb[so]; out[o + 1] = rgb[so + 1]; out[o + 2] = rgb[so + 2];
  }
  writePng(file, ZW, ZH, out);
  return { W: ZW, H: ZH };
}

                                         
const sheets = [
  { name: "toh_hero", w: HERO_W, h: HERO_H, frames: heroFrames() },
  { name: "toh_wisp", w: WISP_W, h: WISP_H, frames: [0, 1, 2, 3].map(wispFrame) },
  { name: "toh_zombie", w: ZOM_W, h: ZOM_H, frames: [0, 1, 2, 3].map(zombieFrame) },
  { name: "toh_bat", w: BAT_W, h: BAT_H, frames: [0, 1, 2, 3].map(batFrame) },
  { name: "toh_boss", w: BOSS_W, h: BOSS_H, frames: ["idle", "idle2", "raise", "slam", "recover", "rage"].map(bossFrame) },
  {
    name: "toh_tiles", w: TILE, h: TILE,
    frames: [tileGrassTop(), tileDirt(), tileStone(), tilePlank(), tileLantern(), tilePillar(), tileStair(), tileCrack()],
  },
];

fs.mkdirSync(SPR, { recursive: true });
fs.mkdirSync(OUTDIR, { recursive: true });

for (const s of sheets) {
  const header = [
    `# ${s.name}.txt -- GENERATED by tools\\toh_art.mjs, do not edit by hand.`,
    `# ${s.w}x${s.h}, ${s.frames.length} frame(s). '.' = transparent, 1-9 = palette index.`,
    `# palette: 1 ink 2 purple-black 3 rice-white 4 vermilion 5 gold 6 teal 7 cyan 8 moss 9 white`,
  ].join("\n");
  fs.writeFileSync(path.join(SPR, s.name + ".txt"), toText(s.frames, s.w, s.h, header), "utf8");
  const px = s.w * s.h * s.frames.length;
  console.log(`${s.name.padEnd(12)} ${String(s.w).padStart(3)}x${String(s.h).padStart(3)}  ${String(s.frames.length).padStart(2)} frames  ${px} px`);
}

                                                                                 
                                                                                   
                                                                               
                                                                   
function facts(s) {
  const f0 = s.frames[0];
  let opaque = 0;
  for (const row of f0) for (const c of row) if (c !== ".") opaque++;
  const sample = (x, y) => (f0[y] && f0[y][x]) || ".";
  return { opaque, at: sample };
}

if (process.argv.includes("--facts")) {
  for (const s of sheets) {
    const fe = facts(s);
    let sum = 0;
    const per = [];
    for (const fr of s.frames) {
      let n = 0;
      for (const row of fr) for (const c of row) if (c !== ".") n++;
      per.push(n);
      sum += n;
    }
    console.log(`${s.name}: w=${s.w} h=${s.h} frames=${s.frames.length} opaque0=${fe.opaque} sum=${sum}`);
    console.log(`  (0,0)=${fe.at(0, 0)} (12,0)=${fe.at(12, 0)} (0,12)=${fe.at(0, 12)} (12,16)=${fe.at(12, 16)}`);
    console.log(`  per-frame opaque: ${per.join(",")}`);
  }
}

if (process.argv.includes("--png")) {
  const info = preview(sheets, path.join(OUTDIR, "preview.png"));
  console.log(`preview -> tmp\\toh\\preview.png (${info.W}x${info.H})`);
                                                                     
  for (const s of sheets) {
    const z = s.w > 20 ? 6 : 8;
    const one = preview([s], path.join(OUTDIR, s.name + ".png"), z);
    console.log(`  ${s.name}.png (${one.W}x${one.H})`);
  }
}

