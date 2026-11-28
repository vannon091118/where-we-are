/* Druck der Welt und das einzige Spielende.

   Beides ist Lesart des Snapshots: `pressure` und `status` kommen aus dem Kern.
   Die Seite rechnet nichts nach und führt keinen zweiten Zähler. */
import { game, el } from "./state.js";
import { controlNameOf } from "./world-map.js";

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

/* Eroberung ist das einzige Spielende. Der Kern hält die Heimat; die Seite
   zeigt, wer sie hält. */
export function renderOverlay(state) {
  const over = el("over");
  if (!over) return;
  if (!state || state.status !== "conquered") {
    over.hidden = true;
    return;
  }
  const by = (state.conquest && state.conquest.by) || 0;
  over.hidden = false;
  over.innerHTML = `<b>Die Siedlung ist erobert.</b>`
    + `<span>${controlNameOf(by)} hält die Heimat. Neustart beginnt denselben Anfang.</span>`;
}

/* Für die Weltkarte: dieselben Zahlen als Satz. */
export function pressureSummary() {
  const state = game.state;
  if (!state) return "";
  const line = pressureLine(state.pressure);
  return line.text;
}
