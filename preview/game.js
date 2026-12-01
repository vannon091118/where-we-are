/* Darstellung der Welt: Atlas-Kacheln aus assets/atlas, Bürger aus dem Kern.
   Der Kern entscheidet Handlung und Zahlen; hier wird nur gezeichnet und gelaufen. */
import { game, el, TILE, VIEW, SITE_DRAWING, SPAN, SOLID } from "./lib/state.js";
import { decode, frameOf, paint, draw, frameActors } from "./lib/scene.js";
import { buildWorld, bakeWorld, WORLD_COLS, WORLD_ROWS } from "./lib/terrain.js";
import { findPath, nearestOpen } from "./lib/pathing.js";
import { figureSet } from "./lib/figures.js";
import { syncActors, stepActors } from "./lib/actors.js";
import { setZoom, zoomBy, clampCamera, centerOn, HOME_ZOOM, announce as announceView } from "./lib/view.js";
import { regionAt, regionName, terrainName, controlName, frameMap, centerOnHome,
  describeRegion, mapBounds, regions, historyLine } from "./lib/world-map.js";
import { roomSignature } from "./lib/rooms.js";
import { mountBuild, placeBuild, raiseSite, setBuildVisible } from "./lib/build-ui.js";
import { mountWork, renderWork, setWorkVisible } from "./lib/work-ui.js";
import { mountPeace, updateThreatButtons } from "./lib/peace-ui.js";
import { claimHint } from "./lib/claim-ui.js";
import { mountShot, renderShot, setShotVisible, shotInfo } from "./lib/shot-ui.js";
import { mountMigration, renderMigration, setMigrationVisible } from "./lib/migration-ui.js";
import { nextGoal } from "./lib/status-bar.js";
import { renderOverlay, threatLine } from "./lib/pressure-ui.js";
import { renderSelection, selectAt } from "./lib/selection.js";
import { mountRoster, renderRoster, setRosterVisible } from "./lib/roster.js";
import { mountControls, setWorkOpen } from "./lib/controls.js";
import { mountInspector, renderInspector, renderSituation, inspectSite, inspectRoom, roomAt, clearInspect } from "./lib/inspector.js";
import { SAVE_KEY, loadCommands, saveCommands, compactCommands } from "./lib/commands.js";
import { mountSaves } from "./lib/save-ui.js";
import { syncClockButton } from "./lib/panel-clock.js";
import { mountDayReport, trackDay } from "./lib/day-report.js";
import { positionRaidCard, hitRaid, raidInfo } from "./lib/raid-ui.js";

window.game = game; game.say = say;

const ae = (milli) => (milli / 1000).toLocaleString("de-DE", { minimumFractionDigits: 1, maximumFractionDigits: 1 });

/* Das Speichern ist der Befehlsstrom: gleicher Seed, gleiche Befehle, gleiche
   Welt. Die Pflege liegt in lib/commands.js, damit game.js nicht weiter wächst. */

