#!/usr/bin/env python3
"""Byte-match a rebuilt samp.dll against the original SA-MP 0.3.7-R5 samp.dll.

For every function in the rebuilt DLL (start/size from the linker map) look for the same
bytes in the original .text. Absolute addresses (base relocations) and E8/E9 call/jmp
displacements are masked on both sides, since they move whenever code moves.
A function counts as matching when its masked bytes appear in the original at a function
start not already taken. Output: JSON for decompilati.onl (+ per-area breakdown).

Usage: compare.py <original.dll> <rebuilt.dll> <rebuilt.map> [--json out.json] [--list out.tsv]
"""
import collections, json, re, struct, sys, hashlib

ORIG, BUILT, MAP = sys.argv[1:4]
opts = dict(zip(sys.argv[4::2], sys.argv[5::2]))


def load(path):
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    optsz = struct.unpack_from("<H", d, pe + 20)[0]
    opt = pe + 24
    base = struct.unpack_from("<I", d, opt + 28)[0]
    reloc_rva, reloc_size = struct.unpack_from("<II", d, opt + 96 + 5 * 8)
    secs = []
    for i in range(nsec):
        o = opt + optsz + 40 * i
        name = d[o:o + 8].rstrip(b"\0").decode()
        vs, va, rs, ra = struct.unpack_from("<IIII", d, o + 8)
        secs.append((name, va, vs, ra, rs))

    def rva2off(rva):
        for _, va, vs, ra, rs in secs:
            if va <= rva < va + max(vs, rs):
                return ra + rva - va
        return None

    text = next(s for s in secs if s[0] == ".text")
    _, tva, tvs, tra, _ = text
    code = bytearray(d[tra:tra + tvs])
    mask = bytearray(len(code))
    # base relocations -> mask the 4 address bytes
    off = rva2off(reloc_rva); end = off + reloc_size
    while off < end:
        page, size = struct.unpack_from("<II", d, off)
        if size < 8: break
        for i in range((size - 8) // 2):
            e = struct.unpack_from("<H", d, off + 8 + 2 * i)[0]
            if e >> 12 == 3:
                r = page + (e & 0xFFF) - tva
                if 0 <= r < len(code):
                    for k in range(4):
                        if r + k < len(code): mask[r + k] = 1
        off += size
    return dict(base=base, tva=tva, code=code, mask=mask)


def masked(img, start, size):
    """Bytes with relocations and E8/E9 rel32 targets replaced by 0."""
    code, mask = img["code"], img["mask"]
    out = bytearray(code[start:start + size])
    for i in range(size):
        if mask[start + i]: out[i] = 0
    i = 0
    while i < size:
        if not mask[start + i] and out[i] in (0xE8, 0xE9) and i + 5 <= size:
            out[i + 1:i + 5] = b"\0\0\0\0"; i += 5
        else:
            i += 1
    return bytes(out)


orig, built = load(ORIG), load(BUILT)

# ---- rebuilt functions from the map file (section 0001 = .text)
syms = []
for line in open(MAP, encoding="latin-1"):
    m = re.match(r"\s*0001:([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f?)\s*(i?)\s*(\S*)", line)
    if m:
        off, name, rva_base, f, _, obj = m.groups()
        syms.append((int(off, 16), name, obj))
syms = sorted(x for x in syms if x[0] < len(built["code"]))
funcs = []
for i, (off, name, obj) in enumerate(syms):
    nxt = syms[i + 1][0] if i + 1 < len(syms) else len(built["code"])
    size = nxt - off
    # drop alignment padding
    while size > 0 and built["code"][off + size - 1] in (0xCC, 0x90) and not built["mask"][off + size - 1]:
        size -= 1
    if size > 0:
        funcs.append((off, size, name, obj))


def area(obj):
    o = obj.lower()
    if ":" in o:  # lib:object
        lib = o.split(":")[0].removesuffix(".lib")
        return {"raknet": "RakNet", "zlib": "zlib", "lzma": "LZMA", "detours": "Detours",
                "libcmt": "C/C++ runtime", "libcpmt": "C/C++ runtime", "oldnames": "C/C++ runtime"}.get(lib, "Windows import stubs")
    if o.startswith(("dxut", "d3dutil", "dxutil", "dxstdafx")): return "DXUT"
    return "SA-MP client"


# ---- index original: every byte position, keyed by first 12 masked bytes
ocode = orig["code"]
omasked = masked(orig, 0, len(ocode))
KEY = 12
index = collections.defaultdict(list)
for i in range(len(omasked) - KEY):
    index[omasked[i:i + KEY]].append(i)

taken = bytearray(len(ocode))
results = []
for off, size, name, obj in sorted(funcs, key=lambda f: -f[1]):  # big first: avoids small ones stealing spots
    mb = masked(built, off, size)
    hit = None
    if size >= KEY:
        for cand in index.get(mb[:KEY], ()):
            # short functions: only at a 16-byte aligned original start (avoids chance hits)
            if not taken[cand] and (size >= 48 or cand % 16 == 0) and omasked[cand:cand + size] == mb:
                hit = cand; break
    else:
        # short functions: only at a free 16-byte aligned original start (avoids chance hits);
        # import thunks (jmp [__imp_X]) sit back to back, so any free thunk slot counts
        thunk = mb == b"\xff\x25\0\0\0\0"
        pos = omasked.find(mb)
        while pos != -1 and (taken[pos] or (pos % 16 and not thunk) or (thunk and not orig["mask"][pos + 2])):
            pos = omasked.find(mb, pos + 1)
        hit = pos if pos != -1 else None
    if hit is not None:
        taken[hit:hit + size] = b"\1" * size
    results.append((name, obj, area(obj), size, built["tva"] + built["base"] + off,
                    (orig["tva"] + orig["base"] + hit) if hit is not None else None))

# ---- guess the original counterpart of every unmatched function
# Original function starts: matched starts + call targets that follow padding/ret.
starts = set(r[5] - orig["tva"] - orig["base"] for r in results if r[5] is not None)
i = 0
while i < len(ocode) - 5:
    if ocode[i] == 0xE8 and not orig["mask"][i + 1]:
        t = i + 5 + struct.unpack_from("<i", ocode, i + 1)[0]
        if 0 < t < len(ocode) and ocode[t - 1] in (0xCC, 0x90, 0xC3):
            starts.add(t)
    i += 1
starts = sorted(starts)
ends = {a: b for a, b in zip(starts, starts[1:] + [len(ocode)])}
for a in list(ends):  # drop trailing padding
    e = ends[a]
    while e > a and ocode[e - 1] in (0xCC, 0x90): e -= 1
    ends[a] = e
B, O = built["tva"] + built["base"], orig["tva"] + orig["base"]
order = sorted(range(len(results)), key=lambda k: results[k][4])
anchors, last = [], -1
for k in order:  # matched functions that keep the original order
    if results[k][5] is not None and results[k][5] > last:
        anchors.append(k); last = results[k][5]
guess = {}
bounds = [(None, None)] + [(results[k][4], results[k][5]) for k in anchors] + [(None, None)]
import bisect
for (pa, po), (na, no) in zip(bounds, bounds[1:]):
    lo_b = (pa or B) ; hi_b = (na or B + len(built["code"]))
    lo_o = (po or O) ; hi_o = (no or O + len(ocode))
    us = [k for k in order if results[k][5] is None and lo_b < results[k][4] < hi_b] if pa or na else []
    cand = [s for s in starts[bisect.bisect_right(starts, lo_o - O):bisect.bisect_left(starts, hi_o - O)]]
    used = set()
    for k in us:
        rel = (results[k][4] - lo_b) / max(1, hi_b - lo_b)
        want = lo_o - O + rel * (hi_o - lo_o)
        best = min((c for c in cand if c not in used), key=lambda c: abs(c - want), default=None)
        if best is not None:
            used.add(best); guess[k] = (O + best, ends[best] - best)

# ---- totals (bytes of original .text that our functions reproduce exactly)
orig_code = len(ocode)
padding = sum(1 for b in ocode if b == 0xCC)  # rough: int3 alignment filler
total = orig_code
matching = sum(r[3] for r in results if r[5] is not None)
built_unmatched = sum(r[3] for r in results if r[5] is None)
non_matching = min(built_unmatched, total - matching)
fn_total, fn_match = len(results), sum(1 for r in results if r[5] is not None)

areas = collections.OrderedDict()
for r in results:
    a = areas.setdefault(r[2], {"total": 0, "matching": 0, "non_matching": 0})
    a["total"] += r[3]
    if r[5] is not None: a["matching"] += r[3]
    else: a["non_matching"] += r[3]

report = {
    "unit": "bytes",
    "code": {"total": total, "matching": matching, "non_matching": non_matching},
    "functions": {"total": fn_total, "matching": fn_match},
    "areas": [{"name": k, "code": v} for k, v in sorted(areas.items(), key=lambda kv: -kv[1]["total"])],
}
print(f"original .text {total} bytes; rebuilt functions {fn_total}, matching {fn_match}")
print(f"matching bytes {matching} ({100*matching/total:.2f}%), non-matching rebuilt bytes {built_unmatched}")
for a in report["areas"]:
    c = a["code"]; print(f"  {a['name']:16} {c['matching']:>8}/{c['total']:<8} {100*c['matching']/max(1,c['total']):6.2f}%")
if "--json" in opts or "--json" in sys.argv:
    json.dump(report, open(opts["--json"], "w"), indent=1)
if "--list" in opts:
    with open(opts["--list"], "w") as f:
        f.write("name\tobject\tarea\tsize\trebuilt_va\toriginal_va\tguess_va\tguess_size\n")
        for k in order:
            r = results[k]; g = guess.get(k)
            f.write(f"{r[0]}\t{r[1]}\t{r[2]}\t{r[3]}\t{r[4]:08x}\t{'' if r[5] is None else format(r[5], '08x')}"
                    f"\t{'' if not g else format(g[0], '08x')}\t{'' if not g else g[1]}\n")
