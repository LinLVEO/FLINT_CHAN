"""Build assets/iris.bin + assets/iris_tex.bin from IRIS.pmx.

Two levels of detail share one texture atlas:

  LOD0 (near, <= 7 m)  face 0.16 / body 0.45 -- ~8 200 verts, 12 200 tris
  LOD1 (far)           face 0.16 / body 1.30 -- ~2 600 verts,  3 400 tris

The character is ~55x160 px at 9 m and ~165x480 px at 3 m on the 480x270 internal buffer, so the
triangle budget has to follow the distance: a 12 000-triangle mesh at 9 m spends all its time
setting up scanlines for sub-pixel triangles.

Both LODs are normalised with the SAME offset/scale (taken from LOD0) so the switch is seamless.

File layout:
  int32 nlod
  per lod:  int32 nv, int32 ni(index count), int32 ngroups, int32 0
            double[nv*8]      pos3 nrm3 uv2
            int32[ngroups*2]  (first index, index count)
            uint16[ni]
"""
import struct, sys, os
import numpy as np
from PIL import Image

sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")

PMX = r"D:\MMD\Model\IRIS\IRIS.pmx"
ROOT = r"D:\MMD\Model\IRIS"
OUT = r"E:\FLINT-lab\apps\shoot\assets"

d = open(PMX, "rb").read()
ENC, ADD_UV, VTX_IDX, TEX_IDX, MAT_IDX, BONE_IDX, MORPH_IDX, RIGID_IDX = list(d[9:17])
VWIDE = ADD_UV * 16
WFIX = 12 + 12 + 8 + VWIDE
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
    diff = struct.unpack_from("<4f", d, q); q += 16
    q += 12 + 4 + 12
    flag = d[q]; q += 1
    q += 16 + 4
    tidx = struct.unpack_from("<b", d, q)[0]; q += 1
    q += 4
    _, q = rd_text(q)
    fc = struct.unpack_from("<i", d, q)[0]; q += 4
    mats.append(dict(tidx=tidx, faces=fc))
assert sum(m["faces"] for m in mats) == ni
print(f"pmx: {nv} verts / {ni // 3} tris / {ntex} textures / {nmat} materials")

