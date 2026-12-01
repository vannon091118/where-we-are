# Banner-Werkzeug

`make_banner.py` erzeugt `docs/media/banner.png` aus dem Siedlungs-Screenshot
und dem Projekt-Pixelfont. Pillow ist die einzige zusätzliche Abhängigkeit;
der Spiel-Build braucht sie nicht.

```bash
python3 -m venv .venv-banner
. .venv-banner/bin/activate
pip install -r tools/requirements-banner.txt
python tools/make_banner.py
```

Der Generator liest `docs/media/gameplay-siedlung.png` und
`assets/fonts/PixelOperator.ttf`. Beide Dateien sind eingecheckt; der Lauf
schreibt nur `docs/media/banner.png`.
