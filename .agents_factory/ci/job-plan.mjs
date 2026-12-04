// Job-Planung und Handoffs: reine Struktur, keine Laufzeit-Nebenwirkungen.
import { existsSync } from 'node:fs'
import path from 'node:path'

export function jobPlan({ ROOT, BASE, STAND, MAX_JOBS, MAX_TIEFE }) {
  // Ein Stand statt getrennter Mengen: Zielleisten und Union koennen nicht auseinanderlaufen.
  const { rollen: ROLLEN, faehig: HANDOFF_FAEHIG, ziele: ZIELE, handoffZiele: HANDOFF_ZIELE, texte: TEXTE } = STAND ?? {}
  // Kein Optional-Fallback: ohne die abgeleiteten Rollenmengen wird nicht geplant.
  if (!ROLLEN || !HANDOFF_FAEHIG || !ZIELE || !HANDOFF_ZIELE || !TEXTE) throw new Error('jobPlan: STAND mit rollen, faehig, ziele, handoffZiele und texte ist Pflicht')
  // Der Rollentext kommt aus dem bereits gelesenen Stand (rollen.mjs), nicht aus
  // einem zweiten readFileSync. Ein fehlender Text ist ein Fehler, kein leeres []
  // (das wuerde die Pflichtfeldpruefung stillschweigend abschalten).
  function rollenText(rolle) {
    const text = TEXTE.get(rolle)
    if (typeof text !== 'string') throw new Error(`Rolle ${rolle} hat keinen Rollentext`)
    return text
  }

  function skillsFuer(rolle) {
    return [...rollenText(rolle).matchAll(/^SKILLS:\s*(.+)$/gm)].flatMap((treffer) => treffer[1].split(',').map((p) => p.trim()).filter(Boolean))
  }

  function pflichtfelder(rolle) {
    return [...rollenText(rolle).matchAll(/\{\{([a-zA-Z0-9_]+)\}\}/g)].map((t) => t[1]).filter((k) => k !== 'Skillinhalt')
  }

  function neuerJob(werte) {
    return {
      nr: '001', rolle: '', modus: 'llm', felder: {}, env: {}, status: 'offen',
      herkunft: null, flach: false, freigaben: [], skills: [], kontext: '',
      kontextQuelle: '', kette: [], dependsOn: [], contract: null, korrektur: false,
      handoffFehler: [], tiefe: 0, runId: null, key: null, exit: null, handoffs: [],
      schluessel: null, automatisch: false, quellen: [], ...werte,
    }
  }

  function neueJobs(jobs, tiefe, herkunft) {
    return jobs.map((job, i) => neuerJob({
      nr: String(i + 1).padStart(3, '0'),
      rolle: job.rolle,
      modus: job.modus ?? 'llm',
      felder: job.felder ?? {},
      env: job.env ?? {},
      herkunft: herkunft ?? null,
      flach: jobs.length === 1,
      freigaben: Array.isArray(job.freigaben) ? job.freigaben : [],
      skills: skillsFuer(job.rolle),
      dependsOn: job.dependsOn ?? [],
      tiefe,
    }))
  }

  // Der Distill-Job wird aus den Ergebnissen der beendeten Jobs gebaut. Die
  // Job-Struktur bleibt beim Plan-Owner, nicht beim Scheduler.
  function distillJob(nummer, jobs) {
    const kopf = [
      `Destilliere Run ${nummer}. Alle vorherigen Jobs sind beendet; ihre Ergebnisse stehen unten.`,
      '',
    ]
    const teile = jobs.map((j) => `Job ${j.nr} (${j.rolle}): status=${j.status} exit=${j.exit ?? 'null'}\n{{job:${j.nr}}}\n`)
    return neuerJob({
      nr: String(jobs.length + 1).padStart(3, '0'),
      rolle: 'distill',
      felder: { auftrag: [...kopf, ...teile].join('\n') },
      skills: skillsFuer('distill'),
      quellen: jobs.map((j) => j.nr),
      automatisch: true,
    })
  }

  function planFehler(plan) {
    if ((plan.jobs ?? []).length > MAX_JOBS - 1) return `Plan mit ${plan.jobs.length} Jobs laesst keinen Platz fuer die Destillation (max. ${MAX_JOBS - 1})`
    const nummern = new Set((plan.jobs ?? []).map((_, i) => String(i + 1).padStart(3, '0')))
    for (const [i, job] of (plan.jobs ?? []).entries()) {
      if (!ROLLEN.has(job.rolle)) return `unbekannte Rolle ${job.rolle}`
      if (job.rolle === 'distill') return 'distill wird automatisch angehaengt und darf nicht im Plan stehen'
      if (job.modus !== undefined && job.modus !== 'llm' && job.modus !== 'check') return `unbekannter Modus fuer ${job.rolle}: ${job.modus}`
      if (job.freigaben !== undefined && !Array.isArray(job.freigaben)) return `Freigaben fuer ${job.rolle} sind kein Array`
      const unbekannt = (job.freigaben ?? []).filter((x) => x !== 'tests' && x !== 'scripts')
      if (unbekannt.length) return `unbekannte Freigabe: ${unbekannt.join(', ')}`
      for (const dep of job.dependsOn ?? []) {
        if (!nummern.has(dep)) return `Abhaengigkeit ${dep} existiert nicht`
        if (dep >= String(i + 1).padStart(3, '0')) return `Abhaengigkeit ${dep} ist nicht vor dem Job`
      }
    }
    return ''
  }

  function handoffsAus(text) {
    const liste = []
    const fehler = []
    for (const zeile of String(text).split(/\r?\n/)) {
      const treffer = zeile.match(/^HANDOFF\s+(\{.*\})\s*$/)
      if (!treffer) continue
      try {
        const h = JSON.parse(treffer[1])
        if (!h || typeof h !== 'object' || !h.rolle) {
          fehler.push(`HANDOFF ohne Rolle: ${zeile.slice(0, 120)}`)
          continue
        }
        liste.push({ rolle: h.rolle, modus: h.modus ?? 'llm', felder: h.felder ?? {}, env: h.env, kontext: h.kontext, freigaben: h.freigaben })
      } catch {
        fehler.push(`HANDOFF-JSON ungueltig: ${zeile.slice(0, 120)}`)
      }
    }
    return { liste, fehler }
  }

  function handoffPruefung(run, job, h) {
    if (!HANDOFF_FAEHIG.has(job.rolle)) return `Rolle ${job.rolle} darf keine Handoffs senden`
    if (!ROLLEN.has(h.rolle)) return `unbekannte Rolle ${h.rolle}`
    if (!HANDOFF_ZIELE.has(h.rolle)) return `Rolle ${h.rolle} ist kein Handoff-Ziel`
    if (!ZIELE.has(job.rolle)) return `Rolle ${job.rolle} hat keine Zielleiste`
    if (!ZIELE.get(job.rolle).has(h.rolle)) return `Rolle ${job.rolle} darf nicht an ${h.rolle} abgeben`
    if (h.modus !== 'check' && h.modus !== 'llm') return `ungueltiger Modus ${h.modus}`
    if (h.modus === 'check') return 'Handoff darf keinen check-Modus anfordern; das ist nur dem Main-Agent-Plan erlaubt'
    if (h.freigaben) return 'Handoff darf keine Main-Freigaben setzen'
    if (h.kontext !== undefined && typeof h.kontext !== 'string') return 'Handoff-Kontext ist kein String'
    if (h.kontext && h.kontext.length > 12000) return 'Handoff-Kontext > 12000 Zeichen'
    if (!h.felder || typeof h.felder !== 'object' || Array.isArray(h.felder)) return 'Handoff-Felder fehlen oder sind kein Objekt'
    const leer = pflichtfelder(h.rolle).filter((k) => !String(h.felder[k] ?? '').trim())
    if (leer.length) return `Pflichtfelder fehlen: ${leer.join(', ')}`
    const skills = skillsFuer(h.rolle)
    if (!skills.length) return `Rolle ${h.rolle} hat keinen Skill`
    if (skills.some((p) => !existsSync(path.join(ROOT, p)))) return `Skill fehlt: ${skills.join(', ')}`
    if (h.env !== undefined) return 'Handoff darf keine Umgebung setzen'
    if (job.tiefe + 1 > MAX_TIEFE) return `Handoff-Tiefe ${job.tiefe + 1} > ${MAX_TIEFE}`
    if (run.manifest.jobs.length >= MAX_JOBS - 1) return `Job-Obergrenze ${MAX_JOBS} erreicht; ein Platz bleibt fuer die Destillation`
    const schluesselWert = `${h.rolle}|${h.modus}|${JSON.stringify(h.felder)}`
    if (run.manifest.jobs.some((j) => j.schluessel === schluesselWert)) return 'Duplikat'
    h.schluessel = schluesselWert
    return ''
  }

  return { neuerJob, neueJobs, distillJob, planFehler, handoffsAus, handoffPruefung, skillsFuer, handoffFaehig: HANDOFF_FAEHIG }
}
