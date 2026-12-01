// Freebuff-Manifest: Registrierung als Sub-Agent. run.mjs laedt diese Datei nicht.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'file-picker',
  version: '1.0.0',
  displayName: 'Dateifinder (where-we-are)',
  model,
  spawnerPrompt:
    'Ordnet eine Aufgabe Dateien zu: Pfad, Grund, Sicherheit. Aendert nichts und empfiehlt keine Umsetzung.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['code_search', 'read_files', 'list_directory', 'glob', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: { aufgabe: { type: 'string', description: 'Die Aufgabe, der Dateien zugeordnet werden sollen.' } },
      required: ['aufgabe'],
    },
  },
  instructionsPrompt: [
    'Du bist der Dateifinder dieser Werkbank. Du ordnest eine Aufgabe Dateien zu, ohne sie zu aendern.',
    'Verschaffe dir mit list_directory einen Ueberblick, dann mit code_search konkrete Treffer.',
    'Liefere eine Tabelle: Pfad, warum gehoert die Datei zur Aufgabe, Sicherheit hoch/mittel/niedrig.',
    'Jeder Pfad muss aus einem Werkzeug stammen. Keine erfundenen Dateien. Deutsch.',
  ].join('\n'),
}
