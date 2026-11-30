/* Arbeit am Ort: Personen einer Sammelstätte zuweisen.
   Die Seite wählt nur die nächste Person ohne Arbeitsplatz und schickt `work`;
   Ertrag, Buchung und Ablehnung entscheidet der Kern. */
import { game, el } from "./state.js";

const ae = (milli) => (milli / 1000).toLocaleString("de-DE", {
  minimumFractionDigits: 1, maximumFractionDigits: 1,
});

const REFUSAL = {
  [-1]: "Diese Zuweisung passt nicht.",
  [-6]: "Es fehlt Material im Lager.",
  [-8]: "Diesen Ort gibt es nicht.",
  [-17]: "Diese Person gibt es nicht.",
  [-18]: "Dort wird nichts gewonnen; das ist kein Arbeitsplatz.",
  [-19]: "Dieses Rezept kennt das Spiel nicht.",
  [-20]: "Für dieses Rezept fehlt die passende Stätte.",
  [-21]: "Ohne Werkzeug im Lager geht das nicht.",
  [-29]: "Dieses Verfahren ist noch nicht erkannt.",
};

/* Was der Kern über ein Rezept sagt: frei oder gesperrt, mit Können. */
function recipeState(recipeId) {
  return ((game.state && game.state.recipes) || []).find((item) => item.id === recipeId) || null;
}

function freeCitizen() {
  return (game.state && (game.state.citizens || []).find((citizen) => !citizen.workplace)) || null;
}

/* Wen der Griff trifft: die im Kern ausgewaehlte Person zuerst, sonst die erste
   ohne Arbeitsplatz. Ohne diesen Weg bliebe eine besetzte Person fuer immer an
   ihrem Rezept — der Kern kann sie laengst umsetzen (`craft <person> <rezept>`). */
function targetCitizen() {
  const selected = Number((game.state && game.state.selected) || 0);
  const citizen = ((game.state && game.state.citizens) || [])
    .find((entry) => entry.id === selected);
  return citizen || freeCitizen();
}

function workersAt(siteId) {
  return ((game.state && game.state.citizens) || []).filter((citizen) => citizen.workplace === siteId).length;
}

function recipeWorkers(recipeId) {
  return ((game.state && game.state.citizens) || []).filter((citizen) => citizen.recipe === recipeId).length;
}

export function renderWork() {
  const bar = el("arbeitBar");
  if (!bar) return;
  const citizens = (game.state && game.state.citizens) || [];
  const assigned = citizens.filter((citizen) => citizen.workplace).length;
  const free = targetCitizen();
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
  /* Rezepte: Stätte plus Werkzeug ergibt das Ergebnis statt der Rohstoffladung. */
  const recipeBar = el("recipeBar");
  if (recipeBar) {
    for (const button of recipeBar.querySelectorAll("button[data-recipe]")) {
      const recipe = (game.meta.recipes || []).find((item) => item.id === Number(button.dataset.recipe));
      if (!recipe) continue;
      const count = recipeWorkers(recipe.id);
      const info = recipeState(recipe.id);
      /* Gesperrt heißt: die Erkenntnis fehlt. Der Knopf sagt das selbst. */
      const locked = Boolean(info && info.unlocked === 0);
      button.textContent = locked
        ? `${recipe.display} · gesperrt`
        : (count ? `${recipe.display} · ${count}` : recipe.display);
      button.disabled = locked || !free;
      button.title = locked
        ? `Erst die Erkenntnis ${recipe.requiresDisplay || "des Verfahrens"} macht das herstellbar`
        : `${recipe.siteDisplay} · ${recipe.toolDisplay} → ${recipe.outputDisplay}`
          + (info ? ` · Fähigkeit ${info.ability}` : "");
    }
    const note = recipeBar.querySelector(".note");
    if (note) {
      const made = (game.meta.recipes || [])
        .filter((recipe) => recipeWorkers(recipe.id) > 0)
        .map((recipe) => {
          const info = recipeState(recipe.id);
          const ability = info ? `, Fähigkeit ${info.ability}` : "";
          return `${recipe.outputDisplay}: ${ae((game.state.store || {})[recipe.outputKey] || 0)} im Lager (${recipe.display}${ability})`;
        });
      note.textContent = [
        "Arbeit mit Werkzeug:",
        ...(made.length ? made : ["noch kein Rezept zugewiesen"]),
      ].join(" ");
    }
  }
  /* Herstellen am Lagerplatz: Material aus dem Lager ergibt ein Werkzeug,
     ohne dass ein Werkzeug dafuer noetig waere. Der Kern bucht, die Seite liest. */
  const craftBar = el("craftBar");
  if (craftBar) {
    const store = (game.state && game.state.store) || {};
    for (const button of craftBar.querySelectorAll("button[data-craft]")) {
      const recipe = (game.meta.craftRecipes || [])
        .find((item) => item.id === Number(button.dataset.craft));
      if (!recipe) continue;
      const info = recipeState(recipe.id);
      const locked = Boolean(info && info.unlocked === 0);
      const missing = recipe.inputs
        .filter((part) => (store[part.key] || 0) < part.amount);
      const count = recipeWorkers(recipe.id);
      button.textContent = locked
        ? `${recipe.display} · gesperrt`
        : (count ? `${recipe.display} · ${count}` : recipe.display);
      button.disabled = locked || !free || missing.length > 0;
      const cost = recipe.inputs
        .map((part) => `${part.amount} ${part.display}`).join(", ");
      button.title = locked
        ? `Erst die Erkenntnis ${recipe.requiresDisplay || "des Verfahrens"} macht das herstellbar`
        : (missing.length
          ? `Es fehlt: ${missing.map((part) => `${part.amount - (store[part.key] || 0)} ${part.display}`).join(", ")}`
          : `${cost} → ${recipe.outputDisplay}`)
          + ` · ${recipe.siteDisplay} · ${recipe.ticks} Takte`;
    }
    const note = craftBar.querySelector(".note");
    if (note) {
      /* Gebaute Werkzeuge stehen als ganze Stuecke im Lager, nicht in Milli. */
      const held = (game.meta.craftRecipes || [])
        .map((recipe) => [recipe.outputDisplay, store[recipe.outputKey] || 0])
        .filter((entry) => entry[1] > 0)
        .map((entry) => `${entry[0]} ${entry[1]}`);
      note.textContent = [
        "Herstellen am Lagerplatz:",
        held.length ? `im Lager ${held.join(", ")}` : "noch kein Werkzeug gebaut",
      ].join(" ");
    }
  }
}

