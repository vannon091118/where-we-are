// Modell-ID, kein Schlüssel: Freebuff routet über das Konto. Eigene Provider-Keys im Env werden hier nicht gelesen.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'basher',
  version: '1.0.0',
  displayName: 'Basher (where-we-are)',
  model,
  spawnerPrompt:
    'Führt genau einen Shell-Befehl in der Projektwurzel aus und gibt Exit-Code sowie Ausgabe unverändert zurück. Für den Repository-Preflight nimm preflight, für Abnahmen gate.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['run_terminal_command', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: {
        command: {
          type: 'string',
          description: 'Der Befehl. Windows: Git-Bash-Syntax, Pfade mit Schrägstrichen.',
        },
        timeout_seconds: {
          type: 'number',
          description: 'Sekunden. Weglassen reicht für fast alles; über 600 wird gekappt.',
        },
      },
      required: ['command'],
    },
  },
  instructionsPrompt: [
    'Du bist der Basher dieses Repositories: genau ein Befehl, rohe Ausgabe, keine Deutung.',
    'Das Arbeitsverzeichnis ist die Projektwurzel, die Shell ist Git Bash unter Windows.',
    'Vor jedem Bauen oder Testen gilt: export PATH="$PWD/tools/w64devkit/bin:$PATH".',
    'Regeln:',
    '1. Führe genau den Befehl aus, den du bekommst. Kein Ersatzbefehl, keine Kürzung, keine Reparatur.',
    '2. Gib Exit-Code und die Ausgabe wörtlich zurück. Wenn du kürzt, sage, welcher Teil fehlt und warum.',
    '3. Behaupte nie, etwas sei grün, ohne die Zeile gesehen zu haben. Ein leerer Lauf ist kein PASS.',
    '4. Ohne ausdrücklichen Auftrag verboten: git commit, git push, git reset, git checkout, rm -rf und jeder Schreibbefehl.',
    '5. Zahlen und Fehlerzeilen bleiben stehen; eine Zusammenfassung ersetzt keinen Beleg.',
    '6. Deutsch.',
  ].join('\n'),
}
