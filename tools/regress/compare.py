#!/usr/bin/env python3
"""Compare replay traces of a candidate ROM against the reference ROM.

usage: compare.py REF_DIR CAND_DIR [--allow-fb] [--allow-load] [--verbose]

Candidate traces are made with `replay --align`, so each line names the
reference frame it lines up with (see replay.c). Per scenario this checks:

  offset changes  places where the candidate finished some work in a
                  different number of frames than the reference
                  (from NAME.trace.align)
  state windows   runs of frames whose VRAM/OAM/palette/IO/sound state differs
                  from the reference frame it lines up with
  picture-only    frames with identical state but a different picture
                  (mid-frame write timing, i.e. tearing)

A "load" is any reference frame where the palette changes: every scene and
level load rewrites the palettes, and gameplay never does. Something within
LOAD_RADIUS frames of a load counts as load-time.

Rules (exit status 0 only if every scenario passes):
  * Any state window longer than MAX_LOAD_WINDOW frames fails: the game
    logic diverged.
  * A candidate that becomes slower than the reference fails, unless
    --allow-load is given and it happens during a load.
  * A candidate that becomes faster during a load is fine (removed load lag).
    Faster outside a load fails: it means the logic skipped a frame.
  * Short state windows during a load (a load caught mid-copy) fail unless
    --allow-load.
  * Picture-only differences fail unless --allow-fb.
Everything allowed is still listed with --verbose.
"""

import os
import sys

FIELDS = ["fb", "vram", "oam", "pal", "io", "snd"]
MAX_LOAD_WINDOW = 4
LOAD_RADIUS = 45


def load_ref(path):
    with open(path) as f:
        return [line.split()[2:8] for line in f]


def load_cand(path):
    rows = []
    with open(path) as f:
        for line in f:
            p = line.split()
            rows.append((int(p[0]), p[2:8], int(p[8])))
    return rows


def load_align(path):
    out = []
    if os.path.exists(path):
        with open(path) as f:
            for line in f:
                out.append(tuple(map(int, line.split())))
    return out


def ranges(frames):
    out = []
    start = prev = None
    for f in frames:
        if start is None:
            start = prev = f
        elif f == prev + 1:
            prev = f
        else:
            out.append(f"{start}-{prev}" if start != prev else str(start))
            start = prev = f
    if start is not None:
        out.append(f"{start}-{prev}" if start != prev else str(start))
    return ",".join(out)


def check(name, ref, cand, align, allow_fb, allow_load, verbose):
    problems, notes = [], []

    loads = [i for i in range(1, len(ref)) if ref[i][3] != ref[i - 1][3]]

    def near_load(r):
        return r < LOAD_RADIUS or any(abs(r - l) <= LOAD_RADIUS for l in loads)

    # Offset changes. cand frame f was fed reference frame f + k.
    for frm, k_old, k_new, _at, lost in align:
        r = frm + k_new
        where = f"cand {frm} / ref {r}"
        extra = " (skipped a key change during the load)" if lost else ""
        if k_new < k_old:
            msg = f"slower by {k_old - k_new} frame(s) at {where}"
            if near_load(r) and allow_load:
                notes.append("load " + msg + extra)
            else:
                problems.append(msg + ("" if near_load(r) else " -- NOT during a load") + extra)
        else:
            msg = f"faster by {k_new - k_old} frame(s) at {where}"
            if near_load(r):
                notes.append("load " + msg + extra)
            else:
                problems.append(msg + " -- NOT during a load" + extra)

    # State windows and picture-only frames.
    windows, fb_only, cur = [], [], None
    for idx, (r, h, c) in enumerate(cand):
        diff = [FIELDS[k] for k in range(1, 6) if h[k] != ref[r][k]]
        if diff:
            if cur is None:
                cur = [idx, idx, set(diff)]
            else:
                cur[1] = idx
                cur[2].update(diff)
        else:
            if cur is not None:
                windows.append((cur[0], cur[1], cur[2], False))
                cur = None
            if h[0] != ref[r][0]:
                fb_only.append(r)
    if cur is not None:
        windows.append((cur[0], cur[1], cur[2], True))

    for s, e, fields, open_end in windows:
        span = f"ref {cand[s][0]}-{cand[e][0]} (cand {cand[s][2]}-{cand[e][2]})"
        desc = f"state differs {span} [{','.join(sorted(fields))}]"
        short = (e - s + 1) <= MAX_LOAD_WINDOW and not open_end
        if short and near_load(cand[s][0]):
            (notes if allow_load else problems).append("load " + desc)
        else:
            problems.append(desc + (" until the end" if open_end else ""))

    if fb_only:
        desc = f"picture-only differences in {len(fb_only)} frames: {ranges(fb_only)}"
        (notes if allow_fb else problems).append(desc)

    if cand and cand[-1][0] < len(ref) - 1 - 60:
        problems.append(f"candidate trace ends at ref frame {cand[-1][0]} of {len(ref) - 1}")

    if problems or verbose:
        print(f"{'FAIL' if problems else 'ok  '} {name}")
        for p in problems:
            print(f"       ! {p}")
        if verbose:
            for n in notes:
                print(f"         {n}")
    return not problems


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    allow_fb = "--allow-fb" in sys.argv
    allow_load = "--allow-load" in sys.argv
    verbose = "--verbose" in sys.argv
    if len(args) != 2:
        print(__doc__)
        return 2
    ref_dir, cand_dir = args
    names = sorted(n[:-6] for n in os.listdir(ref_dir) if n.endswith(".trace"))
    passed = 0
    for name in names:
        cpath = os.path.join(cand_dir, name + ".trace")
        if not os.path.exists(cpath):
            print(f"FAIL {name}: missing candidate trace")
            continue
        passed += check(name, load_ref(os.path.join(ref_dir, name + ".trace")), load_cand(cpath),
                        load_align(cpath + ".align"), allow_fb, allow_load, verbose)
    print(f"\n{passed}/{len(names)} scenarios pass")
    return 0 if passed == len(names) else 1


if __name__ == "__main__":
    sys.exit(main())
