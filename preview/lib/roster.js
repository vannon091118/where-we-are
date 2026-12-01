/* Bewohner: jede Person als eigene Zeile mit Handlung, Arbeit und Hunger.
   Die Seite liest den Snapshot und schickt nur `select`, wie der Klick auf die
   Figur; Zahlen und Handlungen entscheidet der Kern. */
// DOC-013: Jede Person steht als eigene Zeile in der Lage.
import { game, el, ACTIONS, SITE_WORD } from "./state.js";
import { selectCitizen } from "./selection.js";

let context = { refresh: null, say: null };

const size = (value) => (value / 1000).toLocaleString("de-DE", {
  minimumFractionDigits: 1, maximumFractionDigits: 1,
});

function workplaceName(id) {
  const state = game.state || {};
  const site = (game.meta.workSites || []).find((entry) => entry.id === id)
    || (state.sites || []).find((entry) => entry.id === id);
  if (!site) return `Stätte ${id}`;
  return site.display || SITE_WORD[site.type] || `Stätte ${id}`;
}

/* Eine Zeile nennt nur, was im Snapshot steht: Handlung, Platz, Hunger. */
function lineOf(citizen) {
  /* Ohne Platz steht im Kern die Handlung Arbeit; das ist Warten, nicht Arbeit. */
  const act = citizen.action === 0 && !citizen.workplace ? "wartet auf Arbeit" : ACTIONS[citizen.action] || "unterwegs";
  const place = citizen.workplace ? workplaceName(citizen.workplace) : null;
  return [act, place, `Hunger ${size(citizen.hunger)}`].filter(Boolean).join(" · ");
}

async function pick(id) {
  await selectCitizen(id, context);
}

export function renderRoster() {
  const list = el("roster");
  if (!list) return;
  const citizens = (game.state && game.state.citizens) || [];
  const count = el("rosterCount");
  if (count) count.textContent = String(citizens.length);

  /* Die Zeilen hängen an den Kennungen: nur wenn jemand kommt oder geht, wird
     die Liste neu gebaut. Alles andere ist Text in vorhandenen Tasten. */
  const ids = citizens.map((citizen) => citizen.id).join(",");
  if (list.dataset.ids !== ids) {
    list.textContent = "";
    for (const citizen of citizens) {
      const item = document.createElement("li");
      const button = document.createElement("button");
      button.className = "event";
      button.dataset.person = String(citizen.id);
      button.addEventListener("click", () => pick(citizen.id));
      item.appendChild(button);
      list.appendChild(item);
    }
    list.dataset.ids = ids;
  }

  const selected = Number((game.state && game.state.selected) || 0);
  for (const button of list.querySelectorAll("button[data-person]")) {
    const id = Number(button.dataset.person);
    const citizen = citizens.find((entry) => entry.id === id);
    if (!citizen) continue;
    const text = `Person ${id} · ${lineOf(citizen)}`;
    if (button.textContent !== text) button.textContent = text;
    button.setAttribute("aria-pressed", id === selected ? "true" : "false");
  }
}

export function mountRoster({ refresh, say }) {
  context = { refresh, say };
  renderRoster();
}

/* Auf der Weltkarte steht die Politik im Vordergrund, nicht die einzelne Person. */
export function setRosterVisible(mode) {
  const block = el("rosterBlock");
  if (block) block.hidden = mode === "map";
}
