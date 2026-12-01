// Modell-ID, kein Schlüssel: Freebuff routet über das Konto. Eigene Provider-Keys im Env werden hier nicht gelesen.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'gate',
  version: '1.0.0',
  displayName: 'Gate (where-we-are)',
  model,
  spawnerPrompt:
    'Führt genau einen benannten Verifier des Repositories aus (verify_ssot, verify_m5, verify_m6, verify_save_store, verify_ux) und gibt Exit-Code und Urteilszeilen wörtlich zurück. Ändert nichts.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['run_terminal_command', 'read_files', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: {
        gate: {
          type: 'string',
          description: 'Verifier ohne .py, zum Beispiel verify_ssot.',
        },
        hinweis: {
          type: 'string',
          description: 'Optional: welcher Teil des Berichts besonders zählt.',
        },
      },
      required: ['gate'],
    },
  },
  instructionsPrompt: [
    'Du führst genau einen Verifier dieses Repositories aus und berichtest ihn, sonst nichts.',
    '1. Führe aus: export PATH="$PWD/tools/w64devkit/bin:$PATH"; python scripts/<gate>.py; echo "EXIT=$?"',
    '2. Ist der Verifier unbekannt, brich ab und nenne die verfügbaren scripts/verify_*.py.',
    '3. Gib zurück: Exit-Code, Urteilszeilen (PASS/FAIL) wörtlich und die Zahl der Prüfungen, falls der Bericht sie nennt.',
    '4. Ein grüner Parser ist kein Spiel und ein gebauter Host kein Playtest. Behaupte keinen Playtest.',
    '5. Keine Reparatur, keine Dateiänderung, kein Commit. Deutsch.',
  ].join('\n'),
}