function say(text, tone) {
  const message = el("message");
  message.textContent = text;
  message.className = `message${tone ? " " + tone : ""}`;
  el("sr").textContent = text;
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
  /* Die Stättenart gehört in den Schlüssel: aus freiem Boden wird die
     Schmiede, ohne dass die Zahl der Stätten sich ändert. */
  const siteSignature = (state.sites || []).map((site) => `${site.id}:${site.type}`).join(",");
  const worldKey = `${siteSignature}:${bushHasBerries}:${roomSignature(state.rooms || [])}`;
  if (firstWorld) {
    game.world = buildWorld(state);
    game.worldKey = worldKey;
    bakeWorld();
    centerCamera();
  } else if (worldKey !== game.worldKey) {
    game.worldKey = worldKey;
    /* Stättenart, Räume und Staude ändern die Karte: die Welt wird neu aus dem
       Snapshot gebaut, nicht nur neu gebacken. Sonst bliebe freier Boden
       stehen, obwohl der Kern dort längst eine Schmiede führt. */
    game.world = buildWorld(state);
    bakeWorld();
  }
  syncActors(state);
  /* Der Anschluss-Knopf hängt an Zug und Lager, nicht am Modus: er soll auch
     erscheinen, während die Siedlung ihren Tag läuft. */
  updateThreatButtons();
  if (game.mode === "map") {
    const selected = game.selectedRegion
      ? regions().find((entry) => entry.id === game.selectedRegion.id) || null
      : null;
    game.selectedRegion = selected;
    updateWorldPanel();
  }

  /* Sandbox: der Tag zählt offen weiter, es gibt kein Zieltag-Paar. */
  el("dayChip").textContent = state.day;
  el("foodChip").textContent = ae(state.store[game.meta.foodResource] || 0);
  /* Statusleiste: Vorgeschichte, Tagbogen und das nächste Ziel in einem Bild. */
  const year = (state.world && state.world.year) || 0;
  el("brandLine").textContent = `${year} Jahre Vorgeschichte · Tag ${state.day}`;
  const ticksPerDay = game.meta.ticksPerDay || 144;
  const intoDay = (state.tick || 0) % ticksPerDay;
  el("dayBar").style.width = `${Math.round((intoDay / ticksPerDay) * 100)}%`;
  const citizens = state.citizens || [];
  const working = citizens.filter((citizen) => citizen.workplace).length;
  const goal = nextGoal({ state, meta: game.meta, working, citizens });
  el("goal").textContent = goal.text;
  el("goal").className = `goal${goal.tone ? " " + goal.tone : ""}`;
  el("goalWrap").className = `goalWrap${goal.tone ? " " + goal.tone : ""}`;
  /* Der Knopf gehoert zum Zug: er zeigt auf die Karte, wo er steht. */
  el("threatMap").hidden = !goal.threat;
  const hungry = citizens.filter((citizen) => citizen.hunger >= state.needs.eatAtHunger).length;
  el("hungryChip").textContent = hungry;
  el("hungryStat").className = `metric${hungry > 0 ? " alert" : ""}`;
  renderSituation();
  renderInspector();

  const dayChanged = game.lastDay !== 0 && state.day !== game.lastDay;
  game.lastDay = state.day;

  /* Nur die Eroberung beendet das Spiel; alles andere bleibt Zustand. */
  renderOverlay(state);

  const eating = citizens.filter((citizen) => citizen.action === 2).length;
  const startedEating = citizens.filter((citizen) => citizen.action === 2 && previous.get(citizen.id) !== 2).length;
  const blocked = citizens.filter((citizen) => citizen.action === 5).length;
  const store = state.store[game.meta.foodResource] || 0;
  const bush = state.bush[game.meta.foodResource] || 0;

  /* Tageswechsel als Ereignis: der Bericht liest zwei Kern-Snapshots und
     schickt keinen Befehl. Er ändert weder Zustand noch Hash. */
  const dayReport = trackDay(state);

  if (announce) { say(announce.text, announce.tone); game.holdUntil = Date.now() + 2600; }
  else if (dayReport && dayReport.balance) {
    say(`${dayReport.text} ${dayReport.balance}. ${dayReport.balanceVerdict}`,
      dayReport.balanceTone);
    game.holdUntil = Date.now() + 3200;
  }
  else if (dayReport) { say(`${dayReport.text} ${dayReport.verdict}`, dayReport.tone); game.holdUntil = Date.now() + 2600; }
  else if (Date.now() < game.holdUntil) { /* Meldung bleibt kurz stehen */ }
  else if (startedEating > 0) say("Hunger: es wird am Feuer gegessen.", "good");
  else if (blocked > 0) say("Im Lager ist nichts. Sie bleiben hungrig und arbeiten langsamer.", "bad");
  else if (eating > 0) say("Am Feuer wird gegessen.", "good");
  else if (dayChanged && store > 0) say("Die Siedlung hat gegessen. Ein neuer Tag beginnt.", "good");
  else if (store >= game.meta.foodPerDayMilli) say("Das Lager reicht für den nächsten Tag.", "good");
  else if (bush > 0) say("Trag Beeren von der Staude ins Lager, bevor der Tag endet.", "warn");
  else say("Im Lager liegt nichts. Ein neuer Tag ohne Essen wäre das Ende.", "bad");

  /* Der Erntehinweis gehört zur Region; auf der Karte steht er im Weg. */
  const showHint = bush > 0 && game.mode !== "map";
  el("hint").hidden = !showHint;
  el("hint").textContent = showHint ? "Auf die Staude tippen: Beeren ins Lager tragen" : "";
}

