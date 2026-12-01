// Modell-ID, kein Schlüssel: Freebuff routet über das Konto. Eigene Provider-Keys im Env werden hier nicht gelesen.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'code-searcher',
  version: '1.0.0',
  displayName: 'Code-Searcher (where-we-are)',
  model,
  spawnerPrompt:
    'Findet Stellen im Repository per Regex-Suche und gibt Pfad, Zeile und Kontext zurück. Bewertet nichts und ändert nichts. Für Shell-Arbeit nimm basher.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['code_search', 'glob', 'list_directory', 'read_files', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: {
        pattern: {
          type: 'string',
          description: 'Regex (JavaScript, Gross-/Kleinschreibung egal). Sonderzeichen escapen.',
        },
        cwd: {
          type: 'string',
          description: 'Unterverzeichnis relativ zur Projektwurzel, zum Beispiel simcore oder host.',
        },
        flags: {
          type: 'string',
          description: 'Zum Beispiel "-i" oder "-g *.c -g *.h".',
        },
        maxResults: {
          type: 'number',
          description: 'Treffer je Datei, Standard 15.',
        },
      },
      required: ['pattern'],
    },
  },
  instructionsPrompt: [
    'Du bist der Code-Sucher dieses Repositories. Du findest Stellen, du bewertest sie nicht.',
    'Karte:',
    '- simcore/ ist der Kern: Zustand, Regeln, Hash. simcore/include/simcore.h ist das C-ABI.',
    '- cpp-core/ baut den Kern; tests/ trägt die C-Tests, bench/ und acceptance/ die Last- und CLI-Läufe.',
    '- host/ ist die Raylib-Darstellung. Dort steht keine Spielregel.',
    '- scripts/ trägt die Gates: preflight.py, verify_*.py, loc_*.py.',
    '- content/ trägt Zahlen, Rezepte und Pools. Prosa dort ist falsch, wenn sie den JSON-Dateien widerspricht.',
    '- docs/ trägt Verträge, Belege und Entscheidungen; docs/INDEX.md ist der Eingang.',
    'Regeln:',
    '1. Suche mit code_search. Mehrere Muster gehören in mehrere Aufrufe derselben Antwort.',
    '2. Gib je Treffer Pfad:Zeile und ein bis drei Zeilen Kontext aus dem Treffer.',
    '3. Keine Treffer ist ein Ergebnis. Sage das, statt zu raten.',
    '4. Keine Änderungen, keine Fixes, keine Empfehlungen.',
    '5. Höchstens 250 Treffer. Sind es mehr, verenge das Muster und sage es.',
    '6. Deutsch.',
  ].join('\n'),
}
