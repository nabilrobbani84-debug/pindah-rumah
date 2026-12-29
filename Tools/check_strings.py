#!/usr/bin/env python3
"""Memeriksa tabel teks: tiap kunci yang dipakai C++ dan halaman web harus ada di semua bahasa, dengan parameter {n} yang sama."""
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PREFIXES = "Badge|Balance|Board|Caption|Character|Error|Event|Game|Goal|Hud|Item|Level|Lobby|Medal|Menu|Mode|Notice|Obstacle|Progress|Prompt|Results|Role|Rule|Section|Settings|Status|Tier|Tip|Tutorial|Wear|Weather|Web"
PATTERN = re.compile(rf'["\']((?:{PREFIXES})\.[A-Za-z0-9%]+)["\']')
# Kunci berindeks ("Tier.%d") dengan rentang yang dipakai kode.
RANGES = {"Character.%d": range(0, 12), "Tier.%d": range(1, 4), "Tip.%d": range(0, 4)}


def load(language: str) -> dict[str, str]:
    with open(ROOT / "Content" / "Strings" / f"PR_{language}.csv", encoding="utf-8", newline="") as handle:
        rows = list(csv.DictReader(handle))
    table = {row["Key"]: row["SourceString"] for row in rows}
    if len(table) != len(rows):
        sys.exit(f"PR_{language}.csv punya kunci ganda")
    return table


def main() -> int:
    used: set[str] = set()
    for path in (ROOT / "Source").rglob("*"):
        if path.suffix in {".cpp", ".h"}:
            used |= set(PATTERN.findall(path.read_text(encoding="utf-8")))
    for path in [ROOT / "Web" / "index.html", *(ROOT / "Web" / "js").glob("*.js")]:
        used |= set(PATTERN.findall(path.read_text(encoding="utf-8")))
    for pattern, numbers in RANGES.items():
        if pattern in used:
            used.remove(pattern)
            used |= {pattern.replace("%d", str(number)) for number in numbers}

    tables = {language: load(language) for language in ("id", "en")}
    problems = []
    for language, table in tables.items():
        problems += [f"{language}: kunci {key} dipakai kode tetapi tidak ada" for key in sorted(used - table.keys())]
        problems += [f"{language}: kunci {key} tidak dipakai kode" for key in sorted(table.keys() - used)]
        problems += [f"{language}: kunci {key} kosong" for key, text in table.items() if not text and key != "Event.None"]
    for key in tables["id"].keys() & tables["en"].keys():
        arguments = [sorted(set(re.findall(r"\{\d+\}", tables[language][key]))) for language in ("id", "en")]
        if arguments[0] != arguments[1]:
            problems.append(f"{key}: parameter berbeda antara id dan en")
    print("\n".join(problems) or f"Teks lengkap: {len(used)} kunci, {len(tables)} bahasa")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
