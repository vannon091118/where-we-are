/* Bauleiste und Platzieren: Auswahl, Rasterfeld, Befehl an den Kern.
   Die Seite entscheidet nichts über Belegung oder Vorrat; sie schickt den
   Befehl `build` und zeigt, was der Kern antwortet. */
import { game, el, TILE, VIEW } from "./state.js";
import { placementProblem } from "./rooms.js";

const REFUSAL = {
  [-1]: "Diese Platzierung passt nicht.",
  [-6]: "Im Lager fehlt Material für diesen Raum.",
  [-14]: "Diesen Raum gibt es schon.",
  [-15]: "Das Feld ist belegt oder liegt außerhalb der Region.",
  [-16]: "Mehr Räume trägt die Siedlung nicht.",
  [-8]: "Ohne Lager lässt sich nicht bauen.",
};

const label = (rule) => Object.entries(rule.placementCost || {})
  .map(([resource, amount]) => `${amount} ${(game.meta.display && game.meta.display[resource]) || resource}`)
  .join(" · ");

function mark() {
  const bar = el("bauBar");
  if (!bar) return;
  for (const button of bar.children) {
    const chosen = game.build.type && button.dataset.room === game.build.type.id;
    button.setAttribute("aria-pressed", chosen ? "true" : "false");
  }
}

function choose(rule, say) {
  if (game.mode === "map") return;
  game.build.type = game.build.type === rule ? null : rule;
  game.build.span = game.build.type ? rule.span : null;
  game.build.hover = null;
  mark();
  if (!game.build.type) {
    say("Bauart abgelegt.", "good");
    el("hint").hidden = true;
    return;
  }
  say(`${rule.display}: auf das Raster klicken, Esc legt die Bauart ab.`, "good");
  el("hint").hidden = false;
  el("hint").textContent = `${rule.display} · ${label(rule)} · Klick setzt den Raum`;
}

function hoverAt(event) {
  const canvas = el("world");
  const rect = canvas.getBoundingClientRect();
  const viewX = ((event.clientX - rect.left) / rect.width) * VIEW.w;
  const viewY = ((event.clientY - rect.top) / rect.height) * VIEW.h;
  return {
    col: Math.floor((viewX + game.camera.x) / TILE),
    row: Math.floor((viewY + game.camera.y) / TILE),
  };
}

/* Platzieren: Vorprüfung für die Anzeige, Befehl für den Kern, Antwort für den
   Menschen. Ein abgelehnter Befehl wird zurückgenommen, damit der Speicherstrom
   nur enthält, was wirklich geschehen ist. */
export async function placeBuild({ refresh, say }) {
  const build = game.build;
  const hover = build.hover;
  if (!build.type || !hover || !game.state) return false;
  if (game.state.status !== "playing") return false;
  const problem = placementProblem(game.world, game.state.rooms || [],
    build.type.id, hover.col, hover.row, build.span);
  if (problem) {
    say(problem, "warn");
    return false;
  }
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  const rooms = game.state.rooms || [];
  const id = rooms.reduce((max, room) => Math.max(max, room.id), 0) + 1;
  game.commands.push(`build ${id} ${build.type.numericId} ${hover.col} ${hover.row}`);
  const ok = await refresh();
  const answer = (game.state.events || []).slice(-1)[0];
  if (!ok || !answer || answer.status !== 0) {
    game.commands.pop();
    await refresh();
    say(REFUSAL[answer && answer.status] || "Der Bau wurde abgelehnt.", "bad");
    return false;
  }
  say(`${build.type.display} steht. ${label(build.type)} verbaut.`, "good");
  el("hint").textContent = `${build.type.display} · ${label(build.type)} · Klick setzt den Raum`;
  return true;
}

export function mountBuild({ refresh, say }) {
  const bar = el("bauBar");
  if (!bar) return;
  bar.textContent = "";
  for (const rule of (game.meta && game.meta.rooms) || []) {
    const button = document.createElement("button");
    button.dataset.room = rule.id;
    button.textContent = rule.display;
    button.title = `${rule.display}: ${rule.span[0]} × ${rule.span[1]} Felder, ${label(rule)}`;
    button.setAttribute("aria-pressed", "false");
    button.setAttribute("aria-label", `${rule.display} bauen`);
    button.addEventListener("click", () => choose(rule, say));
    bar.appendChild(button);
  }

  const canvas = el("world");
  canvas.addEventListener("pointermove", (event) => {
    if (game.mode !== "region" || !game.build.type) return;
    game.build.hover = hoverAt(event);
  });
  canvas.addEventListener("pointerleave", () => { game.build.hover = null; });

  window.addEventListener("keydown", (event) => {
    if (event.key === "Escape" && game.build.type) {
      game.build.type = null;
      game.build.span = null;
      game.build.hover = null;
      mark();
      el("hint").hidden = true;
      say("Bauart abgelegt.", "good");
    }
  });

  game.buildRefresh = refresh;
}

export function setBuildVisible(mode) {
  /* Die Bauliste gehört dem Griff „Bauen“: sie ist zu, bis er sie öffnet, und
     auf der Weltkarte immer zu. Der Griff zeigt genau diesen Zustand. */
  const bar = el("bauBar");
  const open = mode !== "map" && !!game.buildOpen;
  if (bar) bar.hidden = !open;
  const knob = el("bau");
  if (knob) knob.setAttribute("aria-pressed", String(open));
}
