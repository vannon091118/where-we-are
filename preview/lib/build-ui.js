/* Bauleiste und Platzieren: Auswahl, Rasterfeld, Befehl an den Kern.
   Die Seite entscheidet nichts über Belegung oder Vorrat; sie schickt den
   Befehl `build` und zeigt, was der Kern antwortet. */
import { game, el, TILE, VIEW } from "./state.js";
import { placementProblem } from "./rooms.js";
import { inspectRoom } from "./inspector.js";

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

/* Plan des Kerns: ein Zeichen je Feld, dazu Maße und Preis. Eine Abfrage beim
   Wählen und nach jedem Bau; dazwischen hält der Plan, was der Kern sagte. */
async function loadPlan(rule) {
  const build = game.build;
  build.plan = null;
  const response = await fetch("/api/plan", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ seed: game.seed, commands: game.commands, type: rule.numericId }),
  });
  const payload = await response.json();
  if (build.type !== rule || payload.error) return;
  build.plan = payload.plans;
}

function hintText(rule, problem) {
  return problem
    ? `${rule.display} · ${problem}`
    : `${rule.display} · ${label(rule)} · Klick setzt den Raum`;
}

function choose(rule, say) {
  if (game.mode === "map") return;
  game.build.type = game.build.type === rule ? null : rule;
  game.build.span = game.build.type ? rule.span : null;
  game.build.hover = null;
  mark();
  if (!game.build.type) {
    say("Bauart abgelegt.", "good");
    el("buildHint").hidden = true;
    return;
  }
  say(`${rule.display}: auf das Raster klicken, Esc legt die Bauart ab.`, "good");
  el("buildHint").hidden = false;
  el("buildHint").textContent = hintText(rule, null);
  loadPlan(rule).catch(() => { say("Der Bauplan des Kerns kam nicht an.", "warn"); });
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
  const problem = placementProblem(build, game.world, hover.col, hover.row);
  if (problem) {
    say(problem, "warn");
    el("buildHint").textContent = hintText(build.type, problem);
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
  /* Der Snapshot führt den Raum: der Inspektor zeigt ihn sofort. */
  const built = (game.state.rooms || []).find((room) => room.col === hover.col && room.row === hover.row);
  say(`${build.type.display} steht. ${label(build.type)} verbaut.`, "good");
  el("buildHint").textContent = hintText(build.type, null);
  if (built) {
    inspectRoom(built.id);
    if (game.centerOn) {
      game.follow = false;
      game.centerOn(built.col + built.w / 2 - 0.5, built.row + built.h / 2 - 0.5);
    }
  }
  await loadPlan(build.type).catch(() => {});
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
    const hover = hoverAt(event);
    const previous = game.build.hover;
    game.build.hover = hover;
    /* Nur bei neuem Feld neu texten, nicht bei jedem Pixel. */
    if (previous && previous.col === hover.col && previous.row === hover.row) return;
    const problem = placementProblem(game.build, game.world, hover.col, hover.row);
    el("buildHint").textContent = hintText(game.build.type, problem);
  });
  canvas.addEventListener("pointerleave", () => { game.build.hover = null; });

  window.addEventListener("keydown", (event) => {
    if (event.key === "Escape" && game.build.type) {
      game.build.type = null;
      game.build.span = null;
      game.build.hover = null;
      game.build.plan = null;
      mark();
      el("buildHint").hidden = true;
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
  /* Ohne Bauliste kein Platzierungshinweis: er gehört zur Auswahl. */
  if (!open && !game.build.type) { const hint = el("buildHint"); if (hint) hint.hidden = true; }
  const knob = el("bau");
  if (knob) knob.setAttribute("aria-pressed", String(open));
}
