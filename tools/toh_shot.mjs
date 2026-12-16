                                                                                                 
  
                                                                                       
                                                            
  
                                                           
"use strict";

import fs from "node:fs";
import path from "node:path";
import zlib from "node:zlib";

const inFile = process.argv[2];
if (!inFile) { console.error("usage: node tools\\toh_shot.mjs <in.bmp> [out.png] [zoom]"); process.exit(2); }
const outFile = process.argv[3] || inFile.replace(/\.bmp$/i, ".png");
const Z = Number(process.argv[4] || 3);

const buf = fs.readFileSync(inFile);
if (buf[0] !== 66 || buf[1] !== 77) { console.error("not a BMP"); process.exit(1); }
const w = buf.readInt32LE(18);
const h = buf.readInt32LE(22);
const bpp = buf.readUInt16LE(28);
const off = buf.readUInt32LE(10);
if (bpp !== 32) { console.error("expected 32bpp, got " + bpp); process.exit(1); }
const bottomUp = h > 0;
const H = Math.abs(h);
const rowBytes = w * 4;

const ZW = w * Z, ZH = H * Z;
const out = Buffer.alloc(ZW * ZH * 3);
for (let y = 0; y < H; y++) {
  const sy = bottomUp ? (H - 1 - y) : y;
  for (let x = 0; x < w; x++) {
    const o = off + sy * rowBytes + x * 4;
    const b = buf[o], g = buf[o + 1], r = buf[o + 2];
    for (let yy = 0; yy < Z; yy++) for (let xx = 0; xx < Z; xx++) {
      const d = ((y * Z + yy) * ZW + x * Z + xx) * 3;
      out[d] = r; out[d + 1] = g; out[d + 2] = b;
    }
  }
}

function crc32(b) {
  let c, crc = 0xffffffff;
  for (let n = 0; n < b.length; n++) {
    c = (crc ^ b[n]) & 0xff;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    crc = c ^ (crc >>> 8);
  }
  return (crc ^ 0xffffffff) >>> 0;
}
function chunk(type, data) {
  const len = Buffer.alloc(4); len.writeUInt32BE(data.length, 0);
  const body = Buffer.concat([Buffer.from(type, "ascii"), data]);
  const crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(body), 0);
  return Buffer.concat([len, body, crc]);
}
const raw = Buffer.alloc((ZW * 3 + 1) * ZH);
for (let y = 0; y < ZH; y++) {
  raw[y * (ZW * 3 + 1)] = 0;
  out.copy(raw, y * (ZW * 3 + 1) + 1, y * ZW * 3, (y + 1) * ZW * 3);
}
const ihdr = Buffer.alloc(13);
ihdr.writeUInt32BE(ZW, 0); ihdr.writeUInt32BE(ZH, 4);
ihdr[8] = 8; ihdr[9] = 2;
fs.writeFileSync(outFile, Buffer.concat([
  Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
  chunk("IHDR", ihdr), chunk("IDAT", zlib.deflateSync(raw, { level: 9 })), chunk("IEND", Buffer.alloc(0)),
]));
console.log(`${path.basename(inFile)} -> ${path.basename(outFile)} (${w}x${H} -> ${ZW}x${ZH})`);
