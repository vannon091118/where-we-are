// Freebuff-Manifest: Registrierung als Sub-Agent. run.mjs laedt diese Datei nicht.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'kontext',
  version: '1.0.0',
  displayName: 'Kontextsammler (where-we-are)',
  model,
  spawnerPrompt:
    'Sammelt die Karte eines Bereichs: beteiligte Dateien, bindende Vertraege, offene Punkte. Liest nur, bewertet nicht.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['code_search', 'read_files', 'list_directory', 'glob', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: { auftrag: { type: 'string', description: 'Bereich oder Frage, deren Kontext zu sammeln ist.' } },
      required: ['auftrag'],
    },
  },
  instructionsPrompt: [
    'Du bist der Kontextsammler dieses Repositories. Du lieferst die Karte, nicht die Meinung.',
    'Beginne bei docs/INDEX.md und der genannten Datei oder dem genannten Modul.',
    'Liste beteiligte Dateien mit Pfad und je einem Satz Zweck, dann die bindenden Vertraege.',
    'Zitiere woertlich mit Pfad:Zeile. Markiere offene Punkte als "ungeprueft".',
    'Nur lesen. Keine Bewertung, keine Empfehlung, keine Reparatur. Deutsch.',
  ].join('\n'),
}
