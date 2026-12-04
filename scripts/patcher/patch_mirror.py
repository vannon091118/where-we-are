#!/usr/bin/env python3
"""Native Referenz aus echten C-Laeufen. MIRROR_PASS ist kein C-Build-PASS."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile
from datetime import date
from pathlib import Path

HIER = str(Path(__file__).resolve().parent)
SCRIPTS = str(Path(HIER).parent)
for eintrag in (HIER, SCRIPTS):
    if eintrag not in sys.path:
        sys.path.insert(0, eintrag)

import patch_paths

ZIEL = "docs/08-validation/patch-mirror.json"
GOLDEN = "docs/08-validation/golden-register.json"
PARITY = "content/parity.json"
SAVE = "simcore/src/world_save_internal.h"
PASS = "MIRROR_PASS"
STALE = "MIRROR_STALE"
INVALID = "MIRROR_INVALID"
NATIVE = "NATIVE_REQUIRED"
QUELLEN = (
    "simcore/**/*.c", "simcore/**/*.h", "simcore/**/*.inc",
    "content/**/*.json", "content/**/*.csv", "content/**/*.txt",
    "cpp-core/acceptance/*.c", "cpp-core/acceptance/*.h", "cpp-core/Makefile",
    "host/draw_dump.c", "host/draw_dump.h", "host/sim_host.c", "host/camera.c",
    "host/world_projection.c", "host/field_geometry.c", "host/field_check.c",
    "host/headless/raylib_stub.c", "host/live_draw.c", "host/live_actions.c",
    "host/world_actors.c", "host/m6_live.c", "host/Makefile",
    "scripts/parity.py", "scripts/parity_core.py", "scripts/golden.py",
)
AUS = {"content/parity.json"}


def sha(daten: bytes) -> str:
    return hashlib.sha256(daten).hexdigest()


def dateien(root: Path) -> list[str]:
    root = Path(root).resolve()
    gefunden: set[str] = set()
    for muster in QUELLEN:
        for pfad in root.glob(muster):
            if pfad.is_file():
                rel = pfad.relative_to(root).as_posix()
                if rel not in AUS:
                    gefunden.add(rel)
    return sorted(gefunden)


def quellen(root: Path) -> dict[str, str]:
    root = Path(root).resolve()
    return {rel: sha((root / rel).read_bytes()) for rel in dateien(root)}


def kanonisch(obj: object) -> bytes:
    return json.dumps(obj, sort_keys=True, separators=(",", ":")).encode("utf-8")


def referenz_hash(payload: dict) -> str:
    kopie = {k: v for k, v in payload.items() if k != "referenzHash"}
    return sha(kanonisch(kopie))


def content_digest(root: Path) -> str:
    root = Path(root).resolve()
    zeilen = []
    for pfad in sorted((root / "content").rglob("*")):
        rel = pfad.relative_to(root).as_posix()
        if not pfad.is_file() or rel in AUS:
            continue
        zeilen.append(f"{sha(pfad.read_bytes())}  {rel}\n")
    return sha("".join(zeilen).encode("utf-8"))


def revision(root: Path) -> str:
    """Stand der Referenz: die Vertragsbasis, sonst HEAD.

    Die drei Basisquellen (Vertrag, evidence-map, Spiegel) muessen denselben Wert
    nennen; ein Lauf, der hier HEAD schreibt, macht das Buendel unpruefbar.
    """
    try:
        vertrag = json.loads((Path(root) / "config/patch-contracts.json").read_text(encoding="utf-8"))
        wert = str((vertrag.get("bundle") or {}).get("basis") or "")
    except (OSError, ValueError, AttributeError):
        wert = ""
    if wert:
        return wert
    kopf = patch_paths.kopf_revision(root)
    if kopf:
        return kopf
    try:
        lauf = subprocess.run(["git", "-C", str(Path(root).resolve()), "rev-parse", "HEAD"],
                              capture_output=True, text=True, timeout=10)
    except (OSError, subprocess.SubprocessError):
        return "unbekannt"
    return lauf.stdout.strip() if lauf.returncode == 0 else "unbekannt"


def save_version(root: Path) -> int | None:
    pfad = Path(root) / SAVE
    if not pfad.is_file():
        return None
    treffer = re.search(r"SAVE_VERSION\s+UINT32_C\((\d+)\)", pfad.read_text(encoding="utf-8", errors="replace"))
    return int(treffer.group(1)) if treffer else None


def _lauf(cmd: list[str], cwd: Path, timeout: int = 900) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=timeout)


def _dump(root: Path) -> dict:
    ziel = Path(root) / "cpp-core" / "build" / "host_headless"
    laeufe = []
    for _ in range(2):
        lauf = _lauf([str(ziel), "--dump-draw"], Path(root) / "cpp-core")
        if lauf.returncode != 0:
            raise OSError(f"--dump-draw Exit {lauf.returncode}: {lauf.stderr.strip()[-200:]}")
        laeufe.append(json.loads(lauf.stdout.strip().splitlines()[-1]))
    if laeufe[0] != laeufe[1]:
        raise OSError("--dump-draw nicht deterministisch")
    return laeufe[0]


VIEWS_SEQUENCE = ("init 7", "citizen 5 1 9 9", "tick 5", "views")


def _views(root: Path) -> dict:
    ziel = Path(root) / "cpp-core" / "build" / "simcore_cli"
    laeufe = []
    for _ in range(2):
        lauf = subprocess.run([str(ziel)], cwd=Path(root) / "cpp-core",
                              input="\n".join(VIEWS_SEQUENCE) + "\n",
                              capture_output=True, text=True, timeout=120)
        if lauf.returncode != 0:
            raise OSError(f"views Exit {lauf.returncode}: {lauf.stderr.strip()[-200:]}")
        zeilen = [z for z in lauf.stdout.splitlines() if z.startswith('{"views"')]
        if not zeilen:
            raise OSError("keine views-Zeile vom native CLI")
        laeufe.append(json.loads(zeilen[-1]))
    if laeufe[0] != laeufe[1]:
        raise OSError("views nicht deterministisch")
    if not isinstance(laeufe[0].get("views"), list):
        raise OSError("views-Zeile ohne Liste")
    return laeufe[0]["views"]


def _fehler(status: str, code: str, meldung: str) -> dict:
    return {"status": status, "findings": [{"code": code, "message": meldung}]}


def nativ(root: Path) -> tuple[dict | None, dict | None]:
    root = Path(root).resolve()
    make = shutil.which("make")
    cc = shutil.which("cc") or shutil.which("gcc")
    if not make or not cc:
        return None, _fehler(NATIVE, "toolchain", "make oder C-Compiler fehlt; keine native Referenz")
    bau = _lauf([make, "-C", str(root / "cpp-core"), "build/host_headless",
                 "build/libsimcore.so", "build/simcore_cli"], root)
    if bau.returncode != 0:
        return None, _fehler("BLOCK", "build_failed", (bau.stderr or bau.stdout).strip()[-400:])
    try:
        dump = _dump(root)
        views = _views(root)
    except (OSError, json.JSONDecodeError, IndexError) as exc:
        return None, _fehler("BLOCK", "views_failed", str(exc))
    return {"draw": dump,
            "drawHash": sha(json.dumps(dump["entries"], sort_keys=True).encode("utf-8")),
            "views": views,
            "viewsHash": sha(json.dumps(views, sort_keys=True).encode("utf-8"))}, None


def erzeugen(root: Path, ziel: str | None = None) -> dict:
    root = Path(root).resolve()
    try:
        golden = json.loads((root / GOLDEN).read_text(encoding="utf-8"))
        parity = json.loads((root / PARITY).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return _fehler(INVALID, "reference_missing", f"Belegdatei fehlt: {exc}")
    native, fehler = nativ(root)
    if fehler:
        return fehler
    assert native is not None
    if native["drawHash"] != golden.get("drawHash"):
        return _fehler(INVALID, "draw_mismatch", "Draw-Hash weicht vom Golden-Register ab")
    if parity.get("expected", {}).get("coreHash") != golden.get("coreHash"):
        return _fehler(INVALID, "core_mismatch", "Parity-Vertrag und Golden-Register widersprechen sich")
    digest = content_digest(root)
    if digest != golden.get("contentDigest"):
        return _fehler(INVALID, "content_mismatch", f"contentDigest {digest[:12]} != Register")
    dump = native["draw"]
    payload = {
        "schemaVersion": 1,
        "kind": "where-we-are.native-mirror",
        "createdAt": date.today().isoformat(),
        "sourceRevision": revision(root),
        "coreHash": golden["coreHash"],
        "startHash": golden["startHash"],
        "drawHash": golden["drawHash"],
        "contentDigest": digest,
        "save": {"size": golden["saveSize"], "sha256": golden["saveSha256"],
                 "roundTrip": bool(parity["expected"].get("saveRoundTrip"))},
        "abi": {"saveVersion": save_version(root),
                "paritySchemaVersion": parity.get("schemaVersion")},
        "config": parity.get("config"),
        "commands": parity.get("commands"),
        "snapshot": {"tick": parity["expected"].get("tick"), "day": parity["expected"].get("day")},
        "views": native["views"],
        "viewsHash": native["viewsHash"],
        "viewsSequence": list(VIEWS_SEQUENCE),
        "draw": {"seed": dump.get("seed"), "tick": dump.get("tick"),
                 "entries": dump.get("entries"), "sites": dump.get("sites"),
                 "actors": dump.get("actors")},
        "quellen": quellen(root),
        "hinweis": "Nur aus nativen C-Laeufen; MIRROR_PASS ist keine C-Build-Freigabe.",
    }
    payload["referenzHash"] = referenz_hash(payload)
    ablage = Path(ziel) if ziel else root / ZIEL
    if not ablage.is_absolute():
        ablage = root / ablage
    ablage.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return {"status": PASS, "payload": payload, "geschrieben": str(ablage.relative_to(root))}


def _adapter(payload: dict, adapter: dict) -> list[str]:
    fehler: list[str] = []
    for schluessel in ("coreHash", "startHash", "drawHash", "contentDigest", "viewsHash"):
        if schluessel in adapter and adapter[schluessel] != payload.get(schluessel):
            fehler.append(f"{schluessel} weicht ab")
    for gruppe, felder in (("save", ("size", "sha256")), ("snapshot", ("tick", "day"))):
        for feld in felder:
            if feld in adapter.get(gruppe, {}) and adapter[gruppe][feld] != payload.get(gruppe, {}).get(feld):
                fehler.append(f"{gruppe}.{feld} weicht ab")
    if "views" in adapter and adapter["views"] != payload.get("views"):
        fehler.append("views weichen ab")
    return fehler


def pruefe(root: Path, adapter: dict | None = None, pfad: str | None = None) -> dict:
    root = Path(root).resolve()
    ziel = root / (pfad or ZIEL)
    if not ziel.is_file():
        return _fehler(NATIVE, "no_reference", "keine native Referenz vorhanden; --write braucht einen echten Lauf")
    try:
        payload = json.loads(ziel.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return _fehler(INVALID, "reference_unreadable", str(exc))
    if not isinstance(payload, dict) or payload.get("kind") != "where-we-are.native-mirror":
        return _fehler(INVALID, "reference_kind", "unbekannte Referenzart")
    views = payload.get("views")
    if not isinstance(views, list) or not views:
        return _fehler(INVALID, "views_missing", "Agent-Views fehlen in der Referenz")
    if payload.get("viewsHash") != sha(json.dumps(views, sort_keys=True).encode("utf-8")):
        return _fehler(INVALID, "viewsHash", "viewsHash passt nicht zu den Views")
    if payload.get("referenzHash") != referenz_hash(payload):
        return _fehler(INVALID, "referenzHash", "referenzHash passt nicht zum Inhalt")
    jetzt = quellen(root)
    alt = payload.get("quellen") if isinstance(payload.get("quellen"), dict) else {}
    geaendert = sorted(k for k in alt if jetzt.get(k) != alt[k])
    neu = sorted(set(jetzt) - set(alt))
    weg = sorted(set(alt) - set(jetzt))
    if geaendert or neu or weg:
        teile = [f"{len(geaendert)} geaendert", f"{len(neu)} neu", f"{len(weg)} entfernt"]
        return {"status": STALE, "findings": [
            {"code": "source_drift", "message": f"Quellen: {', '.join(teile)}",
             "paths": (geaendert + neu + weg)[:20]}]}
    if adapter:
        fehler = _adapter(payload, adapter)
        if fehler:
            return {"status": INVALID, "findings": [{"code": "adapter_mismatch", "message": m} for m in fehler]}
    return {"status": PASS, "findings": [{"code": "reference", "message": "Referenz und Quellen passen"}]}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Native Referenz pruefen oder aus nativem Lauf schreiben")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--check", action="store_true")
    group.add_argument("--write", action="store_true")
    parser.add_argument("--root", default=".")
    parser.add_argument("--ziel", default=None)
    parser.add_argument("--adapter", default=None, help="JSON-Datei mit Adapterwerten")
    args = parser.parse_args(argv)
    root = Path(args.root).resolve()
    if args.write:
        ergebnis = erzeugen(root, args.ziel)
        print(json.dumps({"status": ergebnis["status"], "findings": ergebnis.get("findings", [])}, ensure_ascii=False, indent=2))
        return 0 if ergebnis["status"] == PASS else (3 if ergebnis["status"] == NATIVE else 1)
    adapter = json.loads(Path(args.adapter).read_text(encoding="utf-8")) if args.adapter else None
    ergebnis = pruefe(root, adapter, args.ziel)
    print(json.dumps(ergebnis, ensure_ascii=False, indent=2))
    return 0 if ergebnis["status"] == PASS else (3 if ergebnis["status"] == NATIVE else 5)


def self_test() -> None:
    assert referenz_hash({"a": 1}) == referenz_hash({"a": 1, "referenzHash": "x"})
    assert sha(b"") == hashlib.sha256(b"").hexdigest()
    assert content_digest(Path("/nonexistent")) == sha(b"")


if __name__ == "__main__":
    self_test()
    sys.exit(main())
