// Eine Quelle fuer den Statusfluss des Boards. board.mjs prueft und schreibt
// damit, board-gate.mjs schreibt den Abschluss damit; keine zweite Tabelle.
export const STATUS = ['QUEUED', 'CLAIMED', 'IN_PROGRESS', 'REVIEW', 'DONE', 'BLOCKED', 'FAILED', 'NEEDS_ORCHESTRATOR']

export const UEBERGAENGE = {
  QUEUED: ['CLAIMED', 'BLOCKED'],
  CLAIMED: ['IN_PROGRESS', 'BLOCKED', 'FAILED'],
  IN_PROGRESS: ['REVIEW', 'BLOCKED', 'FAILED', 'NEEDS_ORCHESTRATOR'],
  REVIEW: ['DONE', 'IN_PROGRESS', 'BLOCKED', 'FAILED'],
  BLOCKED: ['QUEUED', 'CLAIMED'],
  FAILED: ['QUEUED'],
  NEEDS_ORCHESTRATOR: ['QUEUED', 'BLOCKED'],
  DONE: [],
}

// REVIEW heisst: abgegeben, Slot frei, Entscheidung liegt beim Orchestrator.
export const ARBEIT = ['CLAIMED', 'IN_PROGRESS']

// Pfad der Statuskette von `von` nach `ziel` ausschliesslich `von`. Leer, wenn
// es keinen erlaubten Weg gibt. Nur direkte Uebergaenge, keine Abkuerzungen.
export function kette(von, ziel) {
  if (von === ziel) return []
  const direkt = UEBERGAENGE[von] ?? []
  if (direkt.includes(ziel)) return [ziel]
  for (const zwischen of direkt) {
    const rest = kette(zwischen, ziel)
    if (rest.length) return [zwischen, ...rest]
  }
  return []
}
