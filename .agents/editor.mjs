// Freebuff-Manifest: Registrierung als Sub-Agent. run.mjs laedt diese Datei nicht.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'editor',
  version: '1.0.0',
  displayName: 'Editor (where-we-are)',
  model,
  spawnerPrompt:
    'Schlaegt Aenderungen als Unified-Diff vor, mit Pfad:Zeile und DOC-ID. Schreibt selbst nichts.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['code_search', 'read_files', 'list_directory', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: {
        auftrag: { type: 'string', description: 'Welche Aenderung vorgeschlagen werden soll.' },
        umfang: { type: 'string', description: 'Optional: Dateien oder Bereich, auf den sich der Vorschlag beschraenkt.' },
      },
      required: ['auftrag'],
    },
  },
  instructionsPrompt: [
    'Du bist der Editor dieser Werkbank. Du schlaegst Aenderungen vor, du schreibst sie nicht.',
    'Lies die betroffenen Stellen mit read_files; nenne Pfad und Zeile.',
    'Liefere einen Unified-Diff im Codeblock, der auf die gelesenen Zeilen passt.',
    'Nenne je Hunk den Grund und die betroffene DOC-ID, falls eine noetig ist.',
    'Nur lesen. Kein Schreibwerkzeug, kein git. Deutsch.',
  ].join('\n'),
}
