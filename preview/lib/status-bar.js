/* Das nächste Ziel in der Statusleiste. Reine Lesart des Snapshots: Vorrat, dann
   Zuwanderung, dann Arbeit. Kein zweiter Zustand, keine eigene Regel. */
import { regionNameById } from "./world-map.js";

// DOC-012: Der Zug steht in der Statusleiste, bevor er ankommt.
function raidLine(state) {
  const threat = (state && state.threat) || {};
  if (Number(threat.state) !== 1) return "";
  const place = regionNameById(threat.from);
  const day = Number(threat.arrivesDay) || 0;
  const strength = Number(threat.strength) || 0;
  const archers = Number(threat.archers) || 0;
  const losses = Number(threat.losses) || 0;
  const held = Math.max(0, strength - losses);
  const word = archers === 1 ? "Wache hält" : "Wachen halten";
  if (archers === 0) {
    return `Überfall aus ${place}: Ankunft Tag ${day}, keine Wache — ${losses} Bürger sterben. `
      + `Wache halten oder Anschluss kaufen.`;
  }
  if (losses === 0) {
    return `Überfall aus ${place}: Ankunft Tag ${day}, ${archers} ${word} alle ${strength} ab.`;
  }
  return `Überfall aus ${place}: Ankunft Tag ${day}, ${archers} ${word} ${held} von ${strength} ab — `
    + `${losses} sterben.`;
}

export function nextGoal({ state, meta, working, citizens }) {
  const raid = raidLine(state);
  if (raid) return { text: raid, tone: "warn" };
  const food = state.store[meta.foodResource] || 0;
  const provisions = state.provisions || { level: 0 };
  const migration = state.migration || { possible: 0 };
  if (provisions.level >= 3) {
    return { text: "Personen stehen am Hungeranschlag. Trag Beeren ins Lager, sonst sterben sie am Tageswechsel.", tone: "" };
  }
  if (provisions.level === 2) {
    /* Stufe 2 heißt: jemand ist über der Essensschwelle oder das Lager ist leer. */
    return food > 0
      ? { text: `${provisions.hungry || citizens.length} hungrig. Beeren ins Lager, dann essen sie am Feuer.`, tone: "" }
      : { text: "Kein Vorrat. Sammle Beeren am Strauch und trag sie ins Lager.", tone: "" };
  }
  /* Zuwanderung steht vor der Arbeit: die Siedlung wächst am Anfang über
     Menschen, nicht über Zuweisungen. */
  if (migration.possible > 0 && citizens.length < meta.people + 5) {
    return { text: `${migration.possible} könnten zuwandern. Öffne Arbeit und nimm sie auf.`, tone: "" };
  }
  if (working === 0) {
    return { text: `${citizens.length} ohne Arbeit. Öffne Arbeit und weise eine Stätte oder ein Rezept zu.`, tone: "" };
  }
  if (food >= meta.foodPerDayMilli) {
    return { text: "Das Lager reicht für den nächsten Tag.", tone: "" };
  }
  return { text: `${working} bei der Arbeit. Trag Beeren ins Lager, bevor der Tag endet.`, tone: "" };
}
