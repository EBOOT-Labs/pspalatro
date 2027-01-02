#!/usr/bin/env python3
"""Host-side audit of the #2667/#2684 compiler-flag bisect (issue #63).

The shipped PSP flags are `-O3 -fno-tree-vectorize -fno-tree-slp-vectorize`
because on hardware (PSP-3000, 6.61/ARK-4) `-O2` with SLP on died at the
first INGAME update and `-Ofast` with vectorisation off died at the
menu->blinds transition (docs/changes/CHG-2667-optimization-flags-poweroff.md).
Slices 1-3 of docs/plans/2684-slp-fastmath-miscompile.md inspected the SLP
report and a few candidate sites by hand; the reports lived in a gitignored
build/2684/ directory of a worktree that is gone. This script regenerates
them and runs the elimination audits mechanically:

  * compile the unity TU (src/main.c) at shipped / -O2+SLP / -O2-noslp /
    -Ofast-noslp with psp-gcc, using the Makefile's own compile line
    (`make -n src/main.o`) with only the optimisation flags swapped;
  * count SLP sites from -fopt-info-vec-all and list the top ones;
  * scan the -O2+SLP disassembly for widened accesses (lw/sw/lh/lhu/sh/
    lwc1/swc1) whose immediate offset is not a multiple of the access size
    -- the shape a misaligned Allegrex fault would have to take at the
    encoding level;
  * count `ins` per build (the SLP packing instruction) and which functions
    carry it in the shipped object;
  * compare lwl/lwr/swl/swr sets between SLP-on and SLP-off at -O2;
  * count volatile refusals in the vectoriser report;
  * rank functions by float-mnemonic delta between shipped and -Ofast.

What this cannot do: convict the faulting instruction. That needs PSP
hardware (slice 4, scripts/2667-bisect-build.sh). A clean run here narrows
the hypothesis space; it is not evidence to relax the shipped flags.

Usage:
  python3 scripts/analyze-2667-flags.py [--force] [--outdir build/2684]
  python3 scripts/analyze-2667-flags.py --selftest

Exit codes: 0 audit complete (or selftest passed), 1 selftest failure or a
compile/report failure, 2 environment missing (no psp-gcc / psp-objdump --
the same not-judged convention as scripts/check-toolchain-env.sh).
Objects and reports land in the gitignored outdir; nothing in the tree is
modified.
"""

import argparse
import collections
import json
import os
import re
import shlex
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Natural access size per widened mnemonic the SLP/backend expansion emits.
WIDENED_SIZE = {
    "sh": 2, "lh": 2, "lhu": 2,
    "sw": 4, "lw": 4, "lwc1": 4, "swc1": 4,
    "ldc1": 8, "sdc1": 8,
}
UNALIGNED_SEQ = ("lwl", "lwr", "swl", "swr")
FP_MNEMONICS = {
    "div.s", "sqrt.s", "c.le.s", "c.lt.s", "c.eq.s", "abs.s", "neg.s",
    "round.w.s", "trunc.w.s", "cvt.s.w", "cvt.w.s",
    "bc1t", "bc1f", "bc1tl", "bc1fl", "mul.s", "add.s", "sub.s", "mov.s",
}

FUNC_RE = re.compile(r"^[0-9a-f]+ <(.+)>:")
INSN_RE = re.compile(r"\s*[0-9a-f]+:\s+[0-9a-f]{8}\s+(.*\S)\s*(?:<.*>)?$")
OFFSET_RE = re.compile(r"(-?\d+)\((\w+)\)")


def parse_objdump(text):
    """{function: [insn, ...]} from `psp-objdump -d` output."""
    funcs = {}
    cur = None
    for ln in text.splitlines():
        m = FUNC_RE.match(ln)
        if m:
            cur = m.group(1)
            funcs.setdefault(cur, [])
            continue
        m = INSN_RE.match(ln.rstrip())
        if m and cur:
            funcs[cur].append(m.group(1).strip())
    return funcs


def misaligned_immediates(funcs):
    """Widened accesses whose immediate offset breaks natural alignment.

    A zero result does not prove every SLP access is aligned (a base
    register can carry the odd part), but a hit here is a provable fault
    shape, and its absence across the whole unity object is the audit the
    hand pass only sampled.
    """
    hits = []
    for fn, insns in funcs.items():
        for ins in insns:
            mn = ins.split()[0]
            size = WIDENED_SIZE.get(mn)
            if size is None:
                continue
            m = OFFSET_RE.search(ins)
            if m and int(m.group(1)) % size != 0:
                hits.append((fn, ins))
    return hits


