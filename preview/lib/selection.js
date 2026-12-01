/* Auswahl einer Person: Klick und Tippen schicken denselben Command `select`.
   Die Kennung steht im Kernzustand; die Zeile zeigt nur, was dort steht, und
   rechnet nichts nach. */
import { game, el, ACTIONS, SITE_WORD } from "./state.js";

/* Griffweite um den Standort einer Figur in Weltpunkten. Kleiner als eine
   Kachel, damit der Klick auf die Staude weiterhin die Staude trifft. */
const PICK = 14;

export function actorAt(worldX, worldY) {
  let best = null;
  let nearest = PICK;
  for (const actor of game.actors.values()) {
    const distance = Math.hypot(actor.x - worldX, actor.y - 10 - worldY);
    if (distance <= nearest) {
      best = actor;
      nearest = distance;
    }
  }
  return best;
}

export function renderSelection() {
  const line = el("auswahl");
  if (!line) return;
  const state = game.state || {};
  const citizen = (state.citizens || []).find((entry) => entry.id === Number(state.selected || 0));
  if (!citizen || game.mode === "map") {
    line.hidden = true;
    line.textContent = "";
    return;
  }
  /* Auch Werkstätten sind Arbeitsplätze: die Schmiede steht nicht in workSites,
     weil dort nur Sammelstätten liegen. */
  const site = (game.meta.workSites || []).find((entry) => entry.id === citizen.workplace);
  const shop = site ? null
    : (citizen.workplace ? (state.sites || []).find((entry) => entry.id === citizen.workplace) : null);
  const shopName = shop ? (SITE_WORD[shop.type] || `Stätte ${shop.id}`) : "";
  const recipe = (game.meta.recipes || []).find((entry) => entry.id === citizen.recipe);
  const size = (value) => (value / 1000).toLocaleString("de-DE", {
    minimumFractionDigits: 1, maximumFractionDigits: 1,
  });
  line.hidden = false;
  line.textContent = [
    `Person ${citizen.id}`,
    site ? `arbeitet am ${site.display}` : shop ? `arbeitet in der ${shopName}` : "ohne Arbeitsplatz",
    recipe ? `nach Rezept ${recipe.display}` : null,
    `${citizen.cycles} Zyklen`,
    `Hunger ${size(citizen.hunger)}`,
    `Erholung ${size(citizen.rest)}`,
    ACTIONS[citizen.action] || "unterwegs",
  ].filter(Boolean).join(" · ");
}

async function send(id, { refresh, say }) {
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  game.commands.push(`select ${id}`);
  const ok = await refresh();
  const answer = ((game.state && game.state.events) || []).slice(-1)[0];
  if (!ok || !answer || answer.status !== 0) {
    game.commands.pop();
    await refresh();
    say("Die Person ließ sich nicht auswählen.", "warn");
    return false;
  }
  return true;
}

/* Dieselbe Auswahl für Figur und Bewohnerzeile: ein Griff wählt aus, ein
   zweiter auf dieselbe Person hebt auf. */
export async function selectCitizen(id, ctx) {
  if (!game.state || game.state.status !== "playing") return false;
  const current = Number(game.state.selected || 0);
  const next = id === current ? 0 : id;
  const ok = await send(next, ctx);
  if (ok && next) {
    game.follow = true;
    const citizen = (game.state.citizens || []).find((entry) => entry.id === next);
    ctx.say(`Person ${next} gewählt${citizen ? ` · ${ACTIONS[citizen.action] || "unterwegs"}` : ""}.`, "good");
  }
  return ok;
}

/* Der Boden bleibt den alten Klickwegen vorbehalten (Staude ernten, Bauen setzen). */
export async function selectAt(worldX, worldY, ctx) {
  if (!game.state || game.state.status !== "playing") return false;
  const actor = actorAt(worldX, worldY);
  if (!actor) return false;
  return selectCitizen(actor.id, ctx);
}
