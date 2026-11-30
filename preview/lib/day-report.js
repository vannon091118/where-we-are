/* Der Tag als Ereignis: beim Tageswechsel liest die Seite zwei Kern-Snapshots
   und benennt den Unterschied. Keine Zahl entsteht hier — jede ist ein Feld aus
   dem Kern oder die Differenz zweier Kern-Antworten. Es wird nichts simuliert
   und kein Befehl geschickt: der Bericht ist reine Lesart. */
import { game, el } from "./state.js";

const size = (milli) => (Number(milli || 0) / 1000).toLocaleString("de-DE", {
  minimumFractionDigits: 1, maximumFractionDigits: 1,
});
const signed = (delta) => `${delta > 0 ? "+" : "−"}${size(Math.abs(delta))}`;
const num = (value) => Number(value || 0).toLocaleString("de-DE");
const short = (hash) => (hash ? `${String(hash).slice(0, 10)}…` : "—");

/* `last` ist der Snapshot davor, `anchor` der erste Snapshot des laufenden
   Tages. Ein Bericht vergleicht den Tagesanfang mit dem Tageswechsel: sonst
   zählt er nur den letzten Tick statt des ganzen Tages. */
let last = null;
let anchor = null;

function snapshotOf(state) {
  const provisions = state.provisions || {};
  const knowledge = state.knowledge || {};
  return {
    day: Number(state.day || 0),
    hash: String(state.hash || ""),
    store: { ...(state.store || {}) },
    pools: (knowledge.pools || []).reduce((sum, value) => sum + Number(value || 0), 0),
    known: Number(knowledge.known || 0),
    discovery: Number(knowledge.last || 0),
    deaths: Number(provisions.deaths || 0),
    arrivals: Number(provisions.arrivals || 0),
    citizens: (state.citizens || []).length,
  };
}

function foodOf(state) {
  return Number((state.store || {})[game.meta.foodResource] || 0);
}

function hungryNow(state) {
  const threshold = (state.needs && state.needs.eatAtHunger) || 0;
  return (state.citizens || []).filter((citizen) => citizen.hunger >= threshold).length;
}

/* Die Zeile nennt, was der Tag getan hat: Vorrat, Menschen, Wissen. */
function buildReport(before, now) {
  const changed = [];
  for (const [key, value] of Object.entries(now.store || {})) {
    const delta = Number(value || 0) - Number(before.store[key] || 0);
    if (Math.abs(delta) >= 1000) changed.push({ key, delta });
  }
  changed.sort((left, right) => Math.abs(right.delta) - Math.abs(left.delta));

  const parts = [];
  for (const entry of changed.slice(0, 3)) {
    const name = (game.meta.display || {})[entry.key] || entry.key;
    parts.push(`${name} ${signed(entry.delta)}`);
  }

  const deaths = now.provisions ? Number(now.provisions.deaths || 0) - before.deaths : 0;
  const arrivals = now.provisions ? Number(now.provisions.arrivals || 0) - before.arrivals : 0;
  const citizens = (now.citizens || []).length;
  parts.push(`${num(citizens)} Bewohner`);

  const knowledgeDelta = ((now.knowledge || {}).pools || [])
    .reduce((sum, value) => sum + Number(value || 0), 0) - (before.pools || 0);
  /* Pools sind Zählungen aus dem Kern, keine Milli-Einheiten: keine Kommastelle. */
  if (knowledgeDelta > 0) parts.push(`Wissen +${num(knowledgeDelta)}`);
  if (deaths > 0) parts.push(`${deaths} tot`);
  else parts.push("keine Toten");
  if (arrivals > 0) parts.push(`${arrivals} zugewandert`);

  const discovery = Number(((now.knowledge || {}).last) || 0);
  if (discovery > 0 && discovery !== before.discovery) {
    const entry = (game.meta.discoveries || []).find((item) => item.id === discovery);
    parts.push(`Erkenntnis ${entry ? entry.display : discovery}`);
  }

  const hungry = hungryNow(now);
  if (hungry > 0) parts.push(`${hungry} hungrig`);

  const food = foodOf(now);
  const daily = Number(game.meta.foodPerDayMilli || 0);
  let tone = "good";
  let verdict = "Der Tag trug.";
  if (deaths > 0) {
    tone = "bad";
    verdict = `${deaths} Bewohner haben den Tag nicht getragen.`;
  } else if (food < daily) {
    tone = "warn";
    verdict = `Der Vorrat trägt den nächsten Tag nicht: ${size(food)} von ${size(daily)}.`;
  } else if (hungry > 0) {
    tone = "warn";
    verdict = `${hungry} hungrig am Tageswechsel.`;
  }

  const day = now.day - 1;
  return {
    day,
    hash: String(now.hash || ""),
    tone,
    lines: parts,
    text: `Tag ${day}: ${parts.join(" · ")}.`,
    verdict,
  };
}

