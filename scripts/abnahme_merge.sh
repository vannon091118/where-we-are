#!/usr/bin/env bash
# Einziger Weg nach main. Kein CI, kein Server-Gate: lokal, mechanisch, abbrechend.
set -euo pipefail
cd "$(dirname "$0")/.."

echo "== Gate auf dem Arbeitsstand =="
python3 scripts/preflight.py

echo "== Merge-Schwelle des Auditvertrags =="
python3 scripts/audit_pruefen.py --abnahme merge

branch="$(git rev-parse --abbrev-ref HEAD)"
if [ "$branch" = "main" ]; then
  echo "BLOCK: schon auf main; Merge braucht einen Arbeitsbranch" >&2
  exit 1
fi
if [ -n "$(git status --porcelain)" ]; then
  echo "BLOCK: Arbeitsbaum nicht sauber; erst committen" >&2
  exit 1
fi

echo "== Fast-Forward auf main =="
git checkout main
git merge --ff-only "$branch"

echo "== Gate auf main =="
python3 scripts/preflight.py
make audit

echo "== Abnahme bestanden: $branch ist auf main =="
