"""Turn a disassembly listing (tools/disasm.py output) into MSVC naked __asm functions.

Used for the hand-written assembly modules of Blast.exe (the terrain renderer, 0x40d0a0-0x40ea0f).

    python tools/asm2inline.py listing.asm spec.json > out.inc

spec.json:
    {"functions": {"0x40d0a0": "DrawCell", ...},          # entry -> C name; a function runs to
                                                          # the next entry
     "symbols":   {"0x4421f8": "s_byFlameColor", ...},    # memory operands [0xADDR]
     "offsets":   {"0x4881d0": "g_nHorizon"},             # immediates: mov reg, 0xADDR
     "tables":    {"0x42d678": "s_pfnDrawType"},          # [reg*4 + 0xADDR]
     "skip":      ["0x40e3a0"]}                           # entries written by hand

Each branch target gets a label L<addr>; branches out of their function are reported as errors.
"""
import json
import re
import sys


def main():
    lines = open(sys.argv[1]).read().splitlines()
    spec = json.load(open(sys.argv[2]))
    funcs = {int(k, 16): v for k, v in spec["functions"].items()}
    syms = {int(k, 16): v for k, v in spec.get("symbols", {}).items()}
    offs = {int(k, 16): v for k, v in spec.get("offsets", {}).items()}
    tabs = {int(k, 16): v for k, v in spec.get("tables", {}).items()}
    skip = {int(k, 16) for k in spec.get("skip", [])}

    insns = []
    for ln in lines:
        m = re.match(r"([0-9a-f]+):\s+(\S+)\s*(.*)$", ln)
        if not m:
            continue
        addr = int(m.group(1), 16)
        op = m.group(2)
        args = m.group(3).split(";")[0].strip()
        if op == "nop":
            continue
        insns.append((addr, op, args))

    starts = sorted(funcs)
    def owner(a):
        f = None
        for s in starts:
            if s <= a:
                f = s
        return f

    targets = set()
    for addr, op, args in insns:
        if op.startswith("j") and re.fullmatch(r"0x[0-9a-f]+", args):
            t = int(args, 16)
            if owner(t) != owner(addr):
                sys.exit("branch out of function at %x -> %x" % (addr, t))
            targets.add(t)

    out = []
    cur = None
    for addr, op, args in insns:
        f = owner(addr)
        if f != cur:
            if cur is not None and cur not in skip:
                out.append("    }\n}\n")
            cur = f
            if f in skip:
                continue
            out.append("// 0x%x\n__declspec(naked) void %s(void)\n{\n    __asm {\n" % (f, funcs[f]))
        if f in skip:
            continue
        if addr in targets:
            out.append("L%x:\n" % addr)

        def repl_mem(m):
            a = int(m.group(1), 16)
            if a in syms:
                return "[" + syms[a] + "]"
            sys.exit("unknown memory operand %x at %x" % (a, addr))
        def repl_tab(m):
            a = int(m.group(2), 16)
            if a not in tabs:
                sys.exit("unknown table %x at %x" % (a, addr))
            return "[%s + %s]" % (tabs[a], m.group(1))

        if op.startswith("j") and re.fullmatch(r"0x[0-9a-f]+", args):
            args = "L%x" % int(args, 16)
        elif op == "call" and re.fullmatch(r"0x[0-9a-f]+", args):
            t = int(args, 16)
            if t not in funcs:
                sys.exit("call to unknown %x at %x" % (t, addr))
            args = funcs[t]
        else:
            args = re.sub(r"\[(\w+\*\d) \+ (0x[0-9a-f]+)\]", repl_tab, args)
            args = re.sub(r"\[(0x[0-9a-f]{6})\]", repl_mem, args)
            m = re.fullmatch(r"(\w+), (0x[0-9a-f]+)", args)
            if m and int(m.group(2), 16) in offs:
                args = "%s, offset %s" % (m.group(1), offs[int(m.group(2), 16)])
            if re.search(r"0x4[0-9a-f]{5}", args):
                sys.exit("unconverted address at %x: %s %s" % (addr, op, args))
        out.append(("        %-6s %s" % (op, args)).rstrip() + "\n")
    if cur is not None and cur not in skip:
        out.append("    }\n}\n")
    sys.stdout.write("".join(out))


if __name__ == "__main__":
    main()
