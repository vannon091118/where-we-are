/* Darstellung der Welt: Atlas-Kacheln aus assets/atlas, Bürger aus dem Kern.
   Der Kern entscheidet Handlung und Zahlen; hier wird nur gezeichnet und gelaufen. */
import { game, el, TILE, VIEW, SITE_DRAWING, SPAN, SOLID, LAYOUT } from "./lib/state.js";
import { decode, frameOf, paint, draw, frameActors } from "./lib/scene.js";
import { generateLook, CELL } from "./lib/world-look.js";
import { findPath, nearestOpen } from "./lib/pathing.js";

window.game = game;

const ae = (milli) => (milli / 1000).toLocaleString("de-DE", { minimumFractionDigits: 1, maximumFractionDigits: 1 });

function say(text, tone) {
  const message = el("message");
  message.textContent = text;
  message.className = `message${tone ? " " + tone : ""}`;
  el("sr").textContent = text;
}

/* ---------- Welt aus Kernstand plus Seed ---------- */
function buildWorld(state) {
  const look = generateLook(game.seed, 32, 20);
  const blocked = look.blocked.map((row) => row.slice());
  const sites = [];

  const fits = (col, row, span) => {
    for (let y = 0; y < span[1]; y++) {
      for (let x = 0; x < span[0]; x++) {
        const gx = col + x;
        const gy = row + y;
        if (gx < 0 || gy < 0 || gx >= look.cols || gy >= look.rows) return false;
        if (blocked[gy][gx]) return false;
      }
    }
    return true;
  };

  const ordered = [...state.sites].sort((a, b) => {
    const rank = (site) => (SPAN[site.type] ? 0 : site.type === "firepit" ? 1 : site.type === "clear_ground" ? 2 : 3);
    return rank(a) - rank(b) || a.id - b.id;
  });

  for (const site of ordered) {
    const span = SPAN[site.type] || [1, 1];
    const wish = LAYOUT[site.type] || [0, 0];
    let placed = null;
    const preferred = { x: look.spot.x + wish[0], y: look.spot.y + wish[1] };
    if (fits(preferred.x, preferred.y, span)) placed = preferred;
    for (let r = 1; !placed && r < 14; r++) {
      for (let dy = -r; dy <= r && !placed; dy++) {
        for (let dx = -r; dx <= r; dx++) {
          if (Math.abs(dx) !== r && Math.abs(dy) !== r) continue;
          if (fits(preferred.x + dx, preferred.y + dy, span)) {
            placed = { x: preferred.x + dx, y: preferred.y + dy };
            break;
          }
        }
      }
    }
    if (!placed) continue;
    if (SOLID.has(site.type)) {
      for (let y = 0; y < span[1]; y++) for (let x = 0; x < span[0]; x++) blocked[placed.y + y][placed.x + x] = true;
    }
    sites.push({ site, col: placed.x, row: placed.y, span });
  }

  return { look, blocked, sites, cols: look.cols, rows: look.rows };
}

/* Einmal backen: Gelände, Streuung und Stätten ändern sich nur mit dem Stand. */
function bakeWorld() {
  const world = game.world;
  const canvas = document.createElement("canvas");
  canvas.width = world.cols * TILE;
  canvas.height = world.rows * TILE;
  const ctx = canvas.getContext("2d");
  ctx.imageSmoothingEnabled = false;

  for (let y = 0; y < world.rows; y++) {
    for (let x = 0; x < world.cols; x++) {
      paint(ctx, world.look.terrain[y][x], x * TILE, y * TILE, 0, TILE / CELL, false);
    }
  }
  const props = world.look.props.slice().sort((a, b) => a.row - b.row || a.col - b.col);
  for (const prop of props) paint(ctx, prop.id, prop.col * TILE, prop.row * TILE, 0);

  for (const entry of world.sites.slice().sort((a, b) => a.row - b.row || a.col - b.col)) {
    const id = entry.site.type === "bush"
      ? ((game.state.bush[game.meta.foodResource] || 0) > 0 ? "bush-berry" : "bush")
      : SITE_DRAWING[entry.site.type];
    if (entry.span[0] > 1 || entry.span[1] > 1) {
      const sprite = game.images.get(id);
      if (!sprite) continue;
      ctx.drawImage(frameOf(sprite, 0).canvas, entry.col * TILE, entry.row * TILE,
        entry.span[0] * TILE, entry.span[1] * TILE);
    } else {
      paint(ctx, id, entry.col * TILE, entry.row * TILE, 0);
    }
  }
  game.bake = canvas;
}