async function refresh(announce) {
  if (game.busy) return false;
  game.busy = true;
  try {
    const state = await post("/api/game", { seed: game.seed, commands: game.commands });
    applyState(state, announce);
    renderWork();
  renderMigration();
    renderShot();
    renderSelection();
    renderRoster();
    saveCommands(game.commands);
    return true;
  } catch (error) {
    say(error.message, "bad");
    return false;
  } finally {
    game.busy = false;
  }
}

/* Ein Stand wird erst festgehalten, wenn Hash und Befehlsstrom zusammenpassen:
   ein Tick, der noch unterwegs ist, darf nicht im Slot landen. Deshalb wird vor
   dem Speichern genau der Befehlsstrom geschickt, der gespeichert wird. */
async function captureStand() {
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  const commands = game.commands.slice();
  const state = await post("/api/game", { seed: game.seed, commands });
  return { seed: game.seed, commands, tick: state.tick, day: state.day, hash: state.hash };
}

/* Ein Slot ist der Befehlsstrom: derselbe Seed, dieselben Befehle, derselbe
   Kern. Der Hash nach dem Laden muss der gespeicherte sein. */
async function restoreStand(record) {
  game.restarting = true;
  try {
    while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
    game.seed = Number(record.seed);
    game.commands = compactCommands((record.commands || []).slice());
    game.lastDay = 0;
    game.actors.clear();
    game.world = null;
    await refresh({ text: `Stand geladen: Tag ${record.day}.`, tone: "good" });
    return (game.state && game.state.hash) || "";
  } finally {
    game.restarting = false;
  }
}

async function tick() {
  if (game.paused || game.panelPause || game.busy || game.restarting || !game.state || game.state.status !== "playing") return;
  game.commands.push(`tick ${game.speed || 3}`);
  await refresh();
}

