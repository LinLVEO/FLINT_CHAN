                                                                   
  
                                                                                   
                                                                                       
                                                                  
  
                                                            
"use strict";

import fs from "node:fs";
import zlib from "node:zlib";

const inFile = process.argv[2];
const outFile = process.argv[3] || "wave.png";
const W = Number(process.argv[4] || 600);

const buf = fs.readFileSync(inFile);
if (buf.toString("ascii", 0, 4) !== "RIFF" || buf.toString("ascii", 8, 12) !== "WAVE") {
  console.error("not a WAV"); process.exit(1);
}
let p = 12, fmt = null, dataOff = 0, dataLen = 0;
while (p + 8 <= buf.length) {
  const id = buf.toString("ascii", p, p + 4);
  const sz = buf.readUInt32LE(p + 4);
  if (id === "fmt ") { fmt = { ch: buf.readUInt16LE(p + 10), rate: buf.readUInt32LE(p + 12), bits: buf.readUInt16LE(p + 22) }; }
  if (id === "data") { dataOff = p + 8; dataLen = sz; }
  p += 8 + sz + (sz & 1);
}
if (!fmt) { console.error("no fmt chunk"); process.exit(1); }
const nsamp = Math.floor(dataLen / (fmt.bits / 8) / fmt.ch);

                                    
const H = 200;
const img = Buffer.alloc(W * H * 3, 0x10);
for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
  const o = (y * W + x) * 3; img[o] = 0x12; img[o + 1] = 0x10; img[o + 2] = 0x1c;
}
              
for (let x = 0; x < W; x++) { const o = ((H / 2 | 0) * W + x) * 3; img[o] = 0x30; img[o + 1] = 0x28; img[o + 2] = 0x40; }

for (let x = 0; x < W; x++) {
  const s0 = Math.floor((x * nsamp) / W);
  const s1 = Math.floor(((x + 1) * nsamp) / W);
  let lo = 0, hi = 0;
  for (let s = s0; s < s1 && s < nsamp; s++) {
    const v = buf.readInt16LE(dataOff + s * 2);
    if (v < lo) lo = v;
    if (v > hi) hi = v;
  }
  const yHi = Math.round((H / 2) - (hi / 32768) * (H / 2 - 2));
  const yLo = Math.round((H / 2) - (lo / 32768) * (H / 2 - 2));
  for (let y = Math.min(yHi, yLo); y <= Math.max(yHi, yLo); y++) {
    if (y < 0 || y >= H) continue;
    const o = (y * W + x) * 3;
    img[o] = 0x7f; img[o + 1] = 0xe0; img[o + 2] = 0xe8;
  }
}

function crc32(b) {
  let c, crc = 0xffffffff;
  for (let n = 0; n < b.length; n++) { c = (crc ^ b[n]) & 0xff; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; crc = c ^ (crc >>> 8); }
  return (crc ^ 0xffffffff) >>> 0;
}
function chunk(type, data) {
  const len = Buffer.alloc(4); len.writeUInt32BE(data.length, 0);
  const body = Buffer.concat([Buffer.from(type, "ascii"), data]);
  const crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(body), 0);
  return Buffer.concat([len, body, crc]);
}
const raw = Buffer.alloc((W * 3 + 1) * H);
for (let y = 0; y < H; y++) { raw[y * (W * 3 + 1)] = 0; img.copy(raw, y * (W * 3 + 1) + 1, y * W * 3, (y + 1) * W * 3); }
const ihdr = Buffer.alloc(13);
ihdr.writeUInt32BE(W, 0); ihdr.writeUInt32BE(H, 4); ihdr[8] = 8; ihdr[9] = 2;
fs.writeFileSync(outFile, Buffer.concat([
  Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
  chunk("IHDR", ihdr), chunk("IDAT", zlib.deflateSync(raw, { level: 9 })), chunk("IEND", Buffer.alloc(0)),
]));
console.log(`${inFile}: ${nsamp} samples @ ${fmt.rate} Hz, ${fmt.bits} bit, ${fmt.ch} ch -> ${outFile} (${W}x${H})`);
