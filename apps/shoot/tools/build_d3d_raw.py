"""原始拓扑网格：**不做聚类减面**，直接把 PMX 的 25460 顶点 / 40312 三角形喂给 GPU。

为什么要这一份：D3D 那条线之前用的网格是"聚类减面 + UV 取代表点"出来的，UV 在簇边界上会
落偏到图集空白区 —— 开 alpha test 就削出洞（腿上有三处），不开头发就是一整块实心板。
GPU 不在乎三角形数（17989 → 40312 只是多画 2.2 倍），所以最干净的做法是根本别减面：
UV 保持原始值，alpha test 才能正常工作，发丝镂空和腿部完整一起解决。

输出：
  assets/iris_raw.bin = int32 nv, ni, opaque_ni, nv*(pos3f nrm3f uv2f), ni*uint16
  索引按组顺序排（眼/脸/下装/上装 → 不透明；刘海/头发/贴花 → 要 alpha），
  所以 opaque_ni 是分界点。
"""
import struct, sys
import numpy as np

sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")

PMX = r"D:\MMD\Model\IRIS\IRIS.pmx"
OUT = r"E:\FLINT-lab\apps\shoot\assets\iris_raw.bin"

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
NAMES = ['eye', 'face', 'down', 'up', 'bangs', 'hair', 'emo', 'cheek', 'star']
OPAQUE_G = {0, 1, 2, 3}

                        
order = np.argsort(tri_grp, kind="stable")
new_tri_grp = tri_grp[order]
tri = np.stack([idx[order * 3], idx[order * 3 + 1], idx[order * 3 + 2]], 1).astype(np.int32).reshape(-1)

counts = []
starts = []
ioff = 0
for g in range(ngrp):
    c = int((new_tri_grp == g).sum())
    starts.append(ioff)
    counts.append(c)
    ioff += c * 3
    print(f"  {NAMES[g]:6s} tris {c:6d}")

opaque_ni = sum(counts[g] for g in range(ngrp) if g in OPAQUE_G) * 3
print(f"total tris {len(new_tri_grp)}  opaque index count {opaque_ni} of {tri.size}")

                                  
P = pos.astype(np.float64).copy()
N = nrm.astype(np.float64).copy()
U = uv.astype(np.float64).copy()
mn = P.min(0); mx = P.max(0)
P[:, 0] -= (mn[0] + mx[0]) * 0.5
P[:, 2] -= (mn[2] + mx[2]) * 0.5
P[:, 1] -= mn[1]
P[:, 2] *= -1.0
N[:, 2] *= -1.0

ATLAS = 1024
CELLPX = 256
INSET = 4
SPAN = CELLPX - 2 * INSET

                            
vgrp = np.full(nv, -1, np.int32)
for g in range(ngrp):
    s = starts[g]; c = counts[g]
    if c == 0:
        continue
    vs = np.unique(tri[s:s + c * 3])                             
    vgrp[vs] = g
for g in range(ngrp):
    sel = (vgrp == g)
    if not sel.any():
        continue
    cx, cy = g % 4, g // 4
    U[sel, 0] = (cx * CELLPX + INSET + np.clip(U[sel, 0], 0, 1) * (SPAN - 1)) / ATLAS
    U[sel, 1] = (cy * CELLPX + INSET + np.clip(U[sel, 1], 0, 1) * (SPAN - 1)) / ATLAS

out = np.zeros((nv, 8), np.float32)
out[:, 0:3] = P
out[:, 3:6] = N
out[:, 6:8] = U
head = struct.pack("<3i", nv, int(tri.size), opaque_ni)
blob = head + out.tobytes() + tri.astype("<u2").tobytes()
open(OUT, "wb").write(blob)
print("iris_raw.bin", len(blob), "expect", 12 + nv * 32 + tri.size * 2)
