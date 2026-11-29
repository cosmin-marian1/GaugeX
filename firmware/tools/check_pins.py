#!/usr/bin/env python3
"""Parity check: firmware/include/board_pins.h vs the KiCad netlist.

Two independent checks per signal:
  1. header `_PAD`      == U1 pad on the net named after the signal
  2. header `_PORT/_PIN` == STM32G474CB UFQFPN48 pad -> port/pin (table below)

Exit 0 if everything matches, 1 otherwise.

Usage:
  python3 firmware/tools/check_pins.py                 # exports netlist via kicad-cli
  python3 firmware/tools/check_pins.py --netlist x.net # uses a pre-exported netlist
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile

# STM32G474CB UFQFPN48 pad -> (port, pin), used signals only.
# From DS12288 pin definitions; cross-checked in pcb/review/pins_names.md §2.
PAD_TO_PORT_PIN = {
    9: (0, 1), 10: (0, 2), 11: (0, 3), 12: (0, 4), 13: (0, 5), 15: (0, 7),
    17: (1, 0), 18: (1, 1), 19: (1, 2), 25: (1, 12), 26: (1, 13),
    27: (1, 14), 28: (1, 15), 31: (0, 9), 32: (0, 10), 33: (0, 11),
    34: (0, 12), 36: (0, 13), 37: (0, 14), 41: (1, 3), 43: (1, 5),
    44: (1, 6), 45: (1, 7), 46: (1, 8), 47: (1, 9),
}

# Header macro base -> netlist net name, where they differ.
NET_ALIAS = {"LED": "LED_DRIVE", "SWDCLK": "SWCLK"}


def tokenize(text):
    return re.findall(r'\(|\)|"(?:[^"\\]|\\.)*"|[^\s()]+', text)


def parse(tokens):
    def helper(i):
        out = []
        i += 1  # skip '('
        while i < len(tokens) and tokens[i] != ')':
            if tokens[i] == '(':
                sub, i = helper(i)
                out.append(sub)
            else:
                tok = tokens[i]
                if tok.startswith('"') and tok.endswith('"'):
                    tok = tok[1:-1]
                out.append(tok)
                i += 1
        return out, i + 1
    tree, _ = helper(0)
    return tree


def child(node, tag):
    for c in node:
        if isinstance(c, list) and c and c[0] == tag:
            return c
    return None


def children(node, tag):
    return [c for c in node if isinstance(c, list) and c and c[0] == tag]


def parse_header(path):
    sig = {}
    pat = re.compile(r"#define\s+([A-Z0-9_]+)_(PORT|PIN|AF|PAD)\s+(\d+)u?")
    with open(path, encoding="utf-8") as fh:
        for line in fh:
            m = pat.match(line.strip())
            if m:
                base, kind, val = m.group(1), m.group(2), int(m.group(3))
                sig.setdefault(base, {})[kind] = val
    return sig


def parse_netlist(path):
    with open(path, encoding="utf-8") as fh:
        tree = parse(tokenize(fh.read()))
    nets_node = child(tree, "nets")
    result = {}
    for net in children(nets_node, "net"):
        name = child(net, "name")
        if not name:
            continue
        refs = {}
        for node in children(net, "node"):
            ref = child(node, "ref")
            pin = child(node, "pin")
            if ref and pin:
                refs[ref[1]] = pin[1]
        result[name[1]] = refs
    return result


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--header", default="firmware/include/board_pins.h")
    ap.add_argument("--netlist", default=None)
    args = ap.parse_args()

    netlist = args.netlist
    if not netlist:
        fd, netlist = tempfile.mkstemp(suffix=".net")
        os.close(fd)
        subprocess.run(
            ["kicad-cli", "sch", "export", "netlist", "--format", "kicadsexpr",
             "--output", netlist, "pcb/GaugeX/GaugeX.kicad_sch"],
            check=True, stdout=subprocess.DEVNULL)

    sigs = parse_header(args.header)
    nets = parse_netlist(netlist)

    fails = 0
    checked = 0
    for base in sorted(sigs):
        d = sigs[base]
        if "PAD" not in d:
            continue
        checked += 1
        net_name = NET_ALIAS.get(base, base)
        refs = nets.get(net_name)
        if refs is None:
            print(f"FAIL {base}: net '{net_name}' not in netlist")
            fails += 1
            continue
        pad_net = refs.get("U1")
        if pad_net is None:
            print(f"FAIL {base}: net '{net_name}' has no U1 node")
            fails += 1
            continue
        pad_net = int(pad_net)

        problems = []
        if d["PAD"] != pad_net:
            problems.append(f"header PAD {d['PAD']} != netlist pad {pad_net}")
        want = PAD_TO_PORT_PIN.get(d["PAD"])
        if want is None:
            problems.append(f"pad {d['PAD']} not in pad table")
        elif (d.get("PORT"), d.get("PIN")) != want:
            problems.append(
                f"header P{d.get('PORT')}{d.get('PIN')} != pad table P{want[0]}{want[1]}")

        if problems:
            print(f"FAIL {base} (net {net_name}): " + "; ".join(problems))
            fails += 1
        else:
            print(f"ok   {base:<12} pad {pad_net:>2}  P{d.get('PORT')}{d.get('PIN')}")

    print()
    if fails:
        print(f"{fails} FAILURE(S)")
        return 1
    print(f"ALL {checked} SIGNALS MATCH")
    return 0


if __name__ == "__main__":
    sys.exit(main())