function siteAt(worldX, worldY) {
  if (!game.world) return null;
  const col = Math.floor(worldX / TILE);
  const row = Math.floor(worldY / TILE);
  for (const entry of game.world.sites) {
    if (col >= entry.col && col < entry.col + entry.span[0] && row >= entry.row && row < entry.row + entry.span[1]) {
      return entry;
    }
  }
  return null;
}

/* ---------- Bürger: Weg aus der Karte, Handlung aus dem Kern ---------- */
function spotsAround(entry, limit = 10) {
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

function targetCell(citizen, index) {
  const world = game.world;
  const fire = world.sites.find((entry) => entry.site.type === "firepit");
  const store = world.sites.find((entry) => entry.site.type === "store_tent");
  const atFire = citizen.action === 1 || citizen.action === 2 || citizen.action === 3 || citizen.action === 4;
  const base = atFire && fire ? fire : store;
  if (!base) return { x: 1, y: 1 };
  const spots = spotsAround(base, 12);
  if (!spots.length) return { x: base.col, y: base.row + 2 };
  return spots[index % spots.length];
}

function syncActors(state) {
  const seen = new Set();
  (state.citizens || []).forEach((citizen, index) => {
    seen.add(citizen.id);
    let actor = game.actors.get(citizen.id);
    const home = nearestOpen(game.world.blocked, ...Object.values(targetCell({ action: 0 }, index)));
    if (!actor) {
      actor = {
        id: citizen.id, index, x: (home.x + 0.5) * TILE, y: (home.y + 0.5) * TILE,
        path: [], moving: false, carryUntil: 0, action: 0, goal: null,
      };
      game.actors.set(citizen.id, actor);
    }
    actor.action = citizen.action;
    actor.hunger = citizen.hunger;
    actor.rest = citizen.rest;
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

function stepActors(dt) {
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
      actor.moving = actor.path.length > 0;
      continue;
    }
    const step = Math.min(distance, SPEED * dt);
    actor.x += (dx / distance) * step;
    actor.y += (dy / distance) * step;
    actor.moving = true;
  }
}

/* ---------- Austausch mit dem Server ---------- */
async function post(path, body) {
  const response = await fetch(path, { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) });
  const payload = await response.json();
  if (!response.ok || payload.error) throw new Error(payload.error || "Es geht gerade nicht weiter.");
  return payload;
}

function applyState(state, announce) {
  const previous = new Map([...game.actors.entries()].map(([id, actor]) => [id, actor.action]));
  const firstWorld = !game.world;
  game.state = state;
  const bushHasBerries = (state.bush[game.meta.foodResource] || 0) > 0;
  const worldKey = `${state.sites.length}:${bushHasBerries}`;
  if (firstWorld) {
    game.world = buildWorld(state);
    game.worldKey = worldKey;
    bakeWorld();
    centerCamera();
  } else if (worldKey !== game.worldKey) {
    game.worldKey = worldKey;
    bakeWorld();
  }
  syncActors(state);

  el("dayChip").textContent = `${state.day} / ${state.days}`;
  el("foodChip").textContent = ae(state.store[game.meta.foodResource] || 0);
  el("bushChip").textContent = ae(state.bush[game.meta.foodResource] || 0);
  el("hungerChip").textContent = state.hunger;
  const citizens = state.citizens || [];
  const hungry = citizens.filter((citizen) => citizen.hunger >= state.needs.eatAtHunger).length;
  el("hungryChip").textContent = hungry;
  el("hungryStat").className = `stat${hungry > 0 ? " alert" : ""}`;

  const dayChanged = game.lastDay !== 0 && state.day !== game.lastDay;
  game.lastDay = state.day;

  if (state.status !== "playing") {
    const over = el("over");
    over.hidden = false;
    over.innerHTML = state.status === "won"
      ? "<b>Zehn Tage sind geschafft.</b><span>Die Siedlung hat jeden Tag gegessen.</span>"
      : `<b>Der Vorrat war leer.</b><span>Am Tag ${state.day} war nichts mehr im Lager.</span>`;
    return;
  }
  el("over").hidden = true;

  const eating = citizens.filter((citizen) => citizen.action === 2).length;
  const startedEating = citizens.filter((citizen) => citizen.action === 2 && previous.get(citizen.id) !== 2).length;
  const blocked = citizens.filter((citizen) => citizen.action === 5).length;
  const store = state.store[game.meta.foodResource] || 0;
  const bush = state.bush[game.meta.foodResource] || 0;

  if (announce) { say(announce.text, announce.tone); game.holdUntil = Date.now() + 2600; }
  else if (Date.now() < game.holdUntil) { /* Meldung bleibt kurz stehen */ }
  else if (startedEating > 0) say("Hunger: es wird am Feuer gegessen.", "good");
  else if (blocked > 0) say("Im Lager ist nichts. Sie bleiben hungrig und arbeiten langsamer.", "bad");
  else if (eating > 0) say("Am Feuer wird gegessen.", "good");
  else if (dayChanged && store > 0) say("Die Siedlung hat gegessen. Ein neuer Tag beginnt.", "good");
  else if (store >= game.meta.foodPerDayMilli) say("Das Lager reicht für den nächsten Tag.", "good");
  else if (bush > 0) say("Trag Beeren von der Staude ins Lager, bevor der Tag endet.", "warn");
  else say("Im Lager liegt nichts. Ein neuer Tag ohne Essen wäre das Ende.", "bad");

  el("hint").hidden = bush <= 0;
  el("hint").textContent = bush > 0 ? "Auf die Staude tippen: Beeren ins Lager tragen" : "";
}

async function refresh(announce) {
  if (game.busy) return false;
  game.busy = true;
  try {
    const state = await post("/api/game", { seed: game.seed, commands: game.commands });
    applyState(state, announce);
    return true;
  } catch (error) {
    say(error.message, "bad");
    return false;
  } finally {
    game.busy = false;
  }
}

async function tick() {
  if (game.paused || game.busy || !game.state || game.state.status !== "playing") return;
  game.commands.push("tick 3");
  await refresh();
}

/* ---------- Handlungen ---------- */
function centerCamera() {
  const world = game.world;
  /* Auf Lager, Feuer und Staude schauen: die drei sind bedienbar. */
  const focus = world.sites.filter((entry) =>
    entry.site.type === "store_tent" || entry.site.type === "firepit" || entry.site.type === "bush");
  const spots = focus.length ? focus : world.sites;
  const box = spots.reduce((acc, entry) => {
    acc.minX = Math.min(acc.minX, entry.col);
    acc.maxX = Math.max(acc.maxX, entry.col + entry.span[0]);
    acc.minY = Math.min(acc.minY, entry.row);
    acc.maxY = Math.max(acc.maxY, entry.row + entry.span[1]);
    return acc;
  }, { minX: Infinity, maxX: -Infinity, minY: Infinity, maxY: -Infinity });
  const cx = ((box.minX + box.maxX) / 2) * TILE;
  const cy = ((box.minY + box.maxY) / 2) * TILE;
  game.camera.x = Math.max(0, Math.min(world.cols * TILE - VIEW.w, cx - VIEW.w / 2));
  game.camera.y = Math.max(0, Math.min(world.rows * TILE - VIEW.h, cy - VIEW.h / 2));
}

async function harvest() {
  if (!game.state || game.state.status !== "playing") return;
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  let fresh;
  try {
    fresh = await post("/api/game", { seed: game.seed, commands: game.commands });
  } catch (error) { say(error.message, "bad"); return; }
  const bushSite = fresh.sites.find((site) => site.type === "bush");
  const storeSite = fresh.sites.find((site) => site.type === "store_tent");
  const available = fresh.bush[game.meta.foodResource] || 0;
  if (available <= 0) { say("An der Staude hängt gerade nichts.", "warn"); return; }
  game.commands.push(`transfer ${bushSite.id} ${storeSite.id} ${game.meta.foodId} ${available}`);
  const carrier = [...game.actors.values()][0];
  if (carrier) carrier.carryUntil = performance.now() + 1600;
  /* Buchen, sobald die Leitung frei ist: ein laufender Tick darf den Transfer
     nicht als Fehler erscheinen lassen. */
  let booked = false;
  for (let attempt = 0; attempt < 25 && !booked; attempt++) {
    if (game.busy) { await new Promise((resolve) => setTimeout(resolve, 30)); continue; }
    booked = await refresh({ text: `${ae(available)} Beeren ins Lager getragen.`, tone: "good" });
    break;
  }
  if (!booked) {
    game.commands.pop();
    await refresh();
    say("Die Ernte war nicht mehr da. Bitte noch einmal.", "warn");
  }
}

el("world").addEventListener("click", (event) => {
  if (!game.state) return;
  const rect = el("world").getBoundingClientRect();
  const viewX = ((event.clientX - rect.left) / rect.width) * VIEW.w;
  const viewY = ((event.clientY - rect.top) / rect.height) * VIEW.h;
  const entry = siteAt(viewX + game.camera.x, viewY + game.camera.y);
  if (entry && entry.site.type === "bush") harvest();
});

el("pause").addEventListener("click", () => {
  game.paused = !game.paused;
  el("pause").textContent = game.paused ? "▶" : "❚❚";
  el("pause").setAttribute("aria-label", game.paused ? "Zeit weiterlaufen lassen" : "Zeit anhalten");
  say(game.paused ? "Die Zeit steht." : "Die Zeit läuft.", game.paused ? "warn" : "good");
});

el("restart").addEventListener("click", () => {
  game.commands = [];
  game.lastDay = 0;
  game.actors.clear();
  game.world = null;
  refresh({ text: "Ein neuer Anfang.", tone: "good" });
});

async function loadCheckLine() {
  try {
    const payload = await post("/api/edge", { seed: game.seed });
    const passed = payload.checks.filter((check) => check.ok).length;
    el("checkline").textContent = `Prüfung: ${passed} von ${payload.checks.length} bestanden.`;
  } catch (error) {
    el("checkline").textContent = "Die Prüfung konnte nicht laufen.";
  }
}

async function boot() {
  const [meta, atlas, assets] = await Promise.all([
    (await fetch("/api/meta")).json(),
    (await fetch("/api/atlas")).json(),
    (await fetch("/api/assets")).json(),
  ]);
  game.meta = meta;
  game.atlas = atlas;
  for (const drawing of assets.drawings) game.images.set(drawing.id, decode(drawing, assets.palette));
  for (const drawing of atlas.drawings) game.images.set(drawing.id, decode(drawing, atlas.palette));
  await refresh();
  loadCheckLine();
}

game.harvest = harvest;
game.draw = draw;  /* Prüfhaken für den Durchklick */
game.siteAt = siteAt;

let last = performance.now();
function loop(now) {
  const dt = Math.min(0.1, (now - last) / 1000);
  last = now;
  stepActors(dt);
  frameActors();
  draw();
  requestAnimationFrame(loop);
}

boot().then(() => {
  requestAnimationFrame(loop);
  setInterval(tick, 420);
});
