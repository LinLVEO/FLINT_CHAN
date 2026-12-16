import re, sys
sys.stdout.reconfigure(encoding='utf-8', errors='backslashreplace')
H = r"E:\mingw64\x86_64-w64-mingw32\include\d3d9.h"
lines = open(H, encoding="utf-8", errors="ignore").read().split("\n")

PAT = re.compile(r"STDMETHOD_?\s*\(\s*(?:[A-Za-z_][A-Za-z0-9_]*\s*,\s*)?([A-Za-z_][A-Za-z0-9_]*)\s*\)\s*\(")

WANT = {"BeginScene", "EndScene", "Clear", "Present", "SetRenderState", "DrawPrimitiveUP",
        "DrawPrimitive", "SetFVF", "SetTransform", "SetViewport", "CreateVertexBuffer",
        "SetStreamSource", "SetIndices", "DrawIndexedPrimitive", "SetTexture", "CreateTexture",
        "SetSamplerState", "Reset", "TestCooperativeLevel", "SetVertexDeclaration",
        "CreateDevice", "GetAdapterCount", "GetDeviceCaps", "SetRenderTarget"}


def dump(iface):
    start = None
    for i, l in enumerate(lines):
        if l.startswith("DECLARE_INTERFACE_IID_(%s," % iface) or l.startswith("DECLARE_INTERFACE_(%s," % iface):
            start = i
            break
    if start is None:
        print("!! %s" % iface); return
    names = []
    for l in lines[start + 1:]:
        if l.startswith("};"):
            break
        m = PAT.search(l)
        if m:
            names.append(m.group(1))
    print("=== %s : %d methods ===" % (iface, len(names)))
    for k, n in enumerate(names):
        if n in WANT:
            print("  vtable[%3d] = %s" % (k, n))


dump("IDirect3D9")
dump("IDirect3DDevice9")
