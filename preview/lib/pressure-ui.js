/* Druck der Welt und das eine Spielende.

   Beides ist Lesart des Snapshots: `pressure` und `status` kommen aus dem Kern.
   Eroberung ist Besatzung, kein Ende; das Ende ist `gameOver` (keine Bewohner).
   Die Seite rechnet nichts nach und führt keinen zweiten Zähler. */
import { game, el } from "./state.js";
import { controlNameOf, regionNameById } from "./world-map.js";

export const EXPANSION_NAME = ["ruhig", "spürbar", "hoch", "überdehnt"];
export const STAGNATION_NAME = ["ruhig", "spürbar", "hoch", "kritisch"];

function level(names, value) {
  const index = Math.max(0, Math.min(names.length - 1, Number(value) || 0));
  return names[index];
}

/* Eine Zeile für beide Drücke: Lage, Zahl und was sie bedeuten. */
export function pressureLine(pressure) {
  const data = pressure || { expansion: 0, stagnation: 0, claims: 0, open: 0, threat: 0, defense: 1, idle: 0 };
  const worst = Math.max(Number(data.expansion) || 0, Number(data.stagnation) || 0);
  const parts = [];
  if (data.expansion > 0) {
    const regions = data.claims === 1 ? "Region" : "Regionen";
    parts.push(`Expansion ${level(EXPANSION_NAME, data.expansion)}: ${data.claims} ${regions}, `
      + `Garnison ${data.threat} gegen ${data.defense}`);
  }
  if (data.stagnation > 0) {
    parts.push(`Stagnation ${level(STAGNATION_NAME, data.stagnation)}: `
      + `${data.idle} Tage ohne neue Region`);
  }
  if (!parts.length) {
    parts.push(`Druck ruhig · ${data.open} Nachbarn offen`);
  }
  return { tone: worst >= 2 ? "bad" : worst >= 1 ? "warn" : "good", text: parts.join(" · ") };
}

/* Das einzige Spielende ist die leere Siedlung. Besatzung wird nicht als
   Blocker gezeigt: Die Sandbox läuft mit den verbliebenen Bewohnern weiter. */
export function renderOverlay(state) {
  const over = el("over");
  if (!over) return;
  if (!state || !state.gameOver) {
    over.hidden = true;
    return;
  }
  over.hidden = false;
  over.innerHTML = `<b>Alle Bewohner sind gestorben.</b>`
    + `<span>Die Sandbox ist zu Ende. Neustart beginnt denselben Anfang.</span>`;
}

/* Der Überfall als Satz. Der Kern liefert Position, Tag und Verluste; hier
   steht nur, was das für die Siedlung bedeutet. */
/* Die fünf Zustände der Weltbedrohung, wie der Kern sie zählt. Der Name steht
   mit der Zahl im Satz, damit Karte und Zeile dasselbe sagen. */
export const THREAT_STATE_NAME = {
  0: "neutral", 1: "marschiert", 2: "angekommen", 3: "abgewehrt", 4: "angeschlossen",
};

export function threatStateName(threat) {
  const state = Number(threat && threat.state) || 0;
  return THREAT_STATE_NAME[state] || "unbekannt";
}

export function threatLine(threat) {
  if (!threat || !threat.region) return "";
  const state = Number(threat.state) || 0;
  const head = `${threatStateName(threat)} (${state}) · `;
  const place = regionNameById(threat.region);
  const archers = Number(threat.archers) || 0;
  const strength = Number(threat.strength) || 0;
  const price = Number(threat.price) || 0;
  if (state === 0) {
    return head + `Kein Zug unterwegs: ${controlNameOf(threat.faction)} steht in ${place}, `
      + `${threat.distance} Tagesmärsche entfernt. Der Anschluss wird ${price} Steine kosten.`;
  }
  if (state === 1) {
    return head + `Überfall unterwegs: ${controlNameOf(threat.faction)} aus ${regionNameById(threat.from)} `
      + `steht in ${place}, Ankunft an Tag ${threat.arrivesDay}. `
      + `${strength} Bürger ohne Wache, ${archers} Wachen halten ${strength - (Number(threat.losses) || 0)} ab. `
      + `Anschluss kostet ${price} Steine.`;
  }
  if (state === 2) {
    return head + `Überfall angekommen: ${Number(threat.losses) || 0} Bürger getötet, `
      + `${archers} Wachen haben gehalten. Kein Tribut gezahlt — der Anschluss hätte ${price} Steine gekostet.`;
  }
  if (state === 4) {
    return head + `Angeschlossen: ${Number(threat.paid) || 0} Steine Tribut gezahlt, der Zug ist umgekehrt und `
      + `fordert nichts. Der Frieden gilt eine Welle — die nächste zieht wieder los.`;
  }
  return head + `Überfall abgewehrt: ${archers} Wachen hielten ${strength} Angreifer auf. `
    + `Kein Tribut gezahlt — der Anschluss hätte ${price} Steine gekostet.`;
}

/* Für die Weltkarte: dieselben Zahlen als Satz. */
export function pressureSummary() {
  const state = game.state;
  if (!state) return "";
  const line = pressureLine(state.pressure);
  return line.text;
}
