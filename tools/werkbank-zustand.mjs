// Werkbank-Zustand: Rohwerte, keine Anzeigeformatierung. Die Darstellung rechnet.
// Haengt ausschliesslich an werkbank-quelle.mjs.
import path from 'node:path'
import {
  ARCHIV,
  BASIS,
  RES,
  ROOT,
  daemon,
  ereignisse,
  leases,
  letzterRun,
  liste,
  manifeste,
  marker,
  reviews,
  workerGrenze,
} from './werkbank-quelle.mjs'

export function zustand(sollRun) {
  const offen = manifeste(RES)
  const archiv = manifeste(ARCHIV)
  const alle = [...archiv, ...offen]
  const laufend = offen.find((r) => r.manifest.status === 'running' || r.manifest.commit === 'pending')
  const gewaehlt = sollRun ? alle.find((r) => String(r.nummer) === String(sollRun)) ?? null : laufend ?? alle.slice(-1)[0] ?? null
  return {
    zeit: new Date().toISOString(),
    lastRun: letzterRun(),
    worker: workerGrenze(),
    marker: marker(),
    daemon: daemon(),
    leases: leases(),
    inbox: liste(path.join(BASIS, 'inbox')).filter((n) => n.endsWith('.json')).length,
    reviews: reviews(),
    ereignisse: ereignisse(),
    laufend: Boolean(laufend),
    run: gewaehlt
      ? {
          nummer: gewaehlt.nummer,
          name: gewaehlt.manifest.name ?? null,
          status: gewaehlt.manifest.status ?? null,
          commit: gewaehlt.manifest.commit ?? null,
          checkpoint: gewaehlt.manifest.checkpoint?.phase ?? null,
          checkpointFehlt: gewaehlt.manifest.checkpoint?.fehlt ?? [],
          gestartet: gewaehlt.manifest.gestartet ?? null,
          beendet: gewaehlt.manifest.beendet ?? null,
          pfad: path.relative(ROOT, gewaehlt.pfad).split(path.sep).join('/'),
          nebenbahn: gewaehlt.manifest.nebenbahn ?? null,
          jobs: (gewaehlt.manifest.jobs ?? []).map((j) => ({
            nr: j.nr,
            rolle: j.rolle,
            modus: j.modus,
            status: j.status,
            exit: j.exit ?? null,
            runId: j.runId ?? null,
            key: j.key ?? null,
            flach: Boolean(j.flach),
            contract: j.contract ? { ok: Boolean(j.contract.ok), status: j.contract.status ?? null, versuche: j.contract.versuche ?? null } : null,
            handoffs: (j.handoffs ?? []).length,
            handoffFehler: (j.handoffFehler ?? []).length,
            gestartet: j.gestartet ?? null,
            beendet: j.beendet ?? null,
          })),
        }
      : null,
    archiv: archiv.map((r) => ({ nummer: r.nummer, name: r.manifest.name ?? null, status: r.manifest.status ?? null })),
  }
}