def ins_inventory(funcs):
    inv = {}
    for fn, insns in funcs.items():
        n = sum(1 for i in insns if i.split()[0] == "ins")
        if n:
            inv[fn] = n
    return inv


def unaligned_seq_counts(funcs):
    counts = collections.Counter()
    per_func = {}
    for fn, insns in funcs.items():
        n = 0
        for ins in insns:
            if ins.split()[0] in UNALIGNED_SEQ:
                counts[ins.split()[0]] += 1
                n += 1
        if n:
            per_func[fn] = n
    return counts, per_func


def slp_report_stats(text):
    sites = collections.Counter()
    loop_sites = 0
    volatile_refusals = 0
    for ln in text.splitlines():
        m = re.match(r"^(\S+\.c):(\d+):\d+: optimized: basic block part vectorized", ln)
        if m:
            sites[(m.group(1), int(m.group(2)))] += 1
        elif "optimized: loop vectorized" in ln:
            loop_sites += 1
        elif "missed: not vectorized: volatile type" in ln:
            volatile_refusals += 1
    return {
        "basic_block_instances": sum(sites.values()),
        "loop_vectorized": loop_sites,
        "volatile_refusals": volatile_refusals,
        "top_sites": [
            {"file": f, "line": line, "count": n}
            for (f, line), n in sites.most_common(10)
        ],
    }


def fp_delta_ranking(a_funcs, b_funcs, limit=10):
    rows = []
    for fn in set(a_funcs) | set(b_funcs):
        ca = collections.Counter(i.split()[0] for i in a_funcs.get(fn, []))
        cb = collections.Counter(i.split()[0] for i in b_funcs.get(fn, []))
        delta = {k: cb[k] - ca[k] for k in FP_MNEMONICS if cb[k] != ca[k]}
        score = sum(abs(v) for v in delta.values())
        if score:
            rows.append((score, fn, delta))
    rows.sort(key=lambda r: (-r[0], r[1]))
    return [
        {"function": fn, "score": score, "delta": delta}
        for score, fn, delta in rows[:limit]
    ]


# --------------------------------------------------------------------------
# fixture selftest (no compiler, no tree): drives every parser above.

OBJDUMP_FIXTURE = """\
build/2684/unity-O2.o:     file format elf32-littlemips

Disassembly of section .text.demo:

00000000 <demo>:
   0:\t8c820000 \tlw\tv0,0(a0)
   4:\tac820002 \tsw\tv0,2(a1)
   8:\ta4a20003 \tsh\tv0,3(a1)
   c:\t7cc33804 \tins\tv1,a2,0x0,0x8
  10:\t00000000 \tlwl\tv0,1(a0)
  14:\t00000000 \tlwr\tv0,2(a0)
  18:\t00000000 \tjl\tra

00000000 <quiet>:
   0:\t03e00008 \tjr\tra
"""

VEC_FIXTURE = """\
src/ui/ui.c:91:17: optimized: basic block part vectorized using 2 byte vectors
src/ui/ui.c:91:17: optimized: basic block part vectorized using 2 byte vectors
src/audio.c:373:30: optimized: basic block part vectorized using 2 byte vectors
src/audio.c:363:35: optimized: loop vectorized
src/audio.c:689:27: missed: not vectorized: volatile type: x ={v} y;
"""


def run_selftest():
    fails = []

    def check(label, cond):
        print(f"  {'ok' if cond else 'FAIL'}: {label}")
        if not cond:
            fails.append(label)

    funcs = parse_objdump(OBJDUMP_FIXTURE)
    hits = misaligned_immediates(funcs)
    check("misaligned scan flags sw@2 and sh@3, not lw@0",
          [h[1].split()[0] for h in hits] == ["sw", "sh"])
    check("ins inventory finds the one ins in demo",
          ins_inventory(funcs) == {"demo": 1})
    counts, per_func = unaligned_seq_counts(funcs)
    check("lwl/lwr counted, quiet has none",
          counts == collections.Counter({"lwl": 1, "lwr": 1})
          and per_func == {"demo": 2})

    stats = slp_report_stats(VEC_FIXTURE)
    check("vec report: 3 BB instances, 1 loop, 1 volatile refusal",
          stats["basic_block_instances"] == 3
          and stats["loop_vectorized"] == 1
          and stats["volatile_refusals"] == 1)
    check("vec report: top site is ui.c:91 x2",
          stats["top_sites"][0] == {"file": "src/ui/ui.c", "line": 91, "count": 2})

    a = {"f": ["div.s $f0,$f1,$f2", "add.s $f0,$f1,$f2"]}
    b = {"f": ["mul.s $f0,$f1,$f2"], "g": ["div.s $f0,$f1,$f2"]}
    ranking = fp_delta_ranking(a, b)
    check("fp delta ranks f (div+add->mul) above g",
          [r["function"] for r in ranking] == ["f", "g"]
          and ranking[0]["delta"] == {"div.s": -1, "add.s": -1, "mul.s": 1})

    if fails:
        print(f"analyze-2667-flags --selftest: {len(fails)} failure(s)")
        return 1
    print("analyze-2667-flags --selftest: all cases passed")
    return 0


