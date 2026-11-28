/* Wissen als Zeile der Lage: der gemeinsame Pool wächst mit der Arbeit, die
   Erkenntnis kommt erst am Tageswechsel. Hier wird nur gelesen und benannt. */

const size = (value) => (value / 1000).toLocaleString("de-DE", {
  minimumFractionDigits: 1, maximumFractionDigits: 1,
});

const usable = (entry, candidates) => {
  if (!entry.requires) return true;
  const parent = candidates.find((other) => other.id === entry.requires);
  return Boolean(parent && parent.known);
};

/* Ein Kandidat ohne offene Voraussetzung, der am nächsten an seiner Schwelle
   steht. Ohne Kandidaten bleibt null — dann sagt die Lage nichts über Wissen. */
function nextCandidate(knowledge, candidates) {
  const pools = knowledge.pools || [];
  let best = null;
  for (const entry of candidates) {
    if (entry.known || !usable(entry, candidates)) continue;
    /* Die Kennung ist einsbasiert, der Pool steht am Index davor. */
    const pool = Number(pools[entry.domain - 1] ?? 0);
    if (pool <= 0) continue;
    const share = pool / Math.max(1, entry.threshold);
    if (!best || share > best.share) best = { entry, pool, share };
  }
  return best;
}

export function knowledgeLine(state, meta) {
  const knowledge = state && state.knowledge;
  const candidates = (meta && meta.discoveries) || [];
  if (!knowledge || !candidates.length) return null;

  const latest = candidates.find((entry) => entry.id === Number(knowledge.last));
  if (latest) {
    return {
      tone: "good",
      text: `Neue Erkenntnis: ${latest.display} — ${latest.domainDisplay} hat sie hervorgebracht`,
    };
  }
  const next = nextCandidate(knowledge, candidates);
  if (!next) return null;
  return {
    tone: next.share >= 0.75 ? "good" : "warn",
    text: `Wissen ${next.entry.domainDisplay}: ${size(next.pool)} von ${size(next.entry.threshold)} bis ${next.entry.display}`,
  };
}