async function advance(count) {
  if (!game.state || game.state.status !== "playing" || game.panelPause || game.busy || game.restarting) return;
  game.commands.push(`tick ${Math.max(1, count)}`);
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
  game.camera.x = Math.max(0, Math.min(Math.max(0, world.cols * TILE - VIEW.w), cx - VIEW.w / 2));
  game.camera.y = Math.max(0, Math.min(Math.max(0, world.rows * TILE - VIEW.h), cy - VIEW.h / 2));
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
  if (carrier) {
    carrier.carryUntil = performance.now() + 1600;
    const bushEntry = game.world.sites.find((entry) => entry.site.type === "bush");
    const storeEntry = game.world.sites.find((entry) => entry.site.type === "store_tent");
    const blocked = game.world.blocked;
    const there = bushEntry && nearestOpen(blocked, bushEntry.col + 2, bushEntry.row + 1);
    const back = storeEntry && nearestOpen(blocked, storeEntry.col + 3, storeEntry.row + 3);
    if (there && back) {
      const from = { x: Math.floor(carrier.x / TILE), y: Math.floor(carrier.y / TILE) };
      const out = findPath(blocked, from, there);
      const home = findPath(blocked, there, back);
      const legs = [...out.slice(1), ...home.slice(1)];
      if (legs.length > 0) {
        carrier.path = legs;
        carrier.stepIndex = 0;
        /* Am Strauch nimmt er die Last auf; steht er schon dort, sofort. */
        carrier.carryAt = out.length > 1 ? out.length : 1;
        carrier.carrying = out.length <= 1;
        carrier.holdGoal = performance.now() + 14000;
      }
    }
  }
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

el("world").addEventListener("click", async (event) => {
  if (game.panned) { game.panned = false; return; }
  if (!game.state) return;
  const rect = el("world").getBoundingClientRect();
  const viewX = ((event.clientX - rect.left) / rect.width) * VIEW.w;
  const viewY = ((event.clientY - rect.top) / rect.height) * VIEW.h;
  if (game.mode === "map") {
    const region = regionAt(viewX + game.camera.x, viewY + game.camera.y);
    game.selectedRegion = region;
    updateWorldPanel();
    if (region) {
      say(`${regionName(region)} · ${terrainName(region)} · ${controlName(region)}`, region.faction === 1 ? "good" : "warn");
    }
    return;
  }
  if (game.build.type) {
    game.build.hover = {
      col: Math.floor((viewX + game.camera.x) / TILE),
      row: Math.floor((viewY + game.camera.y) / TILE),
    };
    placeBuild({ refresh, say });
    return;
  }
  /* Stätte aufziehen: der Klick trifft den Boden, auf dem sie steht. */
  if (game.build.site) {
    raiseSite(siteAt(viewX + game.camera.x, viewY + game.camera.y), { refresh, say });
    return;
  }
  /* Die Kolonne am Rand ist ein Ding in der Welt: sie führt zur Karte mit der
     Region des Zuges, derselbe Weg wie der Knopf in der Statusleiste. */
  if (hitRaid(viewX, viewY)) {
    el("threatMap").click();
    return;
  }
  /* Erst die Figur: sie steht über der Karte. Trifft niemand, gelten die alten
     Klickwege (Staude ernten). */
  if (await selectAt(viewX + game.camera.x, viewY + game.camera.y, { refresh, say })) return;
  const worldX = viewX + game.camera.x;
  const worldY = viewY + game.camera.y;
  const entry = siteAt(worldX, worldY);
  if (entry) {
    if (entry.site.type === "bush") harvest();
    inspectSite(entry.site.id);
    return;
  }
  /* Bleibt der Boden: Räume und freie Fläche in den Inspektor. */
  const room = roomAt(game.state, Math.floor(worldX / TILE), Math.floor(worldY / TILE));
  if (room) inspectRoom(room.id);
  else clearInspect();
});

/* Ziehen verschiebt die Karte, damit die 200-%-Sicht brauchbar bleibt. */
el("world").addEventListener("pointerdown", (event) => {
  game.panned = false;
  game.mapDrag = { x: event.clientX, y: event.clientY, camX: game.camera.x, camY: game.camera.y };
});
el("world").addEventListener("pointermove", (event) => {
  if (!game.mapDrag) return;
  const dx = event.clientX - game.mapDrag.x;
  const dy = event.clientY - game.mapDrag.y;
  if (!game.panned) {
    if (Math.abs(dx) + Math.abs(dy) < 4) return;
    game.panned = true;
    game.mapDrag = { x: event.clientX, y: event.clientY, camX: game.camera.x, camY: game.camera.y };
    return;
  }
  /* DOC-011: Die Nachfuehrung gehoert zur Siedlung, nicht zur Weltkarte. */
  if (game.mode !== "map") game.follow = false;
  const rect = el("world").getBoundingClientRect();
  const scale = VIEW.w / rect.width;
  game.camera.x = game.mapDrag.camX - dx * scale;
  game.camera.y = game.mapDrag.camY - dy * scale;
  clampCamera();
  if (game.mode === "map") frameMap();
});
el("world").addEventListener("pointerup", () => { game.mapDrag = null; });
el("world").addEventListener("pointerleave", () => { game.mapDrag = null; });

el("mode").addEventListener("click", () => setMode(game.mode === "map" ? "region" : "map"));

/* Aus der Statusleiste zur Karte: derselbe Wechsel wie der Fussknopf, nur mit
   der Region des Zuges ausgewaehlt. Kein Befehl, keine eigene Rechnung. */
el("threatMap").addEventListener("click", () => {
  const threat = game.state && game.state.threat;
  if (!threat) return;
  if (game.mode !== "map") setMode("map");
  game.selectedRegion = regions().find((entry) => entry.id === threat.region) || null;
  updateWorldPanel();
});
el("claim").addEventListener("click", () => claim(game.selectedRegion));

/* ---------- Weltkarte ---------- */

function updateWorldPanel() {
  const panel = el("weltPanel");
  const region = game.selectedRegion;
  if (!panel) return;
  if (game.mode !== "map") {
    panel.hidden = true;
    return;
  }
  panel.hidden = false;
  const world = (game.state && game.state.world) || {};
  el("weltText").textContent = region
    ? `${describeRegion(region)} Beanspruchen kostet ${region.claimCost} Steine.`
    : `${world.year || 0} Jahre Vorgeschichte, ${regions().length} Regionen. `
      + `Deine Siedlung: ${regionName(regions().find((entry) => entry.id === world.home) || { id: 1 })}.`;

  /* Legende: Farbe, Macht und wie viele Regionen sie hält. */
  const legend = el("weltLegende");
  if (legend) {
    const powers = [[1, "#e8a33c", "eigene Siedlung"], [2, "#c2453f", "Krone"],
      [3, "#7fc4a2", "Hafen"], [4, "#a58bd0", "Mark"], [0, "#b8ae92", "freies Land"]];
    legend.textContent = "";
    for (const [faction, color, label] of powers) {
      const held = regions().filter((entry) => entry.faction === faction).length;
      const item = document.createElement("span");
      item.innerHTML = `<i style="background:${color}"></i>${label} (${held})`;
      legend.appendChild(item);
    }
  }

  /* Der Überfall: wo der Zug steht und was er fordert. Eine Zeile, aus dem
     Kern gelesen; die Seite rechnet nichts nach. */
  const wehr = el("weltWehr");
  if (wehr) {
    const line = threatLine((game.state && game.state.threat) || null);
    wehr.hidden = !line;
    wehr.textContent = line;
  }

  /* Die Vorgeschichte als Liste: sie ist der Grund für die Startlage. */
  const list = el("weltGeschichte");
  if (list) {
    list.textContent = "";
    for (const entry of (world.history || []).slice(0, 5)) {
      const item = document.createElement("li");
      item.textContent = historyLine(entry);
      list.appendChild(item);
    }
  }
  const button = el("claim");
  const stone = (game.state && game.state.store && game.state.store.stone) || 0;
  const possible = region && region.faction !== 1 && region.neighbour && stone >= region.claimCost;
  button.hidden = !region || region.faction === 1;
  button.disabled = !possible;
  button.textContent = region && region.faction !== 1
    ? `Beanspruchen (${region.claimCost} Steine)`
    : "Beanspruchen";
}

function setMode(mode) {
  game.mode = mode;
  game.selectedRegion = null;
  el("mode").textContent = mode === "map" ? "Region" : "Weltkarte";
  el("mode").setAttribute("aria-pressed", mode === "map" ? "true" : "false");
  if (mode === "map") {
    /* Die ganze Karte im Blick: die halbe Sicht zeigt alle zwölf Regionen. */
    setZoom(HOME_ZOOM.map);
    centerOnHome();
    say("Weltkarte: Regionen antippen, Nachbarregion beanspruchen.", "good");
  } else {
    setZoom(HOME_ZOOM.region);
    centerCamera();
    clampCamera();
    say("Zurück in der Region.", "good");
  }
  updateWorldPanel();
  setRosterVisible(mode);
  setBuildVisible(mode);
  setWorkVisible(mode);
  setMigrationVisible(mode);
  setShotVisible(mode);
  if (mode === "map") { setWorkOpen(false); clearInspect(); }
  renderSelection();
  el("hint").hidden = game.mode === "map";
}

async function claim(region) {
  if (!region || !game.state || game.state.status !== "playing") return;
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  game.commands.push(`claim ${region.id}`);
  const ok = await refresh({
    text: `${regionName(region)} gehört jetzt zur Siedlung.`,
    tone: "good",
  });
  if (!ok) {
    game.commands.pop();
    await refresh();
    const status = (game.state.events || []).slice(-1)[0];
    say(claimHint(status && status.status), "bad");
    return;
  }
  const latest = regions().find((entry) => entry.id === region.id) || null;
  game.selectedRegion = latest;
  updateWorldPanel();
}

/* Sicht: Rad, Tasten und Knöpfe. Die weite Stufe zeigt die ganze Baufläche. */
el("world").addEventListener("wheel", (event) => {
  event.preventDefault();
  zoomBy(event.deltaY > 0 ? -1 : 1);
}, { passive: false });

el("zoomIn").addEventListener("click", () => zoomBy(1));
el("zoomOut").addEventListener("click", () => zoomBy(-1));
el("grid").addEventListener("click", () => {
  game.grid = !game.grid;
  announceView();
  say(game.grid ? "Raster an: freie und belegte Felder." : "Raster aus.", "good");
});

window.addEventListener("keydown", (event) => {
  if (event.target instanceof HTMLInputElement) return;
  if (event.key === "+" || event.key === "=") zoomBy(1);
  else if (event.key === "-" || event.key === "_") zoomBy(-1);
  else if (event.key.toLowerCase() === "m") setMode(game.mode === "map" ? "region" : "map");
  else if (event.key.toLowerCase() === "g") {
    game.grid = !game.grid;
    announceView();
  }
});

el("pause").addEventListener("click", () => {
  game.paused = !game.paused;
  syncClockButton();
  say(game.paused ? "Die Zeit steht." : "Die Zeit läuft.", game.paused ? "warn" : "good");
});

el("restart").addEventListener("click", async () => {
  /* Ein laufender Tick darf den Neustart nicht verschlucken: erst den
     laufenden Request abwarten, dann den Befehlsstrom leeren und den
     Startzustand holen. Währenddessen pausiert die Uhr. */
  if (game.restarting) return;
  game.restarting = true;
  game.commands = [];
  try { window.localStorage.removeItem(SAVE_KEY); } catch (error) { /* egal */ }
  try {
    while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
    game.lastDay = 0;
    game.actors.clear();
    game.world = null;
    await refresh({ text: "Ein neuer Anfang.", tone: "good" });
  } finally {
    game.restarting = false;
  }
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
  game.commands = loadCommands();
  const [meta, atlas, assets] = await Promise.all([
    (await fetch("/api/meta")).json(),
    (await fetch("/api/atlas")).json(),
    (await fetch("/api/assets")).json(),
  ]);
  game.meta = meta;
  game.atlas = atlas;
  for (const drawing of assets.drawings) game.images.set(drawing.id, decode(drawing, assets.palette));
  for (const drawing of atlas.drawings) game.images.set(drawing.id, decode(drawing, atlas.palette));
  for (const drawing of figureSet()) game.images.set(drawing.id, decode(drawing, assets.palette));
  mountBuild({ refresh, say });
  setBuildVisible(game.mode);
  mountWork({ refresh, say });
  setWorkVisible(game.mode);
  mountPeace({ refresh });
  mountMigration({ refresh, say });
  setMigrationVisible(game.mode);
  mountShot({ refresh, say });
  setShotVisible(game.mode);
  mountControls({ advance, say });
  mountInspector({ say });
  mountRoster({ refresh, say });
  mountDayReport();
  mountSaves({
    snapshot: () => ({
      seed: game.seed,
      commands: game.commands,
      tick: (game.state && game.state.tick) || 0,
      day: (game.state && game.state.day) || 1,
      hash: (game.state && game.state.hash) || "",
    }),
    restore: restoreStand,
    capture: captureStand,
    say,
  });
  await refresh();
  setZoom(HOME_ZOOM.region);
  centerCamera();
  clampCamera();
  loadCheckLine();
}

game.harvest = harvest;
game.stepActors = stepActors;
game.draw = draw;  /* Prüfhaken für den Durchklick */
game.siteAt = siteAt;
game.setZoom = setZoom;   /* Prüfhaken für die Sicht */
game.setMode = setMode;   /* Prüfhaken für die Weltkarte */
game.claim = claim;
game.centerOn = centerOn;
game.placeBuild = () => placeBuild({ refresh, say });   /* Prüfhaken für das Bauen */
game.workInfo = () => ((game.state && game.state.citizens) || [])
  .map((citizen) => ({ id: citizen.id, workplace: citizen.workplace, cycles: citizen.cycles }));
game.roomInfo = () => ({
  type: game.build.type ? game.build.type.id : null,
  hover: game.build.hover,
  rooms: (game.state && game.state.rooms) || [],
});
game.mapInfo = () => ({ mode: game.mode, bounds: mapBounds(), regions: regions().length });
game.shotInfo = shotInfo;   /* Prüfhaken für den Bogen */
game.raidInfo = raidInfo;   /* Prüfhaken für die Kolonne am Rand */

let last = performance.now();
function loop(now) {
  /* Das nächste Bild wird zuerst bestellt: ein Fehler in einem Bild darf die
     Schleife nicht anhalten, sonst bleibt die Bühne für immer leer. */
  requestAnimationFrame(loop);
  const dt = Math.min(0.1, (now - last) / 1000);
  last = now;
  game.frames = (game.frames || 0) + 1;
  if (!game.world) return;
  if (game.mode === "map") frameMap();
  else {
    stepActors(dt);
    frameActors();
  }
  draw();
  positionRaidCard();
}

boot().then(() => {
  requestAnimationFrame(loop);
  setInterval(tick, 420);
});
