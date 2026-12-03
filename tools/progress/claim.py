#!/usr/bin/env python3
"""Object-level work claims for contributors (see CONTRIBUTING.md, section 2).

  claim.py list [functions.tsv]          open objects, biggest unmatched first (claimed ones marked)
  claim.py claim <object> <who>          claim an object (then commit + push tools/progress/claims.tsv)
  claim.py release <object> <who>        release your claim
  claim.py mine <who> [functions.tsv]    your claims and their unmatched functions

functions.tsv comes from compare.py --list. Claims expire after 72 h (EXPIRY_HOURS).
"""
import collections, csv, datetime, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CLAIMS = os.path.join(HERE, "claims.tsv")
EXPIRY_HOURS = 72
FIELDS = ["object", "who", "claimed_utc"]
SKIP_AREAS = {"C/C++ runtime", "Windows import stubs", "LZMA"}


def now():
    return datetime.datetime.now(datetime.timezone.utc).replace(microsecond=0)


def load_claims():
    if not os.path.exists(CLAIMS):
        return {}
    out = {}
    for r in csv.DictReader(open(CLAIMS, newline=""), delimiter="\t"):
        out[r["object"]] = r
    return out


def save_claims(claims):
    with open(CLAIMS, "w", newline="") as f:
        w = csv.DictWriter(f, FIELDS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        for k in sorted(claims):
            w.writerow({x: claims[k][x] for x in FIELDS})


def expired(c):
    t = datetime.datetime.fromisoformat(c["claimed_utc"].replace("Z", "+00:00"))
    return (now() - t).total_seconds() > EXPIRY_HOURS * 3600


def unmatched(tsv):
    rows = [r for r in csv.DictReader(open(tsv), delimiter="\t") if not r["original_va"]]
    rows = [r for r in rows if r["area"] not in SKIP_AREAS
            and not r["name"].startswith(("__ehhandler", "$L", "_$E"))]
    by = collections.defaultdict(list)
    for r in rows:
        by[r["object"]].append(r)
    return by


def main(argv):
    if len(argv) < 2:
        sys.exit(__doc__)
    cmd, args = argv[1], argv[2:]
    claims = load_claims()
    if cmd == "claim" and len(args) == 2:
        obj, who = args
        c = claims.get(obj)
        if c and c["who"] != who and not expired(c):
            sys.exit(f"{obj} is claimed by {c['who']} since {c['claimed_utc']}")
        claims[obj] = {"object": obj, "who": who, "claimed_utc": now().isoformat().replace("+00:00", "Z")}
        save_claims(claims)
        print(f"claimed {obj} for {who}; now commit and push tools/progress/claims.tsv")
    elif cmd == "release" and len(args) == 2:
        obj, who = args
        if obj not in claims or claims[obj]["who"] != who:
            sys.exit(f"{obj} is not claimed by {who}")
        del claims[obj]
        save_claims(claims)
        print(f"released {obj}")
    elif cmd == "list":
        by = unmatched(args[0] if args else "functions.tsv")
        for obj, rs in sorted(by.items(), key=lambda kv: -sum(int(r["size"]) for r in kv[1])):
            c = claims.get(obj)
            tag = "" if not c else (f"  [expired claim: {c['who']}]" if expired(c) else f"  [claimed: {c['who']}]")
            print(f"{sum(int(r['size']) for r in rs):7d} bytes  {len(rs):4d} fns  {obj}{tag}")
    elif cmd == "mine" and args:
        who = args[0]
        by = unmatched(args[1] if len(args) > 1 else "functions.tsv")
        for obj, c in sorted(claims.items()):
            if c["who"] != who:
                continue
            print(f"== {obj} (claimed {c['claimed_utc']}{', EXPIRED' if expired(c) else ''})")
            for r in sorted(by.get(obj, []), key=lambda r: -float(r["guess_similarity"] or 0)):
                print(f"   {r['size']:>5}  sim {r['guess_similarity'] or '-':>5}  {r['name']}")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv)
