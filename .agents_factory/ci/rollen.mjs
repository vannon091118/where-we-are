// Rollen-Registry: eine Quelle. Gelesen wird ausschliesslich roles/<rolle>.txt.
// Fehlende oder doppelte Kopfzeilen sind ein Fehler, kein stiller Fallback.
// HANDOFF: ja|nein  darf selbst Handoffs senden
// ZIELBAR: ja|nein  darf Handoffs empfangen (Default: wie HANDOFF)
// ZIEL: alle        jedes empfangsfaehige Ziel, auch die eigene Rolle
// ZIEL: liste       ausdrueckliche Ziele; 'alle' gemischt mit Namen ist ein Fehler
import { readdirSync, readFileSync } from 'node:fs'
import path from 'node:path'

const KOPF = /^(HANDOFF|ZIEL|ZIELBAR|WERKZEUGE):\s*(.*)$/gm
const FENCE = /^```[\s\S]*?^```[ \t]*$/gm
const WERKZEUG = /^(list_dir|read_file|search_code|run_command)$/

function leeresErgebnis(fehler) {
  return {
    rollen: new Set(), faehig: new Set(), zielbar: new Set(), ziele: new Map(),
    handoffZiele: new Set(), werkzeuge: new Map(), texte: new Map(), fehler,
  }
}

export function ladeRollen(verzeichnis) {
  const fehler = []
  const rollen = new Set()
  const faehig = new Set()
  const zielbar = new Set()
  const zielRoh = new Map()
  const werkzeuge = new Map()
  const texte = new Map()
  let eintraege = []
  try {
    eintraege = readdirSync(verzeichnis, { withFileTypes: true })
  } catch (f) {
    return leeresErgebnis([`Rollenverzeichnis nicht lesbar: ${f.message}`])
  }
  const dateien = []
  for (const eintrag of eintraege.sort((a, b) => a.name.localeCompare(b.name))) {
    if (eintrag.isDirectory()) {
      fehler.push(`${eintrag.name}: Unterordner im Rollenverzeichnis`)
      continue
    }
    if (!eintrag.name.endsWith('.txt')) {
      fehler.push(`${eintrag.name}: keine Rollendatei (.txt)`)
      continue
    }
    dateien.push(eintrag.name)
  }
  if (!dateien.length) fehler.push('Rollenverzeichnis ohne Rollendatei')
  for (const datei of dateien) {
    const rolle = datei.slice(0, -4)
    rollen.add(rolle)
    let text
    try {
      text = readFileSync(path.join(verzeichnis, datei), 'utf8')
    } catch (f) {
      fehler.push(`${rolle}: nicht lesbar (${f.message})`)
      continue
    }
    texte.set(rolle, text)
    // Kopfzeilen ausserhalb von Codebloecken, je Schluessel genau einmal.
    const kopf = {}
    for (const treffer of text.replace(FENCE, '').matchAll(KOPF)) {
      const [, schluessel, wert] = treffer
      if (schluessel in kopf) fehler.push(`${rolle}: Kopfzeile ${schluessel} doppelt`)
      else kopf[schluessel] = wert.trim()
    }
    if (!text.replace(FENCE, '').match(/^SKILLS:\s*\S/m)) fehler.push(`${rolle}: SKILLS-Zeile fehlt`)
    const sendet = kopf.HANDOFF === 'ja'
    if (kopf.HANDOFF === 'ja' || kopf.HANDOFF === 'nein') {
      if (sendet) faehig.add(rolle)
      const liste = (kopf.ZIEL ?? '').split(',').map((z) => z.trim()).filter(Boolean)
      if (sendet && !liste.length) fehler.push(`${rolle}: HANDOFF ja ohne ZIEL`)
      if (!sendet && kopf.ZIEL !== undefined) fehler.push(`${rolle}: ZIEL bei HANDOFF nein`)
      if (liste.includes('alle') && liste.length > 1) fehler.push(`${rolle}: 'alle' nur allein, nicht mit Namen gemischt`)
      if (liste.length) zielRoh.set(rolle, liste)
    } else {
      fehler.push(`${rolle}: HANDOFF fehlt oder ist nicht ja/nein`)
    }
    // Empfangsrecht ist unabhaengig vom Senderecht: 'sendet, empfaengt nicht' ist ein
    // gueltiger Zustand (post-commit), 'empfaengt, sendet nicht' ebenso (publish).
    const empfaengt = kopf.ZIELBAR ?? (sendet ? 'ja' : 'nein')
    if (empfaengt === 'ja') zielbar.add(rolle)
    else if (empfaengt !== 'nein') fehler.push(`${rolle}: ZIELBAR ist nicht ja/nein`)
    if (kopf.WERKZEUGE === undefined) {
      fehler.push(`${rolle}: WERKZEUGE fehlt`)
    } else if (kopf.WERKZEUGE === 'keine') {
      werkzeuge.set(rolle, [])
    } else {
      const liste = kopf.WERKZEUGE.split(',').map((w) => w.trim()).filter(Boolean)
      const unbekannt = liste.filter((w) => !WERKZEUG.test(w))
      if (unbekannt.length) fehler.push(`${rolle}: unbekannte Werkzeuge ${unbekannt.join(', ')}`)
      else werkzeuge.set(rolle, liste)
    }
  }
  // 'alle' heisst: jedes empfangsfaehige Ziel, auch die eigene Rolle. Wer ZIELBAR
  // verneint, bleibt draussen, auch wenn er selbst senden darf.
  const ziele = new Map()
  for (const [rolle, liste] of zielRoh) {
    const aufgeloest = liste.includes('alle') ? [...zielbar] : liste
    if (new Set(aufgeloest).size !== aufgeloest.length) fehler.push(`${rolle}: ZIEL doppelt`)
    ziele.set(rolle, new Set(aufgeloest))
    for (const ziel of aufgeloest) if (!rollen.has(ziel)) fehler.push(`${rolle}: Ziel ${ziel} hat keine Rollendatei`)
  }
  for (const rolle of faehig) if (!ziele.has(rolle)) fehler.push(`${rolle}: HANDOFF ja ohne aufloesbares ZIEL`)
  // Die Zielunion entsteht genau hier. Wer sie braucht, liest sie; niemand baut
  // sie ein zweites Mal aus den Einzelzielen.
  const handoffZiele = new Set([...ziele.values()].flatMap((s) => [...s]))
  return { rollen, faehig, zielbar, ziele, handoffZiele, werkzeuge, texte, fehler }
}
