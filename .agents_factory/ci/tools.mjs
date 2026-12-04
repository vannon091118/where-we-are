// Werkzeugrechte je Rolle: eine Quelle, gelesen aus roles/<rolle>.txt.
// WERKZEUGE: ist Pflicht; 'keine' heisst ausdruecklich leer, kein stiller Fallback.
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { ladeRollen } from './rollen.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const STAND = ladeRollen(path.join(ROOT, '.agents_factory', 'roles'))

export const rollenStand = () => STAND
export const rollenFehler = () => STAND.fehler
export const handoffZiele = () => STAND.handoffZiele
export const werkzeugeFuer = (rolle) => STAND.werkzeuge.get(rolle) ?? null
export const hatWerkzeuge = (rolle) => (werkzeugeFuer(rolle) ?? []).length > 0
