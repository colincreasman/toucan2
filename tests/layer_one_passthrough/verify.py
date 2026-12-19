#!/usr/bin/env python3
"""Exercise the shipped keymap with either L1 thumb held."""

import os
from pathlib import Path
import re
import subprocess
import sys

test_dir = Path(__file__).resolve().parent
repo = test_dir.parents[1]
source = (repo / "config/toucan.keymap").read_text()
layer = re.search(r"layer_one\s*\{.*?bindings\s*=\s*<(.*?)>;", source, re.S)
if not layer:
    sys.exit("Missing L1 bindings")
bindings = re.findall(r"&\w+(?:\s+[\w()|]+)*", re.sub(r"//.*", "", layer[1]))
bindings = [" ".join(binding.split()) for binding in bindings]
expected = {
    1: "&kp N1", 2: "&kp N2", 3: "&kp N3", 4: "&kp N4", 5: "&kp N5",
    6: "&kp N6", 7: "&kp N7", 8: "&kp N8", 9: "&kp N9", 10: "&kp N0",
    19: "&kp LEFT", 20: "&kp DOWN", 21: "&kp UP", 22: "&kp RIGHT",
    25: "&kp EXCL", 26: "&kp AT", 27: "&kp HASH", 28: "&kp DLLR", 29: "&kp PRCNT",
    30: "&kp CARET", 31: "&kp AMPS", 32: "&kp ASTRK", 33: "&kp LPAR", 34: "&kp RPAR",
}
if len(bindings) != 42 or any(
    binding != expected.get(position, "&trans") for position, binding in enumerate(bindings)
):
    sys.exit("L1 must be the number row, vim arrows and shifted-symbol row")

zmk = os.environ.get("ZMK_SRC_DIR")
if not zmk:
    sys.exit("Set ZMK_SRC_DIR to the ZMK app directory")
os.environ.setdefault("ZMK_EXTRA_MODULES", str(repo))
subprocess.run([str(Path(zmk) / "run-test.sh"), str(test_dir)], check=True)
