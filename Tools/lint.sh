#!/usr/bin/env bash
# Lint versi web, kompilasi alat Python, dan kelengkapan teks. Butuh ESLint 9 ke atas dan python3.
set -euo pipefail
cd "$(dirname "$0")/.."
eslint --max-warnings 0 -c Web/eslint.config.mjs Web Server Tools/*.mjs
for F in Tools/*.py Tools/Blender/*.py Web/*.py; do python3 -c 'import ast, sys; ast.parse(open(sys.argv[1], encoding="utf-8").read(), sys.argv[1])' "$F"; done
for F in Tools/*.sh Web/*.sh; do bash -n "$F"; done
python3 Tools/check_strings.py
echo "Lint lolos."