# --------------------------------------------------------------------------
# variant compilation

def base_compile_line(outdir):
    """The Makefile's own src/main.o compile line, via `make -n`."""
    gen = os.path.join(ROOT, "build/generated/tex_manifest.h")
    if not os.path.exists(gen):
        subprocess.run(
            [sys.executable, "tools/build_textures.py", "--outdir", "build/generated"],
            cwd=ROOT, check=True, capture_output=True, text=True)
    proc = subprocess.run(["make", "-n", "src/main.o"], cwd=ROOT,
                          capture_output=True, text=True)
    for ln in proc.stdout.splitlines():
        if " -c -o src/main.o " in ln or ln.rstrip().endswith("-c -o src/main.o src/main.c"):
            return shlex.split(ln)
    raise RuntimeError("could not extract the src/main.o recipe from `make -n src/main.o`")


def variant_command(base, opt_flag, drop_slp_off, obj_path, vec_path=None):
    """Swap only the optimisation flags; everything else is the Makefile's."""
    cmd = []
    skip_next = False
    for tok in base:
        if skip_next:
            skip_next = False
            continue
        if tok in ("-MMD", "-MP"):
            continue
        if tok == "src/main.o" or tok == "src/main.c":
            continue
        if re.fullmatch(r"-O[0-9sgz]*|-Ofast", tok):
            cmd.append(opt_flag)
            continue
        if drop_slp_off and tok in ("-fno-tree-vectorize", "-fno-tree-slp-vectorize"):
            continue
        cmd.append(tok)
    cmd += ["-c", "-o", obj_path, "src/main.c"]
    if vec_path:
        cmd.append(f"-fopt-info-vec-all={vec_path}")
    return cmd


VARIANTS = {
    # name: (opt flag, drop the shipped -fno-tree-* pair, keep vec report?)
    "shipped": ("-O3", False, False),
    "o2-slp": ("-O2", True, True),
    "o2-noslp": ("-O2", False, False),
    "ofast-noslp": ("-Ofast", False, False),
}


def compile_variant(name, base, outdir, force):
    opt, drop, want_vec = VARIANTS[name]
    obj = os.path.join(outdir, f"unity-{name}.o")
    vec = os.path.join(outdir, "O2-slp.vec") if want_vec else None
    if os.path.exists(obj) and not force:
        print(f"  {name}: cached {obj}")
        return obj, vec
    cmd = variant_command(base, opt, drop, obj, vec)
    if vec and os.path.exists(vec):
        # -fopt-info appends to its file; a stale report would double-count.
        os.unlink(vec)
    print(f"  {name}: compiling ({opt}{', SLP on' if drop else ''}) ...")
    proc = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(
            f"psp-gcc failed for variant {name}:\n{proc.stderr[-2000:]}")
    return obj, vec


