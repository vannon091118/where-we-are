/* Das nächste Ziel in der Statusleiste. Reine Lesart des Snapshots: Vorrat, dann
   Zuwanderung, dann Arbeit. Kein zweiter Zustand, keine eigene Regel. */
export function nextGoal({ state, meta, working, citizens }) {
  const food = state.store[meta.foodResource] || 0;
  const provisions = state.provisions || { level: 0 };
  const migration = state.migration || { possible: 0 };
  if (provisions.level >= 3) {
    return "Personen stehen am Hungeranschlag. Trag Beeren ins Lager, sonst sterben sie am Tageswechsel.";
  }
  if (provisions.level === 2) {
    /* Stufe 2 heißt: jemand ist über der Essensschwelle oder das Lager ist leer. */
    return food > 0
      ? `${provisions.hungry || citizens.length} hungrig. Beeren ins Lager, dann essen sie am Feuer.`
      : "Kein Vorrat. Sammle Beeren am Strauch und trag sie ins Lager.";
  }
  /* Zuwanderung steht vor der Arbeit: die Siedlung wächst am Anfang über
     Menschen, nicht über Zuweisungen. */
  if (migration.possible > 0 && citizens.length < meta.people + 5) {
    return `${migration.possible} könnten zuwandern. Öffne Arbeit und nimm sie auf.`;
  }
  if (working === 0) {
    return `${citizens.length} ohne Arbeit. Öffne Arbeit und weise eine Stätte oder ein Rezept zu.`;
  }
  if (food >= meta.foodPerDayMilli) {
    return "Das Lager reicht für den nächsten Tag.";
  }
  return `${working} bei der Arbeit. Trag Beeren ins Lager, bevor der Tag endet.`;
}
