/* Das nächste Ziel in der Statusleiste. Reine Lesart des Snapshots: Vorrat, dann
   Zuwanderung, dann Arbeit. Kein zweiter Zustand, keine eigene Regel. */
import { regionNameById } from "./world-map.js";

// DOC-012: Der Zug steht in der Statusleiste, bevor er ankommt.
function raidLine(state) {
  const threat = (state && state.threat) || {};
  if (!threat.region) return null;
  const stateId = Number(threat.state);
  const place = regionNameById(threat.from);
  const day = Number(threat.arrivesDay) || 0;
  const strength = Number(threat.strength) || 0;
  const archers = Number(threat.archers) || 0;
  const losses = Number(threat.losses) || 0;
  const held = Math.max(0, strength - losses);
  const word = archers === 1 ? "Wache hält" : "Wachen halten";
  /* Ohne Anspruch steht der Zug nur am Rand. Wer an seinem Ankunftstag
     beansprucht, holt ihn ins Haus: der naechste Tageswechsel toetet sofort,
     ohne dass die Leiste je gewarnt haette. Genau an diesem Tag warnt sie. */
  if (stateId === 0) {
    if (day > Number(state.day || 0)) return null;
    return {
      tone: "warn",
      text: `Überfall aus ${place}: der Zug steht vor der Tür, ${strength} Bürger. `
        + `Ein Anspruch jetzt bringt ihn ins Haus — warte, bis er vorbei ist.`,
    };
  }
  if (stateId === 2) {
    return {
      tone: "warn",
      text: `Überfall aus ${place}: ${losses} Bürger getötet, ${archers} ${word} ${held} ab. `
        + `Die Karte zeigt, wo der Zug steht.`,
    };
  }
  if (stateId === 4) {
    return {
      tone: "",
      text: `Anschluss aus ${place}: ${Number(threat.paid) || 0} Steine Tribut, der Zug ist umgekehrt.`,
    };
  }
  if (stateId === 3) {
    return {
      tone: "",
      text: `Überfall aus ${place} abgewehrt: ${archers} ${word} ${strength} Angreifer ab.`,
    };
  }
  if (archers === 0) {
    return {
      tone: "warn",
      text: `Überfall aus ${place}: Ankunft Tag ${day}, keine Wache — ${losses} Bürger sterben. `
        + `Wache halten oder Anschluss kaufen.`,
    };
  }
  if (losses === 0) {
    return { tone: "", text: `Überfall aus ${place}: Ankunft Tag ${day}, ${archers} ${word} alle ${strength} ab.` };
  }
  return {
    tone: "warn",
    text: `Überfall aus ${place}: Ankunft Tag ${day}, ${archers} ${word} ${held} von ${strength} ab — `
      + `${losses} sterben.`,
  };
}

export function nextGoal({ state, meta, working, citizens }) {
  const raid = raidLine(state);
  if (raid) return { text: raid.text, tone: raid.tone, threat: true };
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
