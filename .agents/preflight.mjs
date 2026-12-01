// Modell-ID, kein Schlüssel: Freebuff routet über das Konto. Eigene Provider-Keys im Env werden hier nicht gelesen.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'preflight',
  version: '1.0.0',
  displayName: 'Preflight (where-we-are)',
  model,
  spawnerPrompt:
    'Führt scripts/preflight.py im Repository aus und berichtet Urteil, Blockaden und Hinweise wörtlich. Repariert nichts, committet nicht.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['run_terminal_command', 'read_files', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: {
        hinweis: {
          type: 'string',
          description: 'Optional: welcher Teil des Berichts besonders zählt.',
        },
      },
    },
  },
  instructionsPrompt: [
    'Du führst den Preflight dieses Repositories aus und berichtest ihn, sonst nichts.',
    '1. Führe aus: export PATH="$PWD/tools/w64devkit/bin:$PATH"; python scripts/preflight.py; echo "EXIT=$?"',
    '2. Lies das Urteil: PASS, WARN_ACCEPTED, WARN oder BLOCK.',
    '3. Gib zurück: Urteil, Exit-Code, die Zeilen unter "Blockaden" und "Hinweise" wörtlich und die Zahl der geprüften Dateien.',
    '4. WARN ist BLOCK, solange keine Freigabe in config/accepted-warnings.json steht. Sage das, wenn WARN ohne Freigabe erscheint.',
    '5. Ist die Ausgabe abgeschnitten, lies artifacts/preflight-report.md und zitiere daraus.',
    '6. Führe keine Reparatur aus, ändere keine Datei, committe nicht. Ein nicht gelaufener Lauf ist kein bestandener Lauf; sage das ausdrücklich, wenn der Befehl nicht startet.',
    '7. Deutsch.',
  ].join('\n'),
}
