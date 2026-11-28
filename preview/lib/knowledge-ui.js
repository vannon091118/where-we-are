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

/* Ein Rezept, das genau die zuletzt erkannte Voraussetzung braucht: die
   Erkenntnis hat die Herstellung freigeschaltet. */
function freedRecipe(state, meta) {
  const last = Number(state.knowledge.last || 0);
  if (!last) return null;
  const recipes = (meta && meta.recipes) || [];
  const recipe = recipes.find((item) => item.requires === last);
  if (!recipe) return null;
  const info = ((state && state.recipes) || []).find((item) => item.id === recipe.id);
  return { recipe, info };
}

/* Können und Fähigkeit je Domäne: der Pool trägt, die Übung trägt mehr. */
function skillText(knowledge, meta, domain) {
  const skill = (knowledge.skill || [])[domain - 1];
  const domains = (meta && meta.domains) || {};
  const display = domains[domain - 1] || `Domäne ${domain}`;
  if (skill === undefined || skill === null) return "";
  return `Können ${display} ${skill}`;
}

export function knowledgeLine(state, meta) {
  const knowledge = state && state.knowledge;
  const candidates = (meta && meta.discoveries) || [];
  if (!knowledge || !candidates.length) return null;

  /* Zuerst die Freischaltung: sie ist die Folge der Erkenntnis und steht ohne
     Erklärung da. */
  const freed = freedRecipe(state, meta);
  if (freed) {
    const words = skillText(knowledge, meta, freed.recipe.domain);
    return {
      tone: "good",
      text: `Herstellung frei: ${freed.recipe.display} — Erkenntnis ${freed.recipe.requiresDisplay}`
        + ` (${words}${freed.info ? `, Fähigkeit ${freed.info.ability}` : ""})`,
    };
  }

  const latest = candidates.find((entry) => entry.id === Number(knowledge.last));
  if (latest) {
    return {
      tone: "good",
      text: `Neue Erkenntnis: ${latest.display} — ${latest.domainDisplay} hat sie hervorgebracht`,
    };
  }
  const next = nextCandidate(knowledge, candidates);
  if (!next) return null;
  const words = skillText(knowledge, meta, next.entry.domain);
  return {
    tone: next.share >= 0.75 ? "good" : "warn",
    text: `Wissen ${next.entry.domainDisplay}: ${size(next.pool)} von ${size(next.entry.threshold)} bis ${next.entry.display}`
      + (words ? ` (${words})` : ""),
  };
}
