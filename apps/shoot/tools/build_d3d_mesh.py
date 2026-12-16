"""给 D3D 单独生成一份高精度网格。

软光栅那边受限于"每三角形 0.4 us"，只能用 0.85 的格子减面；GPU 不在乎三角形数，
所以这里直接从 PMX 重新聚类，用 0.28 的格子 —— 手臂/手指那种细长部位在 0.85 下会被
压成一根针（实测：袖口伸出一根粉色长刺），0.28 下才有形状。

输出格式和之前一样：
  assets/iris_mesh.bin = int32 nv, ni, nv*(pos3f nrm3f uv2f), ni*uint16
UV 沿用 iris.bin 的图集布局（9 组，4x4 格，每格 256，内缩 4），所以 iris_tex.bin 不用重做。
"""
import struct, sys
import numpy as np

sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")

PMX = r"D:\MMD\Model\IRIS\IRIS.pmx"
OUT = r"E:\FLINT-lab\apps\shoot\assets\iris_mesh.bin"

CELL_DETAIL = 0.10
CELL_BULK = 0.28
UVQ = 24                             
UVQ_ALPHA = 220                                                      

d = open(PMX, "rb").read()
ENC, ADD_UV, VTX_IDX = list(d[9:17])[0:3]
WFIX = 12 + 12 + 8 + ADD_UV * 16
p = 17


def rd_text(p):
    n = struct.unpack_from("<i", d, p)[0]; p += 4
    raw = d[p:p + n]; p += n
    return (raw.decode("utf-16-le", "replace") if ENC == 0 else raw.decode("utf-8", "replace")), p


for _ in range(4):
    _, p = rd_text(p)

nv = struct.unpack_from("<i", d, p)[0]; p += 4
pos = np.zeros((nv, 3), np.float32)
nrm = np.zeros((nv, 3), np.float32)
uv = np.zeros((nv, 2), np.float32)
q = p
for i in range(nv):
    pos[i] = struct.unpack_from("<3f", d, q)
    nrm[i] = struct.unpack_from("<3f", d, q + 12)
    uv[i] = struct.unpack_from("<2f", d, q + 24)
    wt = d[q + WFIX]
    q += WFIX + 1
    q += {0: VTX_IDX, 1: VTX_IDX * 2 + 4, 2: VTX_IDX * 4 + 16,
          3: VTX_IDX * 2 + 40, 4: VTX_IDX * 4 + 16}[wt]
    q += 4

ni = struct.unpack_from("<i", d, q)[0]; q += 4
idx = np.frombuffer(d, dtype="<u2", count=ni, offset=q).astype(np.int32)
q += ni * 2

ntex = struct.unpack_from("<i", d, q)[0]; q += 4
texs = []
for i in range(ntex):
    t, q = rd_text(q)
    texs.append(t)

nmat = struct.unpack_from("<i", d, q)[0]; q += 4
mats = []
for i in range(nmat):
    _, q = rd_text(q)
    _, q = rd_text(q)
    q += 16 + 12 + 4 + 12
    q += 1 + 16 + 4
    tidx = struct.unpack_from("<b", d, q)[0]; q += 1
    q += 4
    _, q = rd_text(q)
    fc = struct.unpack_from("<i", d, q)[0]; q += 4
    mats.append(dict(tidx=tidx, faces=fc))