async function assign(siteId, { refresh, say }) {
  if (!game.state || game.state.status !== "playing") return false;
  const person = targetCitizen();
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

async function craftRecipe(recipe, { refresh, say }) {
  if (!game.state || game.state.status !== "playing") return false;
  const person = targetCitizen();
  if (!person) {
    say("Alle Personen haben eine Arbeit.", "warn");
    return false;
  }
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  game.commands.push(`craft ${person.id} ${recipe.id}`);
  const ok = await refresh();
  const answer = ((game.state && game.state.events) || []).slice(-1)[0];
  if (!ok || !answer || answer.status !== 0) {
    game.commands.pop();
    await refresh();
    const reason = REFUSAL[answer && answer.status] || "Das Rezept wurde abgelehnt.";
    if (answer && answer.status === -29) {
      say(`Erst die Erkenntnis ${recipe.requiresDisplay || "des Verfahrens"} schaltet ${recipe.display} frei.`, "warn");
    } else {
      say(answer && answer.status === -21 ? `Ohne ${recipe.toolDisplay} im Lager geht das nicht.` : reason, "bad");
    }
    return false;
  }
  say(`Person ${person.id} arbeitet nach Rezept: ${recipe.display}.`, "good");
  return true;
}

/* Werkzeug herstellen: dieselbe Zuweisung wie ein Rezept, nur mit Ansage. */
async function buildTool(recipe, { refresh, say }) {
  if (!game.state || game.state.status !== "playing") return false;
  const person = targetCitizen();
  if (!person) {
    say("Alle Personen haben eine Arbeit.", "warn");
    return false;
  }
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  game.commands.push(`craft ${person.id} ${recipe.id}`);
  const ok = await refresh();
  const answer = ((game.state && game.state.events) || []).slice(-1)[0];
  if (!ok || !answer || answer.status !== 0) {
    game.commands.pop();
    await refresh();
    if (answer && answer.status === -29) {
      say(`Erst die Erkenntnis ${recipe.requiresDisplay || "des Verfahrens"} schaltet ${recipe.display} frei.`, "warn");
    } else {
      say(REFUSAL[answer && answer.status] || "Das Herstellen wurde abgelehnt.", "bad");
    }
    return false;
  }
  say(`Person ${person.id} stellt her: ${recipe.outputDisplay}.`, "good");
  return true;
}

export function mountWork({ refresh, say }) {
  const bar = el("arbeitBar");
  if (!bar) return;
  bar.textContent = "";
  const note = document.createElement("span");
  note.className = "note";
  bar.appendChild(note);

  /* Nur Stätten mit Tagesertrag im Kern sind Sammelplätze. Erz und Kohle
     liefert der Kern nur über das Rezept — dort steht die Taste. */
  for (const site of ((game.meta && game.meta.workSites) || []).filter((entry) => entry.yields)) {
    const button = document.createElement("button");
    button.dataset.site = site.id;
    button.dataset.label = site.display;
    button.textContent = site.display;
    button.setAttribute("aria-label", `${site.display}: eine Person zuweisen`);
    button.addEventListener("click", () => assign(site.id, { refresh, say }));
    bar.appendChild(button);
  }

  const recipeBar = el("recipeBar");
  if (recipeBar) {
    recipeBar.textContent = "";
    const note = document.createElement("span");
    note.className = "note";
    recipeBar.appendChild(note);
    for (const recipe of (game.meta && game.meta.recipes) || []) {
      const button = document.createElement("button");
      button.dataset.recipe = recipe.id;
      button.textContent = recipe.display;
      button.setAttribute("aria-label", `${recipe.display}: Person nach Rezept arbeiten lassen`);
      button.addEventListener("click", () => craftRecipe(recipe, { refresh, say }));
      recipeBar.appendChild(button);
    }
  }

  const craftBar = el("craftBar");
  if (craftBar) {
    craftBar.textContent = "";
    const note = document.createElement("span");
    note.className = "note";
    craftBar.appendChild(note);
    for (const recipe of (game.meta && game.meta.craftRecipes) || []) {
      const button = document.createElement("button");
      button.dataset.craft = recipe.id;
      button.textContent = recipe.display;
      button.setAttribute("aria-label", `${recipe.display}: am Lagerplatz herstellen`);
      button.addEventListener("click", () => buildTool(recipe, { refresh, say }));
      craftBar.appendChild(button);
    }
  }
  renderWork();
}

export function setWorkVisible(mode) {
  const bar = el("arbeitBar");
  if (bar) bar.hidden = mode === "map";
  const recipes = el("recipeBar");
  if (recipes) recipes.hidden = mode === "map";
  const craft = el("craftBar");
  if (craft) craft.hidden = mode === "map";
}
