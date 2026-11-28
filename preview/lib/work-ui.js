/* Arbeit am Ort: Personen einer Sammelstätte zuweisen.
   Die Seite wählt nur die nächste Person ohne Arbeitsplatz und schickt `work`;
   Ertrag, Buchung und Ablehnung entscheidet der Kern. */
import { game, el } from "./state.js";

const ae = (milli) => (milli / 1000).toLocaleString("de-DE", {
  minimumFractionDigits: 1, maximumFractionDigits: 1,
});

const REFUSAL = {
  [-1]: "Diese Zuweisung passt nicht.",
  [-8]: "Diesen Ort gibt es nicht.",
  [-17]: "Diese Person gibt es nicht.",
  [-18]: "Dort wird nichts gewonnen; das ist kein Arbeitsplatz.",
};

function freeCitizen() {
  return (game.state && (game.state.citizens || []).find((citizen) => !citizen.workplace)) || null;
}

function workersAt(siteId) {
  return ((game.state && game.state.citizens) || []).filter((citizen) => citizen.workplace === siteId).length;
}

export function renderWork() {
  const bar = el("arbeitBar");
  if (!bar) return;
  const citizens = (game.state && game.state.citizens) || [];
  const assigned = citizens.filter((citizen) => citizen.workplace).length;
  const free = freeCitizen();
  for (const button of bar.querySelectorAll("button")) {
    const siteId = Number(button.dataset.site);
    const count = workersAt(siteId);
    button.textContent = count ? `${button.dataset.label} · ${count}` : button.dataset.label;
    button.disabled = !free;
    button.title = count ? `${count} Personen arbeiten hier` : "Eine Person zuweisen";
  }
  const note = bar.querySelector(".note");
  if (note) {
    /* Der Ertrag steht im Lager des Kerns; die Leiste liest ihn nur ab. */
    const loads = (game.meta.workSites || [])
      .filter((site) => workersAt(site.id) > 0 && site.resource)
      .map((site) => `${site.display}: ${ae((game.state.store || {})[site.resource] || 0)} ${site.resourceDisplay} im Lager`);
    note.textContent = [
      `Arbeit am Ort: ${assigned} von ${citizens.length} zugewiesen`,
      ...loads,
    ].join(" · ");
  }
}

async function assign(siteId, { refresh, say }) {
  if (!game.state || game.state.status !== "playing") return false;
  const person = freeCitizen();
  if (!person) {
    say("Alle Personen haben eine Arbeit.", "warn");
    return false;
  }
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  game.commands.push(`work ${person.id} ${siteId}`);
  const ok = await refresh();
  const answer = ((game.state && game.state.events) || []).slice(-1)[0];
  if (!ok || !answer || answer.status !== 0) {
    game.commands.pop();
    await refresh();
    say(REFUSAL[answer && answer.status] || "Die Arbeit wurde abgelehnt.", "bad");
    return false;
  }
  const site = (game.meta.workSites || []).find((item) => item.id === siteId);
  say(`Person ${person.id} arbeitet jetzt bei ${site ? site.display : "der Stätte"}.`, "good");
  return true;
}

export function mountWork({ refresh, say }) {
  const bar = el("arbeitBar");
  if (!bar) return;
  bar.textContent = "";
  const note = document.createElement("span");
  note.className = "note";
  bar.appendChild(note);

  for (const site of (game.meta && game.meta.workSites) || []) {
    const button = document.createElement("button");
    button.dataset.site = site.id;
    button.dataset.label = site.display;
    button.textContent = site.display;
    button.setAttribute("aria-label", `${site.display}: eine Person zuweisen`);
    button.addEventListener("click", () => assign(site.id, { refresh, say }));
    bar.appendChild(button);
  }
  renderWork();
}

export function setWorkVisible(mode) {
  const bar = el("arbeitBar");
  if (bar) bar.hidden = mode === "map";
}