tri_mat = np.zeros(ni // 3, np.int32)
o = 0
for mi, m in enumerate(mats):
    tri_mat[o:o + m["faces"] // 3] = mi
    o += m["faces"] // 3

used = sorted({m["tidx"] for m in mats if m["tidx"] >= 0})
gid = {t: i for i, t in enumerate(used)}
tri_grp = np.array([gid[mats[m]["tidx"]] for m in tri_mat])
ngrp = len(used)
DETAIL = {0, 1}
NAMES = ['eye', 'face', 'down', 'up', 'bangs', 'hair', 'emo', 'cheek', 'star']

ATLAS = 1024
CELLPX = 256
INSET = 4
SPAN = CELLPX - 2 * INSET

parts = []
starts = []
counts = []
voff = 0
ioff = 0
idx_parts = []
for g in range(ngrp):
    cell = 0.50 if NAMES[g] == "bangs" else (CELL_DETAIL if g in DETAIL else CELL_BULK)
    tris = np.where(tri_grp == g)[0]
    if len(tris) == 0:
        starts.append(ioff); counts.append(0); continue
    ti = np.stack([idx[tris * 3], idx[tris * 3 + 1], idx[tris * 3 + 2]], 1)
    vids = np.unique(ti)
    q = UVQ if g in (0, 1, 2, 3) else UVQ_ALPHA
    kq = np.floor(np.clip(uv[vids], 0.0, 0.999) * q).astype(np.int64)
    key = np.hstack([np.floor((pos[vids] + cell * 0.5) / cell).astype(np.int64), kq])
    uniq, first_idx, inv = np.unique(key, axis=0, return_index=True, return_inverse=True)
    acc = np.zeros((len(uniq), 3)); accn = np.zeros((len(uniq), 3)); cnt = np.zeros(len(uniq))
    np.add.at(acc, inv, pos[vids].astype(np.float64))
    np.add.at(accn, inv, nrm[vids].astype(np.float64))
    np.add.at(cnt, inv, 1.0)
    acc /= cnt[:, None]
    accn /= cnt[:, None]
    ln = np.linalg.norm(accn, axis=1, keepdims=True); ln[ln == 0] = 1
    accn /= ln
    accu = uv[vids][first_idx].astype(np.float64)
    remap = np.full(nv, -1, np.int64)
    remap[vids] = inv
    tri = remap[ti]
    ok = (tri[:, 0] != tri[:, 1]) & (tri[:, 1] != tri[:, 2]) & (tri[:, 0] != tri[:, 2])
    tri = tri[ok]
    if len(tri) > 0:
        p0 = acc[tri[:, 0]]; p1 = acc[tri[:, 1]]; p2 = acc[tri[:, 2]]
        e = np.maximum(np.maximum(np.linalg.norm(p1 - p0, axis=1), np.linalg.norm(p2 - p1, axis=1)),
                       np.linalg.norm(p0 - p2, axis=1))
        tri = tri[e < cell * 3.5]
    parts.append((acc, accn, accu))
    starts.append(ioff)
    counts.append(len(tri))
    ioff += len(tri) * 3
    idx_parts.append((tri + voff).reshape(-1))
    voff += len(uniq)
    print(f"  {NAMES[g]:6s} cell {cell:4.2f} verts {len(uniq):5d} tris {len(tri):5d}")

P = np.concatenate([x[0] for x in parts])
N = np.concatenate([x[1] for x in parts])
U = np.concatenate([x[2] for x in parts])
I = np.concatenate(idx_parts)
print("total", len(P), "verts", I.size // 3, "tris")

                    
mn = P.min(0); mx = P.max(0)
P[:, 0] -= (mn[0] + mx[0]) * 0.5
P[:, 2] -= (mn[2] + mx[2]) * 0.5
P[:, 1] -= mn[1]
P[:, 2] *= -1.0
N[:, 2] *= -1.0

         
for g in range(ngrp):
    n = counts[g]
    if n == 0:
        continue
    vs = np.unique(I[starts[g]:starts[g] + n * 3])
    cx, cy = g % 4, g // 4
    U[vs, 0] = (cx * CELLPX + INSET + np.clip(U[vs, 0], 0, 1) * (SPAN - 1)) / ATLAS
    U[vs, 1] = (cy * CELLPX + INSET + np.clip(U[vs, 1], 0, 1) * (SPAN - 1)) / ATLAS

out = np.zeros((len(P), 8), np.float32)
out[:, 0:3] = P
out[:, 3:6] = N
out[:, 6:8] = U
                                                            
                                                       
OPAQUE_G = {0, 1, 2, 3}
opaque_ni = sum(counts[g] for g in range(ngrp) if g in OPAQUE_G) * 3
head = struct.pack("<3i", len(P), int(I.size), opaque_ni)
print("opaque index count", opaque_ni, "of", int(I.size))
blob = head + out.tobytes() + I.astype("<u2").tobytes()
open(OUT, "wb").write(blob)
print("iris_mesh.bin", len(blob), "expect", 12 + len(P) * 32 + I.size * 2)
