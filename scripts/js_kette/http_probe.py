"""Headless-Lauf des HTTP-Pfads: echter Handler, echter Kern, echte Antworten."""
from __future__ import annotations

import json
import sys
import threading
from http.server import ThreadingHTTPServer
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "preview"))

import server as srv  # noqa: E402


def main() -> int:
    httpd = ThreadingHTTPServer(("127.0.0.1", 0), srv.Handler)
    port = httpd.server_address[1]
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    basis = f"http://127.0.0.1:{port}"

    def post(pfad: str, payload: dict) -> tuple[int, dict]:
        anfrage = Request(basis + pfad, data=json.dumps(payload).encode(),
                          headers={"Content-Type": "application/json"})
        try:
            with urlopen(anfrage, timeout=180) as antwort:
                return antwort.status, json.loads(antwort.read())
        except HTTPError as fehler:
            return fehler.code, json.loads(fehler.read() or b"{}")

    erfolg, leib = post("/api/game", {"seed": 20261128, "commands": ["tick 5"]})
    fehler, _ = post("/api/game", {"seed": 20261128, "commands": ["tick 2 3"]})
    leer, _ = post("/api/game", {"seed": 20261128, "commands": []})
    httpd.shutdown()
    ergebnis = {
        "port": port,
        "game": erfolg,
        "hash": leib.get("hash", ""),
        "tick": leib.get("tick"),
        "argumentfehler": fehler,
        "leerer_strom": leer,
    }
    print(json.dumps(ergebnis))
    return 0 if erfolg == 200 and leib.get("hash") and fehler == 400 and leer == 200 else 1


if __name__ == "__main__":
    raise SystemExit(main())