function entry(report) {
  const item = document.createElement("li");
  item.className = `dayEntry ${report.tone}`;
  item.dataset.day = String(report.day);
  const head = document.createElement("b");
  head.textContent = `Tag ${report.day}`;
  const hash = document.createElement("i");
  hash.textContent = short(report.hash);
  head.append(" ", hash);
  const body = document.createElement("span");
  body.textContent = report.lines.join(" · ");
  const tail = document.createElement("u");
  tail.textContent = report.verdict;
  item.append(head, body, tail);
  return item;
}

function render(report) {
  const log = el("dayLog");
  if (log) log.prepend(entry(report));
  const foot = el("dayFoot");
  if (foot) {
    foot.textContent = `Hash ${short(report.hash)} · Der Bericht ist die Differenz zweier Kern-Snapshots; `
      + "er schickt keinen Befehl und ändert den Zustand nicht.";
  }
  const button = el("days");
  if (button) button.dataset.fresh = "1";
}

export function mountDayReport() {
  const panel = el("dayPanel");
  const knob = el("days");
  if (!panel || !knob) return;
  const toggle = (open) => {
    panel.hidden = !open;
    knob.setAttribute("aria-pressed", String(open));
    if (open) {
      delete knob.dataset.fresh;
      const log = el("dayLog");
      if (log && !log.children.length) {
        const empty = document.createElement("li");
        empty.className = "dayEntry quiet";
        empty.textContent = "Noch kein Tageswechsel in dieser Sitzung. Drück „Tag“, dann steht der erste Eintrag hier.";
        log.append(empty);
      }
    }
  };
  knob.addEventListener("click", () => toggle(panel.hidden));
  el("dayClose").addEventListener("click", () => toggle(false));
  /* Prüfhaken für den Durchklick: nur lesen, nichts setzen. */
  window.dayReport = { get last() { return last; }, get anchor() { return anchor; } };
}

/* Wird nach jedem Snapshot gerufen. Läuft der Tag zurück (Neustart, geladener
   Stand), setzt der Bericht neu an und behauptet keinen Tag. */
export function trackDay(state, { say } = {}) {
  if (!state) return null;
  const before = last;
  last = snapshotOf(state);
  if (!before) { anchor = last; return null; }
  if (Number(state.day || 0) < before.day) {
    /* Neustart oder ein älterer Stand: die alten Einträge gehören zu einer
       anderen Welt und zu anderen Hashes. Weg damit, statt zu mischen. */
    const log = el("dayLog");
    if (log) log.textContent = "";
    const foot = el("dayFoot");
    if (foot) foot.textContent = "";
    anchor = last;
    return null;
  }
  if (Number(state.day || 0) === before.day) { anchor = anchor || last; return null; }
  const report = buildReport(anchor || before, state);
  anchor = last;
  render(report);
  if (say) say(`${report.text} ${report.verdict}`, report.tone);
  return report;
}
