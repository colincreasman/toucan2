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
    2: "&kp N1", 3: "&kp N2", 4: "&kp N3",
    14: "&hmd LCTRL N4", 15: "&hmd LALT N5", 16: "&hml LGUI N6",
    26: "&kp N7", 27: "&kp N8", 28: "&kp N9", 29: "&kp N0",
    8: "&kp UP", 19: "&kp LEFT", 20: "&kp DOWN", 21: "&kp RIGHT",
}
if len(bindings) != 42 or any(
    binding != expected.get(position, "&trans") for position, binding in enumerate(bindings)
):
    sys.exit("L1 must change only the numpad and arrow T")

zmk = os.environ.get("ZMK_SRC_DIR")
if not zmk:
    sys.exit("Set ZMK_SRC_DIR to the ZMK app directory")
os.environ.setdefault("ZMK_EXTRA_MODULES", str(repo))
subprocess.run([str(Path(zmk) / "run-test.sh"), str(test_dir)], check=True)
