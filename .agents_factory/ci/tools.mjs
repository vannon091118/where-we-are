// Werkzeugrechte je Rolle: ein Ort fuer Prompt (run.mjs) und Modellaufruf (llm.mjs).
// Eine Rolle ohne Eintrag bekommt die LeseWerkzeuge, eine Rolle mit leerer Liste keine.
const LESEN = ['list_dir', 'read_file', 'search_code']

export const WERKZEUG_SETS = {
  basher: ['run_command'],
  preflight: ['run_command'],
  gate: ['run_command'],
  'code-searcher': ['search_code', 'read_file'],
  'file-picker': ['list_dir', 'search_code', 'read_file'],
  kontext: ['list_dir', 'read_file', 'search_code'],
  'code-researcher': ['search_code', 'read_file'],
  thinker: [],
  editor: ['read_file', 'search_code', 'list_dir'],
  'evil-twin': ['read_file', 'search_code', 'list_dir'],
  'red-team': ['read_file', 'search_code', 'list_dir'],
  'static-analyst': ['read_file', 'search_code', 'list_dir'],
  'test-agent': ['run_command', 'read_file', 'search_code'],
  'export-mapper': ['read_file', 'search_code', 'list_dir'],
  'function-mapper': ['read_file', 'search_code', 'list_dir'],
}

export const werkzeugeFuer = (rolle) => {
  const satz = WERKZEUG_SETS[rolle] ?? LESEN
  return Array.isArray(satz) ? satz : LESEN
}

export const hatWerkzeuge = (rolle) => werkzeugeFuer(rolle).length > 0