def disassemble(obj_path, asm_path):
    with open(asm_path, "w") as fh:
        proc = subprocess.run(["psp-objdump", "-d", obj_path],
                              cwd=ROOT, stdout=fh, stderr=subprocess.PIPE, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"psp-objdump failed for {obj_path}: {proc.stderr[-2000:]}")
    with open(asm_path) as fh:
        return parse_objdump(fh.read())


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--selftest", action="store_true",
                    help="run the fixture selftest (no compiler needed)")
    ap.add_argument("--force", action="store_true",
                    help="recompile even if the .o is cached in --outdir")
    ap.add_argument("--outdir", default="build/2684",
                    help="gitignored output directory (default build/2684)")
    args = ap.parse_args()

    if args.selftest:
        return run_selftest()

    for tool in ("psp-gcc", "psp-objdump", "psp-config"):
        if not shutil.which(tool):
            print(f"analyze-2667-flags: env-missing: {tool} not on PATH; "
                  "the audit cannot run without a PSPSDK toolchain", file=sys.stderr)
            return 2

    outdir = args.outdir if os.path.isabs(args.outdir) else os.path.join(ROOT, args.outdir)
    os.makedirs(outdir, exist_ok=True)
    try:
        base = base_compile_line(outdir)
        funcs = {}
        vec_text = ""
        for name in VARIANTS:
            obj, vec = compile_variant(name, base, outdir, args.force)
            funcs[name] = disassemble(obj, os.path.join(outdir, f"{name}.asm"))
            if vec and os.path.exists(vec):
                with open(vec) as fh:
                    vec_text = fh.read()
    except (RuntimeError, subprocess.CalledProcessError) as exc:
        print(f"analyze-2667-flags: {exc}", file=sys.stderr)
        return 1

    slp_stats = slp_report_stats(vec_text)
    mis = misaligned_immediates(funcs["o2-slp"])
    ins_by_build = {name: ins_inventory(f) for name, f in funcs.items()}
    seq_slp, per_slp = unaligned_seq_counts(funcs["o2-slp"])
    seq_noslp, per_noslp = unaligned_seq_counts(funcs["o2-noslp"])

    report = {
        "slp": slp_stats,
        "misaligned_immediates_o2_slp": [{"function": f, "insn": i} for f, i in mis],
        "ins_totals": {n: sum(inv.values()) for n, inv in ins_by_build.items()},
        "ins_functions_shipped": dict(sorted(ins_by_build["shipped"].items(),
                                             key=lambda kv: -kv[1])),
        "unaligned_seq_o2_slp": dict(seq_slp),
        "unaligned_seq_o2_noslp": dict(seq_noslp),
        "unaligned_seq_same_at_o2": dict(seq_slp) == dict(seq_noslp)
        and per_slp == per_noslp,
        "fp_delta_ofast_vs_shipped_top": fp_delta_ranking(funcs["shipped"],
                                                          funcs["ofast-noslp"]),
    }
    with open(os.path.join(outdir, "2667-flags-report.json"), "w") as fh:
        json.dump(report, fh, indent=2)

    md = [
        "# #2667/#2684 flag audit (generated by scripts/analyze-2667-flags.py)",
        "",
        "Host-side only: this narrows the hypothesis space. It does not convict",
        "the faulting instruction and is not evidence to relax the shipped flags;",
        "that is slice 4 on PSP hardware (scripts/2667-bisect-build.sh).",
        "",
        f"- SLP basic-block instances at -O2: {slp_stats['basic_block_instances']}"
        f" (loop vectorised: {slp_stats['loop_vectorized']},"
        f" volatile refusals: {slp_stats['volatile_refusals']})",
        "- top SLP sites: " + ", ".join(
            f"{s['file']}:{s['line']} x{s['count']}" for s in slp_stats["top_sites"][:5]),
        f"- widened accesses with misaligned immediate in the -O2+SLP object: {len(mis)}"
        + (" (each needs a provenance read: an odd immediate can fold even "
           "through a base register the compiler offset by the complement)"
           if mis else ""),
        "- `ins` totals: " + ", ".join(
            f"{n}={t}" for n, t in report["ins_totals"].items()),
        "- lwl/lwr/swl/swr at -O2 identical SLP on/off (totals and per-function): "
        + ("yes" if report["unaligned_seq_same_at_o2"] else "NO"),
        "",
        *[f"- misaligned-immediate hit: {h['function']}: `{h['insn']}`" for h in report["misaligned_immediates_o2_slp"]],
        "",
        "## Functions carrying `ins` in the shipped object (top 15)",
        "",
        *[f"- {n} x {f}" for f, n in list(report["ins_functions_shipped"].items())[:15]],
        "",
        "## Largest float-mnemonic deltas, -Ofast vs shipped (both no-vectorize)",
        "",
        *[f"- {r['function']} score={r['score']} delta={r['delta']}"
          for r in report["fp_delta_ofast_vs_shipped_top"]],
        "",
    ]
    with open(os.path.join(outdir, "2667-flags-report.md"), "w") as fh:
        fh.write("\n".join(md))

    print(f"SLP basic-block instances (-O2): {slp_stats['basic_block_instances']}; "
          f"loop vectorised: {slp_stats['loop_vectorized']}; "
          f"volatile refusals: {slp_stats['volatile_refusals']}")
    print(f"misaligned-immediate widened accesses in -O2+SLP object: {len(mis)}")
    print("ins totals: " + ", ".join(f"{n}={t}" for n, t in report["ins_totals"].items()))
    print("lwl/lwr/swl/swr identical SLP on/off at -O2: "
          + ("yes" if report["unaligned_seq_same_at_o2"] else "NO"))
    print(f"report: {os.path.join(outdir, '2667-flags-report.md')}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
