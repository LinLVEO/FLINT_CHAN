import struct, sys, os, json

sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")

PMX = r"D:\MMD\Model\IRIS\IRIS.pmx"
d = open(PMX, "rb").read()
print("size", len(d))
print("head", d[:24].hex(" "))

p = 4
ver = struct.unpack_from("<f", d, p)[0]; p += 4
print("ver", ver)
globals_ = list(d[9:17])
print("globals at 9", globals_)

ENC = globals_[0]
ADD_UV = globals_[1]
VTX_IDX = globals_[2]
TEX_IDX = globals_[3]
MAT_IDX = globals_[4]
BONE_IDX = globals_[5]
MORPH_IDX = globals_[6]
RIGID_IDX = globals_[7]
print(dict(ENC=ENC, ADD_UV=ADD_UV, VTX_IDX=VTX_IDX, TEX_IDX=TEX_IDX, MAT_IDX=MAT_IDX,
           BONE_IDX=BONE_IDX, MORPH_IDX=MORPH_IDX, RIGID_IDX=RIGID_IDX))

p = 17

def read_text(p):
    n = struct.unpack_from("<i", d, p)[0]; p += 4
    raw = d[p:p+n]; p += n
    if ENC == 0:
        return raw.decode("utf-16-le", "replace"), p
    return raw.decode("utf-8", "replace"), p

for label in ("name", "ename", "comment", "ecomment"):
    t, p = read_text(p)
    print(label, "=", t[:60].replace("\n", " | "))

nv = struct.unpack_from("<i", d, p)[0]; p += 4
print("nv", nv)
vstart = p

                                                                                    
WEIGHT_FIXED = 12 + 12 + 8 + 16 * ADD_UV                          
EDEF = {0: 0, 1: 16, 2: 32, 4: 48}                                                           

q = vstart
types = {}
first = None
for i in range(nv):
    base = q
    wt = d[q + WEIGHT_FIXED]
    types[wt] = types.get(wt, 0) + 1
    if first is None:
        first = (base, struct.unpack_from("<3f", d, q), wt)
    q = base + WEIGHT_FIXED + 1
    if wt == 0:
        q += VTX_IDX
    elif wt == 1:
        q += VTX_IDX * 2 + 4
    elif wt == 2 or wt == 4:
        q += VTX_IDX * 4 + 16
    elif wt == 3:
        q += VTX_IDX * 2 + 40
    else:
        print("unknown weight type", wt, "at vertex", i, "byte", q)
        break
    q += 4              

print("first vertex", first)
print("weight types", types)
print("vertex bytes", q - vstart, "expected ~", nv * (WEIGHT_FIXED + 1 + 4 + VTX_IDX * 4 + 16))

       
ni = struct.unpack_from("<i", d, q)[0]; q += 4
print("ni (face index count)", ni, "tris", ni // 3)
fstart = q
print("first 9 indices", struct.unpack_from("<9H", d, fstart))
q += ni * 2

ntex = struct.unpack_from("<i", d, q)[0]; q += 4
print("ntex", ntex)
tex = []
for i in range(ntex):
    t, q = read_text(q)
    tex.append(t)
    print("  tex", i, t)

nmat = struct.unpack_from("<i", d, q)[0]; q += 4
print("nmat", nmat)
mats = []
for i in range(nmat):
    mname, q = read_text(q)
    men, q = read_text(q)
    diff = struct.unpack_from("<4f", d, q); q += 16
    spec = struct.unpack_from("<3f", d, q); q += 12
    sstr = struct.unpack_from("<f", d, q)[0]; q += 4
    amb = struct.unpack_from("<3f", d, q); q += 12
    flag = d[q]; q += 1
    ecol = struct.unpack_from("<4f", d, q); q += 16
    esize = struct.unpack_from("<f", d, q)[0]; q += 4
    tidx = struct.unpack_from("<b", d, q)[0]; q += 1
    sidx = struct.unpack_from("<b", d, q)[0]; q += 1
    sflag = d[q]; q += 1
    toonflag = d[q]; q += 1
    if toonflag == 1:
        toon = struct.unpack_from("<b", d, q)[0]; q += 1
    else:
        toon = struct.unpack_from("<b", d, q)[0]; q += 1
    memo, q = read_text(q)
    fcount = struct.unpack_from("<i", d, q)[0]; q += 4
    mats.append(dict(i=i, name=mname, en=men, diff=diff, flag=flag, tex=tidx, sphere=sidx,
                     sflag=sflag, esize=esize, faces=fcount, memo=memo))
    print(f"  mat {i:2d} tris={fcount//3:6d} tex={tidx:3d} alpha={diff[3]:.2f} "
          f"flag=0x{flag:02x} ecol={ecol[3]:.2f} esize={esize:.2f} {mname!r}")

tot = sum(m["faces"] for m in mats)
print("material face total", tot, "== ni", ni, tot == ni)

json.dump(dict(tex=tex, mats=mats, nv=nv, ni=ni), open(r"E:\FLINT-lab\apps\shoot\tools\pmx_mats.json", "w", encoding="utf-8"), ensure_ascii=False, indent=1)
print("saved pmx_mats.json")
