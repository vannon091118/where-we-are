/* Bürger auf der Karte: Posten aus der Kernhandlung, Weg aus der Wegsuche.
   Bewegen, Drehen und der Gehzyklus gehören hierher, nicht in die Szene. */
import { game, TILE, SPEED } from "./state.js";
import { findPath, nearestOpen } from "./pathing.js";

/* ---------- Bürger: Weg aus der Karte, Handlung aus dem Kern ---------- */
export function spotsAround(entry, limit = 10) {
  const free = [];
  for (let r = 1; r <= 4 && free.length < limit; r++) {
    for (let dy = -r; dy <= r; dy++) {
      for (let dx = -r; dx <= r; dx++) {
        if (Math.max(Math.abs(dx), Math.abs(dy)) !== r) continue;
        const x = entry.col + dx;
        const y = entry.row + dy;
        if (x < 0 || y < 0 || x >= game.world.cols || y >= game.world.rows) continue;
        if (game.world.blocked[y][x]) continue;
        if (free.some((cell) => cell.x === x && cell.y === y)) continue;
        free.push({ x, y, d: dx * dx + dy * dy });
      }
    }
  }
  return free.sort((a, b) => a.d - b.d);
}

export function targetCell(citizen, index) {
  const world = game.world;
  const fire = world.sites.find((entry) => entry.site.type === "firepit");
  const store = world.sites.find((entry) => entry.site.type === "store_tent");
  const bush = world.sites.find((entry) => entry.site.type === "bush");
  const field = world.sites.find((entry) => entry.site.type === "field");
  const atFire = citizen.action === 1 || citizen.action === 2 || citizen.action === 3 || citizen.action === 4;
  /* Arbeit führt dorthin, wo es etwas zu holen gibt; Bedürfnisse zum Feuer. */
  const berries = (game.state?.bush?.[game.meta.foodResource] || 0) > 0;
  const work = (berries && bush) || field || fire;
  /* Ein zugewiesener Arbeitsplatz führt die Person dorthin, sonst der Ort der
     Handlung. Die Zuweisung steht im Kern, nicht in der Anzeige. */
  const own = citizen.workplace
    ? world.sites.find((entry) => entry.site.id === citizen.workplace) || null
    : null;
  const base = atFire ? (fire || store) : citizen.action === 0 ? (own || work) : store;
  if (!base) return { x: 1, y: 1 };
  /* 48 Personen teilen sich die Posten: mehr Plätze, damit niemand aufeinander steht. */
  const spots = spotsAround(base, 24);
  if (!spots.length) return { x: base.col, y: base.row + 2 };
  return spots[index % spots.length];
}

export function syncActors(state) {
  const seen = new Set();
  (state.citizens || []).forEach((citizen, index) => {
    seen.add(citizen.id);
    let actor = game.actors.get(citizen.id);
    const home = nearestOpen(game.world.blocked, ...Object.values(targetCell({ action: 0 }, index)));
    if (!actor) {
      actor = {
        id: citizen.id, index, x: (home.x + 0.5) * TILE, y: (home.y + 0.5) * TILE,
        path: [], moving: false, carryUntil: 0, action: 0, goal: null,
        face: "down", anim: 0, carrying: false, carryAt: 0, stepIndex: 0, holdGoal: 0,
      };
      game.actors.set(citizen.id, actor);
    }
    actor.action = citizen.action;
    actor.hunger = citizen.hunger;
    actor.rest = citizen.rest;
    if (performance.now() < (actor.holdGoal || 0)) return;
    const goal = targetCell(citizen, index);
    const goalKey = `${goal.x}:${goal.y}`;
    if (goalKey !== actor.goal) {
      actor.goal = goalKey;
      const from = { x: Math.floor(actor.x / TILE), y: Math.floor(actor.y / TILE) };
      actor.path = findPath(game.world.blocked, from, goal);
      if (actor.path.length && actor.path[0].x === from.x && actor.path[0].y === from.y) actor.path.shift();
    }
  });
  for (const id of [...game.actors.keys()]) if (!seen.has(id)) game.actors.delete(id);
}

export function stepActors(dt) {
  for (const actor of game.actors.values()) {
    const next = actor.path[0];
    if (!next) { actor.moving = false; continue; }
    const tx = (next.x + 0.5) * TILE;
    const ty = (next.y + 0.5) * TILE;
    const dx = tx - actor.x;
    const dy = ty - actor.y;
    const distance = Math.hypot(dx, dy);
    if (distance < 2) {
      actor.path.shift();
      actor.stepIndex += 1;
      if (actor.carryAt && actor.stepIndex >= actor.carryAt) actor.carrying = true;
      actor.moving = actor.path.length > 0;
      if (!actor.moving) { actor.carrying = false; actor.carryAt = 0; actor.stepIndex = 0; }
      continue;
    }
    const step = Math.min(distance, SPEED * dt);
    const ux = dx / distance;
    const uy = dy / distance;
    actor.x += ux * step;
    actor.y += uy * step;
    /* Blick in Laufrichtung: die stärkere Achse gewinnt, Diagonalen fallen auf sie. */
    actor.face = Math.abs(ux) > Math.abs(uy) ? (ux > 0 ? "right" : "left") : (uy > 0 ? "down" : "up");
    actor.anim += dt * 1000;
    actor.moving = true;
  }
}
