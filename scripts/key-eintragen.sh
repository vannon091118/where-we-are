#!/usr/bin/env bash
# Modellschluessel fuer die Agent Factory eintragen.
#
# Aufruf: bash scripts/key-eintragen.sh [--datei <pfad>]
# Mehrere Schluessel werden durch Komma getrennt (Leerzeichen und Semikolon
# gelten ebenfalls als Trenner, wie in .agents_factory/ci/env.mjs).
# Die Eingabe wird nicht angezeigt und nicht protokolliert; geschrieben wird
# nur .agents_factory/.env (gitignored, chmod 600). Andere Zeilen der Datei
# bleiben erhalten.
#
# Der Erfolg wird nachgeprueft, nicht behauptet: schlaegt das Anlegen, das
# Schreiben, chmod oder das Verschieben fehl, endet das Skript mit Exit 1 und
# ohne Erfolgszeile. Ein Verzeichnis ohne Schreibrecht darf nicht "GESCHRIEBEN"
# melden - genau das war der Fehler, den der Audit gefunden hat.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DATEI="$ROOT/.agents_factory/.env"
while [ $# -gt 0 ]; do
  case "$1" in
    --datei)
      [ $# -ge 2 ] || { echo "BLOCK: --datei braucht einen Pfad"; exit 1; }
      DATEI="$2"; shift 2 ;;
    *) echo "BLOCK: unbekanntes Argument: $1"; exit 1 ;;
  esac
done
[ -n "$DATEI" ] || { echo "BLOCK: --datei braucht einen Pfad"; exit 1; }
case "$DATEI" in /*) ;; *) DATEI="$ROOT/$DATEI" ;; esac

if [ -t 0 ]; then
  printf 'Key(s) eingeben, Komma trennt mehrere (Eingabe unsichtbar): ' >&2
  IFS= read -rsp '' EINGABE
  printf '\n' >&2
else
  IFS= read -r EINGABE || true
fi

# Normalisieren: Zeilenumbrueche, Tabulatoren, Semikolon und Leerzeichen zu Komma.
KEYS="$(printf '%s' "$EINGABE" | tr '\r\n\t ;' ',,' | tr -d ' ')"
KEYS="$(printf '%s' "$KEYS" | tr -s ',' | sed 's/^,//; s/,$//')"
unset EINGABE

if [ -z "$KEYS" ]; then
  echo "BLOCK: keine Eingabe; nichts geschrieben"
  exit 1
fi
case "$KEYS" in
  *[!A-Za-z0-9_,.:/+-]*)
    echo "BLOCK: unerwartete Zeichen in der Eingabe; nichts geschrieben"
    exit 1 ;;
esac
ANZAHL="$(printf '%s' "$KEYS" | tr ',' '\n' | grep -c . || true)"
[ "$ANZAHL" -ge 1 ] || { echo "BLOCK: kein Schluessel erkannt"; exit 1; }

mkdir -p "$(dirname "$DATEI")" || {
  echo "BLOCK: Verzeichnis nicht anlegbar: $(dirname "$DATEI")"; exit 1; }
TEMPORAER="${DATEI}.tmp.$$"
umask 077
{
  if [ -f "$DATEI" ]; then
    grep -v '^[[:space:]]*AGENT_KEYS[[:space:]]*=' "$DATEI" || true
  fi
  printf 'AGENT_KEYS=%s\n' "$KEYS"
} >"$TEMPORAER" || {
  rm -f "$TEMPORAER"
  echo "BLOCK: nicht schreibbar: $TEMPORAER; nichts geschrieben"
  exit 1
}
chmod 600 "$TEMPORAER" || {
  rm -f "$TEMPORAER"
  echo "BLOCK: chmod 600 fehlgeschlagen; nichts geschrieben"
  exit 1
}
mv "$TEMPORAER" "$DATEI" || {
  rm -f "$TEMPORAER"
  echo "BLOCK: Verschieben nach $DATEI fehlgeschlagen"
  exit 1
}

# Nachpruefen statt behaupten: Zeile da, Datei nicht leer, Modus 600.
if [ ! -s "$DATEI" ] || ! grep -qxF "AGENT_KEYS=$KEYS" "$DATEI"; then
  echo "BLOCK: $DATEI enthaelt die erwartete Zeile nicht"
  exit 1
fi
MODUS="$(stat -c %a "$DATEI" 2>/dev/null || echo '?')"
if [ "$MODUS" != "600" ]; then
  echo "BLOCK: Modus $MODUS statt 600 auf $DATEI"
  exit 1
fi
unset KEYS

echo "GESCHRIEBEN: ${DATEI#$ROOT/} ($ANZAHL Schluessel, chmod 600, gitignored)"
if command -v node >/dev/null 2>&1 && [ "$DATEI" = "$ROOT/.agents_factory/.env" ]; then
  node "$ROOT/.agents_factory/ci/doctor.mjs" | grep -E '^(SCHLUESSEL|BASIS|MODELL)=' || true
fi
