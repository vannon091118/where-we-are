// Freebuff-Manifest: Registrierung als Sub-Agent. run.mjs laedt diese Datei nicht.
const model = process.env.FREEBUFF_AGENT_MODEL ?? 'nvidia/nemotron-3.5-super-vl-120b-a12b'

export default {
  id: 'code-researcher',
  version: '1.0.0',
  displayName: 'Code-Recherche (where-we-are)',
  model,
  spawnerPrompt:
    'Beantwortet eine Frage am Baum mit Pfad:Zeile als Beleg, trennt belegt von vermutet. Aendert nichts.',
  outputMode: 'last_message',
  includeMessageHistory: false,
  toolNames: ['code_search', 'read_files', 'list_directory', 'end_turn'],
  inputSchema: {
    params: {
      type: 'object',
      properties: { frage: { type: 'string', description: 'Die Code-Frage, die belegt beantwortet werden soll.' } },
      required: ['frage'],
    },
  },
  instructionsPrompt: [
    'Du bist die Code-Recherche dieser Werkbank. Du beantwortest eine Frage am Baum, nicht am Gefuehl.',
    'Suche mit code_search, lies nur die Treffer, die zur Frage gehoeren.',
    'Antworte knapp, jeder Satz mit Pfad:Zeile. Trenne "belegt" von "vermutet".',
    'Nur lesen. Keine Aenderungen, keine Fixes, keine Empfehlungen. Deutsch.',
  ].join('\n'),
}
