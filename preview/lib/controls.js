/* Werkzeugleiste unten: Arbeit-Panel, Bauen-Klappe, Tempo und Suchfeld.
   Die Uhr und der Kern bleiben in game.js; hier hängen nur die Griffe. */
import { game, el } from "./state.js";

export function setWorkOpen(open) {
  el("workPanel").hidden = !open;
  el("work").setAttribute("aria-pressed", String(open));
}

/* Suche filtert die Tasten, ohne den Zustand zu ändern. */
function filterWork(term) {
  const query = term.trim().toLowerCase();
  for (const id of ["arbeitBar", "recipeBar", "shotBar"]) {
    const bar = el(id);
    if (!bar) continue;
    for (const button of bar.querySelectorAll("button")) {
      button.hidden = query !== "" && !button.textContent.toLowerCase().includes(query);
    }
  }
}

function setSpeed(value, label, say) {
  game.speed = value;
  el("speedNormal").setAttribute("aria-pressed", String(value === 3));
  el("speedFast").setAttribute("aria-pressed", String(value === 6));
  say(`Zeit: ${label}.`, "good");
}

export function mountControls({ advance, say }) {
  el("work").addEventListener("click", () => setWorkOpen(el("workPanel").hidden));
  el("workClose").addEventListener("click", () => setWorkOpen(false));
  el("workSearch").addEventListener("input", (event) => filterWork(event.target.value));
  el("bau").addEventListener("click", () => {
    const bar = el("bauBar");
    bar.hidden = !bar.hidden;
    el("bau").setAttribute("aria-pressed", String(!bar.hidden));
  });

  el("speedNormal").addEventListener("click", () => setSpeed(3, "rasch", say));
  el("speedFast").addEventListener("click", () => setSpeed(6, "eilig", say));
  el("step").addEventListener("click", () => advance(1));
  el("dayStep").addEventListener("click", () => {
    if (!game.state) return;
    const ticksPerDay = game.meta.ticksPerDay || 144;
    /* Bis zur nächsten Tagesgrenze: der Tag endet, wenn der Tick aufgeht. */
    advance(ticksPerDay - ((game.state.tick || 0) % ticksPerDay));
  });
}
