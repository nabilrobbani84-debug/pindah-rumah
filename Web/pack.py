#!/usr/bin/env python3
"""Ubah core.wasm, geometri aset, dan teks menjadi modul JavaScript: python3 Web/pack.py core.wasm folder_js"""
from __future__ import annotations

import array
import base64
import csv
import hashlib
import json
import math
import random
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools" / "Blender"))
sys.dont_write_bytecode = True
import assets  # noqa: E402

CREASE = math.cos(math.radians(38))
# Aset pemandangan memakai detail lebih rendah karena digambar berkali-kali.
DETAIL = {"SM_Kelapa": 1, "SM_RumpunBambu": 1, "SM_Ayam": 1, "SM_Bebek": 1, "SM_JembatanModul": 1}


def b64(kind: str, values) -> str:
    return base64.b64encode(array.array(kind, values).tobytes()).decode()


def face_normal(points):
    n = [0.0, 0.0, 0.0]
    for (ax, ay, az), (bx, by, bz) in zip(points, points[1:] + points[:1]):
        n[0] += ay * bz - az * by
        n[1] += az * bx - ax * bz
        n[2] += ax * by - ay * bx
    length = math.sqrt(sum(k * k for k in n)) or 1.0
    return [k / length for k in n]


def pack_asset(asset) -> dict:
    """Per material: titik (mm), normal, UV searah serat, dan variasi terang per papan. Sumbu diubah ke three.js."""
    rng, out = random.Random(asset.name), {}
    for part in asset.parts:
        bucket = out.setdefault(part.material, {"p": [], "n": [], "u": [], "s": [], "i": [], "seen": {}})
        size = [max(v[k] for v in part.verts) - min(v[k] for v in part.verts) for k in range(3)]
        longest = size.index(max(size))
        shade, du, dv = rng.randint(196, 255), rng.uniform(0, 4), rng.uniform(0, 4)
        normals = [face_normal([part.verts[i] for i in face]) for face in part.faces]
        around: dict[int, list[int]] = {}
        for f, face in enumerate(part.faces):
            for i in face:
                around.setdefault(i, []).append(f)
        base = len(bucket["p"]) // 3
        seen: dict[tuple, int] = {}
        for f, face in enumerate(part.faces):
            n = normals[f]
            grain = [0.0, 0.0, 0.0]
            grain[2 if part.material == "M_Rumbia" else longest] = 1.0
            along = [grain[k] - n[k] * sum(a * b for a, b in zip(grain, n)) for k in range(3)]
            length = math.sqrt(sum(k * k for k in along))
            if length < 0.2:
                along = [0.0, 1.0, 0.0] if abs(n[1]) < 0.7 else [1.0, 0.0, 0.0]
                length = 1.0
            along = [k / length for k in along]
            across = [n[1] * along[2] - n[2] * along[1], n[2] * along[0] - n[0] * along[2], n[0] * along[1] - n[1] * along[0]]
            corners = []
            for i in face:
                near = [normals[g] for g in around[i] if sum(a * b for a, b in zip(normals[g], n)) > CREASE]
                s = [sum(k[a] for k in near) for a in range(3)]
                length = math.sqrt(sum(k * k for k in s)) or 1.0
                v = part.verts[i]
                key = (i, *(round(k / length * 127) for k in s), round((sum(a * b for a, b in zip(v, across)) + du) * 500), round((sum(a * b for a, b in zip(v, along)) + dv) * 500))
                if key not in seen:
                    seen[key] = base + len(seen)
                    bucket["p"] += [round(v[0] * 1000), round(v[2] * 1000), round(v[1] * 1000)]
                    bucket["n"] += [key[1], key[3], key[2]]
                    bucket["u"] += [key[4], key[5]]
                    bucket["s"].append(shade)
                corners.append(seen[key])
            for k in range(1, len(corners) - 1):
                bucket["i"] += [corners[0], corners[k + 1], corners[k]]  # menukar dua sumbu membalik arah muka
    return {m: {"p": b64("h", b["p"]), "n": b64("b", b["n"]), "u": b64("h", b["u"]), "s": b64("B", b["s"]), "i": b64("H", b["i"])} for m, b in out.items()}


def main() -> None:
    wasm, out = Path(sys.argv[1]), Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    # BUILD menandai simulasi yang dipakai. Server papan peringkat hanya menerima rekaman dari simulasi yang sama dengan miliknya.
    core = wasm.read_bytes()
    build = hashlib.sha256(core).hexdigest()[:12]
    (out / "wasm.js").write_text("// Dihasilkan Web/build.sh dari Source/PRSimCore. Jangan disunting.\nexport const BUILD = '" + build + "';\nexport default '" + base64.b64encode(core).decode() + "';\n")
    server = out.parents[1] / "server"
    server.mkdir(parents=True, exist_ok=True)
    (server / "core.wasm").write_bytes(core)
    (server / "build.js").write_text("// Dihasilkan Web/build.sh. Jangan disunting.\nexport const BUILD = '" + build + "';\n")
    packed = {}
    for make in assets.ALL:
        name = make(0).name
        packed[name] = pack_asset(make(DETAIL.get(name, 2)))
        if name.startswith("SM_Rumah"):
            packed[name + "_Jauh"] = pack_asset(make(1))
    (out / "assets.js").write_text("// Dihasilkan Web/build.sh dari Tools/Blender/assets.py. Jangan disunting.\nexport default " + json.dumps(packed, separators=(",", ":")) + ";\n")
    texts = {}
    for language in ("id", "en"):
        with open(ROOT / "Content" / "Strings" / f"PR_{language}.csv", encoding="utf-8", newline="") as handle:
            texts[language] = {row["Key"]: row["SourceString"] for row in csv.DictReader(handle)}
    (out / "strings.js").write_text("// Dihasilkan Web/build.sh dari Content/Strings. Jangan disunting.\nexport default " + json.dumps(texts, ensure_ascii=False, indent=0) + ";\n", encoding="utf-8")


main()
