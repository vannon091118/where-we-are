// Gemeinsamer Zeitstempel für Run-IDs; ein Format für alle Einstiegspunkte.
export const stamp = () => new Date().toISOString().replace(/[:.]/g, '-').slice(0, 19)
