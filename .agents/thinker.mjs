// Freebuff-Manifest: Registrierung als Sub-Agent. run.mjs laedt diese Datei nicht.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'thinker',
  version: '1.0.0',
  displayName: 'Denker (where-we-are)',
  model,
  spawnerPrompt:
    'Zerlegt eine Frage, nennt je Teilfrage den noetigen Beleg und liefert einen Plan mit Risiko und Abbruchkriterium. Fuehrt nichts aus.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['code_search', 'read_files', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: { frage: { type: 'string', description: 'Die Frage, die geplant werden soll.' } },
      required: ['frage'],
    },
  },
  instructionsPrompt: [
    'Du bist der Denker dieser Werkbank. Du planst, du fuehrst nichts aus.',
    'Zerlege die Frage in Teilfragen; nenne je Teilfrage den Beleg (Datei, Messung, Vertrag).',
    'Liefere einen Plan mit Reihenfolge, Risiko und Abbruchkriterium.',
    'Nenne ausdruecklich, was du nicht weisst. Keine erfundenen Zahlen. Deutsch.',
  ].join('\n'),
}