tri_mat = np.zeros(ni // 3, np.int32)
o = 0
for mi, m in enumerate(mats):
    tri_mat[o:o + m["faces"] // 3] = mi
    o += m["faces"] // 3

used = sorted({m["tidx"] for m in mats if m["tidx"] >= 0})
gid_of_tex = {t: i for i, t in enumerate(used)}
tri_grp = np.array([gid_of_tex[mats[m]["tidx"]] for m in tri_mat])
ngrp = len(used)
DETAIL = {0, 1}                                                               
OPAQUE = {0, 1, 2, 3}                                                        
NAMES = ['eye', 'face', 'down', 'up', 'bangs', 'hair', 'emo', 'cheek', 'star']

ATLAS = 1024
CELLPX = 256
INSET = 4
SPAN = CELLPX - 2 * INSET


def build_lod(cell_detail, cell_bulk, uvq):
    """Cluster each texture group on its own grid. Returns (P, N, U, I, starts, counts)."""
    parts = []
    starts = []
    counts = []
    voff = 0
    ioff = 0
    for g in range(ngrp):
        cell = 0.50 if NAMES[g] == "bangs" else (cell_detail if g in DETAIL else cell_bulk)
        tris = np.where(tri_grp == g)[0]
        if len(tris) == 0:
            starts.append(ioff); counts.append(0); continue
        ti = np.stack([idx[tris * 3], idx[tris * 3 + 1], idx[tris * 3 + 2]], 1)
        vids = np.unique(ti)
        kq = np.floor(np.clip(uv[vids], 0.0, 0.999) * uvq).astype(np.int64)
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
        tri = tri + voff
        parts.append((acc, accn, accu))
        starts.append(ioff)
        counts.append(len(tri))
        ioff += len(tri) * 3
        voff += len(uniq)
        print(f"  {NAMES[g]:6s} cell {cell:4.2f}  verts {len(uniq):5d}  tris {len(tri):5d}")
    P = np.concatenate([x[0] for x in parts])
    N = np.concatenate([x[1] for x in parts])
    U = np.concatenate([x[2] for x in parts])
    I = np.concatenate([t for t in [np.array([], np.int32)]])                              
                                                                          
    idx_parts = []
    voff = 0
    for g in range(ngrp):
        tris = np.where(tri_grp == g)[0]
        if len(tris) == 0:
            continue
        ti = np.stack([idx[tris * 3], idx[tris * 3 + 1], idx[tris * 3 + 2]], 1)
        vids = np.unique(ti)
        kq = np.floor(np.clip(uv[vids], 0.0, 0.999) * uvq).astype(np.int64)
        cell = 0.50 if NAMES[g] == "bangs" else (cell_detail if g in DETAIL else cell_bulk)
        key = np.hstack([np.floor((pos[vids] + cell * 0.5) / cell).astype(np.int64), kq])
        uniq, first_idx2, inv = np.unique(key, axis=0, return_index=True, return_inverse=True)
        acc2 = np.zeros((len(uniq), 3)); cnt2 = np.zeros(len(uniq))
        np.add.at(acc2, inv, pos[vids].astype(np.float64))
        np.add.at(cnt2, inv, 1.0)
        acc2 /= cnt2[:, None]
        remap = np.full(nv, -1, np.int64)
        remap[vids] = inv
        tri = remap[ti]
        ok = (tri[:, 0] != tri[:, 1]) & (tri[:, 1] != tri[:, 2]) & (tri[:, 0] != tri[:, 2])
        tri = tri[ok]
        if len(tri) > 0:
            p0 = acc2[tri[:, 0]]; p1 = acc2[tri[:, 1]]; p2 = acc2[tri[:, 2]]
            e = np.maximum(np.maximum(np.linalg.norm(p1 - p0, axis=1), np.linalg.norm(p2 - p1, axis=1)),
                           np.linalg.norm(p0 - p2, axis=1))
            tri = tri[e < cell * 3.5]
        idx_parts.append((tri + voff).reshape(-1))
        voff += len(uniq)
    I = np.concatenate(idx_parts)
    assert I.max() < len(P), (I.max(), len(P))
    assert len(I) == sum(counts) * 3, (len(I), sum(counts))
    return P, N, U, I, starts, counts


LODS = [
    ("near", 0.16, 0.85, 16),
    ("far",  0.16, 1.30, 8),
]

built = []
for name, cd, cb, uvq in LODS:
    print(f"LOD {name}:")
    built.append((name,) + build_lod(cd, cb, uvq))

                                                                                            
P0 = built[0][1]
mn = P0.min(0); mx = P0.max(0)
cx = (mn[0] + mx[0]) * 0.5
cz = (mn[2] + mx[2]) * 0.5
fy = mn[1]

            
art = np.zeros((ATLAS, ATLAS, 4), np.uint8)
print("atlas:")
for g, t in enumerate(used):
    cxx, cyy = g % 4, g // 4
    path = os.path.join(ROOT, texs[t].replace("\\", os.sep))
    if not os.path.exists(path):
        path = os.path.join(ROOT, "tex", os.path.basename(texs[t].replace("\\", "/")))
    im = Image.open(path).convert("RGBA").resize((SPAN, SPAN), Image.LANCZOS)
    a = np.array(im).astype(np.float32)
    rgb = a[:, :, :3].copy()
    mask = a[:, :, 3] > 0
    for _ in range(8):
        pm = np.pad(mask, 1)
        pr = np.pad(rgb * mask[:, :, None], ((1, 1), (1, 1), (0, 0)))
        cnt2 = pm[:-2, 1:-1].astype(np.int32) + pm[2:, 1:-1] + pm[1:-1, :-2] + pm[1:-1, 2:]
        acc2 = pr[:-2, 1:-1] + pr[2:, 1:-1] + pr[1:-1, :-2] + pr[1:-1, 2:]
        fill = (~mask) & (cnt2 > 0)
        rgb[fill] = acc2[fill] / np.maximum(cnt2[fill], 1)[:, None]
        mask = mask | fill
    a[:, :, :3] = rgb
    if g in OPAQUE:
        a[:, :, 3] = 255.0
    ox, oy = cxx * CELLPX + INSET, cyy * CELLPX + INSET
    art[oy:oy + SPAN, ox:ox + SPAN] = a.astype(np.uint8)
    print(f"  {NAMES[g]:6s} ({cxx},{cyy}) <- {os.path.basename(path)}")

           
blob = struct.pack("<4i", len(built), 0, 0, 0)
for name, P, N, U, I, starts, counts in built:
                                                                                    
    P = P.copy()
    P[:, 0] -= cx
    P[:, 2] -= cz
    P[:, 1] -= fy
    P[:, 2] *= -1.0
    N = N.copy()
    N[:, 2] *= -1.0
    U = U.copy()
    for g in range(ngrp):
        n = counts[g]
        if n == 0:
            continue
        vs = np.unique(I[starts[g]:starts[g] + n * 3])
        cxx, cyy = g % 4, g // 4
        U[vs, 0] = (cxx * CELLPX + INSET + np.clip(U[vs, 0], 0, 1) * (SPAN - 1)) / ATLAS
        U[vs, 1] = (cyy * CELLPX + INSET + np.clip(U[vs, 1], 0, 1) * (SPAN - 1)) / ATLAS
    head = struct.pack("<4i", len(P), int(I.size), ngrp, 0)
    body = np.concatenate([P, N, U], 1).astype(np.float64).tobytes()
    gl = b"".join(struct.pack("<2i", starts[g], counts[g]) for g in range(ngrp))
    ix = I.astype(np.uint16).tobytes()
    blob += head + body + gl + ix
    print(f"{name}: verts {len(P)} tris {I.size // 3} bytes {len(head) + len(body) + len(gl) + len(ix)}")

open(os.path.join(OUT, "iris.bin"), "wb").write(blob)
print("iris.bin", len(blob))

bgra = np.dstack([art[:, :, 2], art[:, :, 1], art[:, :, 0], art[:, :, 3]]).tobytes()
open(os.path.join(OUT, "iris_tex.bin"), "wb").write(bgra)
print("iris_tex.bin", len(bgra))
Image.fromarray(art).save(os.path.join(r"E:\FLINT-lab\apps\shoot\tools", "atlas_preview.png"))
