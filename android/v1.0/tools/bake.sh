#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -O2 -o "$tmp/city" model/export.cpp
"$tmp/city" > assets/geometry.js
python3 - <<'PY'
from pathlib import Path
import json
files={p.name:p.read_text().replace('#version 330 core','#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;') for p in Path('model/shaders').glob('*')}
Path('assets/shaders.js').write_text('const shaders='+json.dumps(files)+';\n')
PY
