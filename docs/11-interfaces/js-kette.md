# JS-Kette: Prüfung gegen den echten Kern

Die Vorschau rechnet nicht. Sie schickt einen Befehlsstrom an `/api/game`, der
Server reicht ihn an `cpp-core/build/simcore_cli`, und jede Zahl auf der Seite
kommt aus dem C-Kern. Diese Datei beschreibt die Naht, die ohne Browser und ohne
Python-Server prüfbar ist.

## Aufbau

```text
preview/lib/commands.js     Befehlsstrom, Faltung, Speicherfilter
preview/lib/save.js         Spielstand, Export, Import
        |
        |  Befehlstext, ein Befehl je Zeile
        v
preview/server.py           command_contract.command_ok, Grenzen 300/2000
        |
        v
cpp-core/build/simcore_cli  echter Kern, Zeilenprotokoll auf stdin/stdout
```

`scripts/js_kette/` prüft genau diese Kette in Node:

- `dom.mjs` stellt `window.localStorage` und `document` bereit, damit die echten
  Vorschau-Module importierbar sind.
- `c_bridge.mjs` baut die CLI-Zeilen aus `content/parity.json`, startet den Kern
  und liest Hash, Save-Größe, Tick und Tag.
- `run.mjs` prüft Faltung, Speicherfilter, Client-Server-Vertrag und
  Kernparität.

Ein Lauf: `make js-kette` oder `node scripts/js_kette/run.mjs`.

## Was der Lauf beweist

- Die Faltung ist hashneutral: `tick 3` plus `tick 3` ergibt denselben Kern wie
  `tick 6`; ein zerlegter Tagestick liefert denselben Hash.
- Der Browserstrom besteht den Filter des Servers, und Client und Server filtern
  denselben Korpus gleich. Das ist ein echter Import des Python-Ausdrucks, keine
  abgeschriebene Kopie.
- Der kanonische Vektor aus `content/parity.json` liefert über die CLI exakt
  `coreHash bea4be62…`, `tick 432`, `day 3`, `saveSize 67166` und eine
  erfolgreiche Save-Rundreise.
- Export und Import eines Spielstands erhalten Seed, Befehle, Tick und Tag;
  unbrauchbare Sätze werden abgewiesen.

## Der Mock

`JS_KETTE_MOCK=1` ersetzt den CLI-Aufruf durch die im Vektor festgehaltenen
Werte. Der Mock antwortet nur auf den kanonischen Befehlsstrom und wirft bei
allem anderen, statt zu schätzen. Damit läuft die Kette auf Maschinen ohne C-Build. Im Lauf gegen den Kern wird
der Mock mitverglichen; im Mock-Modus läuft kein Kern, dort prüft der Test nur
Vektor und Vertrag.

Der Mock ist kein zweiter Simulator. Er ist eine Aufzeichnung mit Eingangstür.

## Grenzen

- Der Mock deckt jede Vertragsform. `scripts/js_kette/vektoren.json` hält je
  Befehl einen aufgezeichneten Kernlauf; die Abdeckung wird aus
  `config/command-arity.json` abgeleitet. Eine Form ohne Vektor und ein Vektor
  ohne Form sind Fehlschläge (AUDIT_XXX_020).
- HTTP läuft headless: `http_probe.py` startet den echten Handler und prüft
  `/api/game` mit 200 plus Hash, 400 bei falscher Argumentzahl und 200 bei
  leerem Strom. Der Speicher liegt als Datei auf Platte und wird zurückgelesen.
  DOM-Rendering und IndexedDB bleiben offen (AUDIT_XXX_021, AUDIT_XXX_033).
- Negative und Null-Ticks weisen Client und Server ab; die Argumentzahl je Befehl
  steht im gemeinsamen Vertrag (AUDIT_XXX_022, AUDIT_XXX_028).

## Befehlsvertrag

`config/command-arity.json` nennt je Befehl die erlaubte Argumentzahl, dazu
`maxCommands` (300) und `maxTick` (2000). Der Browser liest die Tabelle in
`preview/lib/commands.js`, der Server `preview/command_contract.py`. Der Lauf
vergleicht beide Umsetzungen gegen die Datei und gegen denselben Korpus; weicht
eine Seite ab, blockiert der Test. Der Server importiert dafür nur den Vertrag,
nicht den Simulationsgraphen (AUDIT_XXX_029).

## Gefundener Fehler

Der Clientfilter kannte `buildsite` nicht, der Server schon. Ein gebautes
Bauwerk fiel damit beim nächsten Laden aus dem Befehlsstrom. Behoben in
`preview/lib/commands.js`; der Test `Buildsite ueberlebt Speichern` hält den
Fall fest (AUDIT_XXX_023).

## Aufzeichnung und Abdeckung

`node scripts/js_kette/aufzeichnen.mjs` schreibt für jeden Befehl aus
`config/command-arity.json` einen echten Lauf in `vektoren.json`, dazu den
kanonischen Strom aus `content/parity.json`. Der Lauf vergleicht im Vollmodus
jeden Vektor gegen den Kern, im Mock-Modus gegen die Aufzeichnung. Der Mock
schätzt nichts; ein unbekannter Strom wirft.
