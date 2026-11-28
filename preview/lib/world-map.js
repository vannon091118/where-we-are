/* Weltkarte: Regionen, Grenzen, Kontrolle, Karawanen und Ereignisse.
   Liest nur, was der Kern liefert (`game.state.world`). Gezeichnet wird auf
   derselben Leinwand wie die Region, mit derselben Sicht und Kamera. */
import { game, el, TILE, VIEW } from "./state.js";
import { hash } from "./pixel-kit.js";

/* Maße einer Region auf der Karte, in Weltpunkten. */
export const REGION_W = 232;
export const REGION_H = 184;
const TILE_MAP = 32;   /* Kachel der Regionalzeichnung auf der Karte */

const TERRAIN = ["karte-ebene", "karte-wald", "karte-huegel", "karte-berg", "karte-kueste", "karte-moor"];
const TERRAIN_NAME = ["Ebene", "Wald", "Hügel", "Gebirge", "Küste", "Moor"];
const CLIMATE_NAME = ["warm", "gemäßigt", "kalt"];
const CLIMATE_TINT = ["rgba(206,132,64,0.10)", "rgba(0,0,0,0.0)", "rgba(120,176,206,0.16)"];
/* Drei Mächte aus der Vorgeschichte, die eigene Siedlung und freies Land.
   Die Farben sind die einzige Legende, die die Karte braucht. */
const CONTROL_COLOR = { 1: "#e8a33c", 2: "#c2453f", 3: "#7fc4a2", 4: "#a58bd0" };
const CONTROL_NAME = {
  0: "freies Land", 1: "eigene Siedlung", 2: "Krone", 3: "Hafen", 4: "Mark",
};
const CIVS = [2, 3, 4];
const HISTORY_KIND = {
  0: "Gründung", 1: "Krieg", 2: "Zerfall", 3: "Abtretung", 4: "Ankunft",
};
const EVENT_DRAWING = ["ereignis-wetter", "ereignis-wachstum", "ereignis-ueberfall", "ereignis-anschluss"];
const EVENT_NAME = ["Unwetter", "Wachstum", "Überfall", "Anschluss"];

const NAMES = [
  "Aschenfeld", "Moorhain", "Steinrast", "Weidgrund", "Küstenmark", "Waldhain",
  "Hügelwehr", "Sonnenaue", "Frosttal", "Salzfurt", "Rabenmoor", "Eichengrund",
];

export function regions() {
  return (game.state && game.state.world && game.state.world.regions) || [];
}

export function mapBounds() {
  const list = regions();
  let cols = 1;
  let rows = 1;
  for (const region of list) {
    cols = Math.max(cols, region.col + 1);
    rows = Math.max(rows, region.row + 1);
  }
  return { cols, rows, w: cols * REGION_W, h: rows * REGION_H };
}

export function regionName(region) {
  return NAMES[(region.id - 1) % NAMES.length];
}

export function terrainName(region) {
  return TERRAIN_NAME[region.terrain] || "Land";
}

export function controlName(region) {
  return CONTROL_NAME[region.faction] || "unbekannt";
}

function centerOf(region) {
  return { x: region.col * REGION_W + REGION_W / 2, y: region.row * REGION_H + REGION_H / 2 };
}

export function regionAt(worldX, worldY) {
  for (const region of regions()) {
    const x0 = region.col * REGION_W;
    const y0 = region.row * REGION_H;
    if (worldX >= x0 && worldX < x0 + REGION_W && worldY >= y0 && worldY < y0 + REGION_H) {
      return region;
    }
  }
  return null;
}

/* Kamera der Karte: mittig, solange die Karte in die Sicht passt, sonst
   geklemmt an den Rand. */
export function frameMap() {
  const bounds = mapBounds();
  const cam = game.camera;
  if (bounds.w <= VIEW.w) {
    cam.x = (bounds.w - VIEW.w) / 2;
  } else {
    cam.x = Math.max(0, Math.min(bounds.w - VIEW.w, cam.x));
  }
  if (bounds.h <= VIEW.h) {
    cam.y = (bounds.h - VIEW.h) / 2;
  } else {
    cam.y = Math.max(0, Math.min(bounds.h - VIEW.h, cam.y));
  }
}

export function centerOnHome() {
  const home = regions().find((region) => region.id === (game.state.world && game.state.world.home));
  const bounds = mapBounds();
  if (!home) {
    game.camera.x = (bounds.w - VIEW.w) / 2;
    game.camera.y = (bounds.h - VIEW.h) / 2;
    return;
  }
  const center = centerOf(home);
  game.camera.x = center.x - VIEW.w / 2;
  game.camera.y = center.y - VIEW.h / 2;
  frameMap();
}

function tintRect(ctx, x, y, w, h, color) {
  ctx.fillStyle = color;
  ctx.fillRect(x, y, w, h);
}

function drawRegionGround(ctx, region) {
  const sprite = game.images.get(TERRAIN[region.terrain] || TERRAIN[0]);
  const x0 = region.col * REGION_W;
  const y0 = region.row * REGION_H;
  if (!sprite) {
    tintRect(ctx, x0, y0, REGION_W, REGION_H, "#3a4624");
    return;
  }
  const canvas = sprite.frames[0].canvas;
  const scale = TILE_MAP / sprite.width;
  const step = sprite.width * scale;
  /* Jede Region setzt das Muster anders an: sonst läuft ein Raster über die
     ganze Karte und die Kacheln verraten sich. */
  const ox = hash(region.id, 1, game.seed || 1) * step;
  const oy = hash(region.id, 2, game.seed || 1) * step;
  for (let y = y0 - oy; y < y0 + REGION_H; y += step) {
    for (let x = x0 - ox; x < x0 + REGION_W; x += step) {
      const left = Math.max(x, x0);
      const top = Math.max(y, y0);
      const right = Math.min(x + step, x0 + REGION_W);
      const bottom = Math.min(y + step, y0 + REGION_H);
      if (right <= left || bottom <= top) continue;
      const sx = (left - x) / scale;
      const sy = (top - y) / scale;
      ctx.drawImage(canvas, sx, sy, (right - left) / scale, (bottom - top) / scale,
        left, top, right - left, bottom - top);
    }
  }
  /* Weiche Flecken: Klima und Boden sind nicht überall gleich. */
  for (let blob = 0; blob < 5; blob++) {
    const bx = x0 + 20 + hash(region.id, 10 + blob, game.seed || 1) * (REGION_W - 40);
    const by = y0 + 20 + hash(region.id, 20 + blob, game.seed || 1) * (REGION_H - 40);
    const radius = 28 + hash(region.id, 30 + blob, game.seed || 1) * 34;
    const light = hash(region.id, 40 + blob, game.seed || 1) > 0.5;
    const gradient = ctx.createRadialGradient(bx, by, 2, bx, by, radius);
    gradient.addColorStop(0, light ? "rgba(232,220,180,0.10)" : "rgba(16,24,16,0.14)");
    gradient.addColorStop(1, "rgba(0,0,0,0)");
    ctx.fillStyle = gradient;
    ctx.fillRect(bx - radius, by - radius, radius * 2, radius * 2);
  }
  tintRect(ctx, x0, y0, REGION_W, REGION_H, CLIMATE_TINT[region.climate] || "rgba(0,0,0,0)");
  if (CONTROL_COLOR[region.faction]) {
    tintRect(ctx, x0, y0, REGION_W, REGION_H, "rgba(255,255,255,0.05)");
  }
}

/* Siedlungen eines Volkes: je mehr, desto dichter steht der Weiler. */
function drawSites(ctx, region) {
  if (!region.sites || region.faction === 0) return;
  const color = CONTROL_COLOR[region.faction] || "#efe6d2";
  const x0 = region.col * REGION_W + REGION_W - 94;
  const y0 = region.row * REGION_H + 14;
  for (let i = 0; i < region.sites; i++) {
    const x = x0 + (i % 4) * 22;
    const y = y0 + Math.floor(i / 4) * 20;
    ctx.fillStyle = "rgba(12,16,12,0.55)";
    ctx.fillRect(x + 1, y + 1, 14, 12);
    ctx.fillStyle = color;
    ctx.fillRect(x, y, 14, 12);
    ctx.fillStyle = "rgba(16,20,16,0.55)";
    ctx.fillRect(x + 6, y + 5, 4, 7);
  }
}

function drawBorders(ctx) {
  const bounds = mapBounds();
  ctx.lineWidth = 2 / VIEW.zoom;
  ctx.strokeStyle = "rgba(12,18,14,0.85)";
  ctx.beginPath();
  for (let col = 0; col <= bounds.cols; col++) {
    ctx.moveTo(col * REGION_W, 0);
    ctx.lineTo(col * REGION_W, bounds.h);
  }
  for (let row = 0; row <= bounds.rows; row++) {
    ctx.moveTo(0, row * REGION_H);
    ctx.lineTo(bounds.w, row * REGION_H);
  }
  ctx.stroke();

  for (const region of regions()) {
    const color = CONTROL_COLOR[region.faction];
    if (!color) continue;
    ctx.strokeStyle = color;
    ctx.lineWidth = 4 / VIEW.zoom;
    ctx.strokeRect(region.col * REGION_W + 3, region.row * REGION_H + 3, REGION_W - 6, REGION_H - 6);
  }
}

function drawHomeMarker(ctx, region) {
  const sprite = game.images.get("banner-eigen");
  const x = region.col * REGION_W + REGION_W / 2;
  const y = region.row * REGION_H + REGION_H / 2;
  ctx.save();
  ctx.strokeStyle = "rgba(255,236,196,0.85)";
  ctx.lineWidth = 2 / VIEW.zoom;
  ctx.beginPath();
  ctx.arc(x, y, 34, 0, Math.PI * 2);
  ctx.stroke();
  ctx.restore();
  if (sprite) {
    ctx.drawImage(sprite.frames[0].canvas, x - 20, y - 52, 40, 40);
  }
}

function drawEvents(ctx) {
  const events = (game.state.world && game.state.world.events) || [];
  const newest = events[0];
  for (const event of events.slice(0, 4)) {
    const region = regions().find((entry) => entry.id === event.region);
    if (!region) continue;
    const sprite = game.images.get(EVENT_DRAWING[event.kind] || EVENT_DRAWING[0]);
    if (!sprite) continue;
    const age = newest ? (newest.tick - event.tick) : 0;
    const alpha = Math.max(0.25, 1 - age / (game.meta ? game.meta.ticksPerDay * 6 : 600));
    const x = region.col * REGION_W + 12;
    const y = region.row * REGION_H + 12;
    ctx.save();
    ctx.globalAlpha = alpha;
    ctx.drawImage(sprite.frames[0].canvas, x, y, 36, 36);
    ctx.restore();
  }
}

function drawCaravans(ctx) {
  const caravans = (game.state.world && game.state.world.caravans) || [];
  const sprite = game.images.get("karawane");
  const list = regions();
  const now = performance.now();
  for (const caravan of caravans) {
    const from = list.find((region) => region.id === caravan.from);
    const to = list.find((region) => region.id === caravan.to);
    if (!from || !to) continue;
    const a = centerOf(from);
    const b = centerOf(to);
    const t = Math.max(0, Math.min(1, caravan.progress / 1000));
    const x = a.x + (b.x - a.x) * t;
    const y = a.y + (b.y - a.y) * t;
    ctx.save();
    ctx.strokeStyle = "rgba(226,200,150,0.35)";
    ctx.lineWidth = 2 / VIEW.zoom;
    ctx.setLineDash([6 / VIEW.zoom, 6 / VIEW.zoom]);
    ctx.beginPath();
    ctx.moveTo(a.x, a.y);
    ctx.lineTo(b.x, b.y);
    ctx.stroke();
    ctx.restore();
    if (sprite) {
      const frame = sprite.frames[Math.floor(now / sprite.frames[0].durationMs) % sprite.frames.length];
      ctx.drawImage(frame.canvas, x - 18, y - 18, 36, 36);
    }
  }
}

function drawSelection(ctx) {
  const region = game.selectedRegion;
  if (!region) return;
  ctx.strokeStyle = "#f4e6c8";
  ctx.lineWidth = 3 / VIEW.zoom;
  ctx.strokeRect(region.col * REGION_W + 6, region.row * REGION_H + 6, REGION_W - 12, REGION_H - 12);
}

function drawLabels(ctx) {
  if (VIEW.zoom < 0.9) return;
  ctx.save();
  /* Schrift und Wimpel bleiben auf dem Schirm gleich groß, egal welche Sicht. */
  const scale = 1 / (VIEW.zoom || 1);
  ctx.font = `600 ${Math.round(15 * scale)}px ui-monospace, monospace`;
  ctx.textBaseline = "bottom";
  for (const region of regions()) {
    const x = region.col * REGION_W + 12;
    const y = region.row * REGION_H + REGION_H - 12;
    const text = `${regionName(region)} · ${region.population}`;
    ctx.fillStyle = "rgba(10,14,10,0.6)";
    ctx.fillText(text, x + 1, y + 1);
    ctx.fillStyle = "#efe6d2";
    ctx.fillText(text, x, y);
    /* Kontrollfarbe als Wimpel vor dem Namen. */
    const color = CONTROL_COLOR[region.faction];
    if (color) {
      ctx.fillStyle = color;
      ctx.fillRect(x - 10 * scale, y - 11 * scale, 6 * scale, 11 * scale);
    }
  }
  ctx.restore();
}

export function drawWorldMap(ctx) {
  const bounds = mapBounds();
  ctx.fillStyle = "#0e1a20";
  ctx.fillRect(game.camera.x - 8, game.camera.y - 8, VIEW.w + 16, VIEW.h + 16);

  for (const region of regions()) {
    drawRegionGround(ctx, region);
  }
  drawBorders(ctx);
  for (const region of regions()) {
    drawSites(ctx, region);
  }
  drawCaravans(ctx);
  drawEvents(ctx);
  drawSelection(ctx);
  const home = regions().find((region) => region.id === (game.state.world && game.state.world.home));
  if (home) drawHomeMarker(ctx, home);
  drawLabels(ctx);

  ctx.strokeStyle = "rgba(240,224,190,0.25)";
  ctx.lineWidth = 2 / VIEW.zoom;
  ctx.strokeRect(0, 0, bounds.w, bounds.h);
}

/* Text neben der Karte: dieselbe Auskunft wie in der Auswahl. */
export function describeRegion(region) {
  if (!region) return "Keine Region gewählt.";
  const sites = region.sites ? `, ${region.sites} Siedlungen` : "";
  return `${regionName(region)}: ${terrainName(region)}, ${CLIMATE_NAME[region.climate] || "?"}, `
    + `${region.population} Menschen${sites}, Garnison ${region.garrison}, `
    + `${CONTROL_NAME[region.faction] || "?"}. `
    + `Holz ${region.wood}, Stein ${region.stone}, Erz ${region.ore}, Nahrung ${region.food}.`;
}

export function regionNameById(id) {
  const region = regions().find((entry) => entry.id === id);
  return region ? regionName(region) : `Region ${id}`;
}

/* Eine Zeile der Vorgeschichte in Alltagssprache. */
export function historyLine(entry) {
  const kind = entry.kind === 1 && entry.faction === 0 ? "Zerfall" : HISTORY_KIND[entry.kind] || "Ereignis";
  const place = regionNameById(entry.region);
  if (entry.kind === 4) return `Jahr ${entry.year}: Die Siedlung erreicht ${place}.`;
  if (entry.kind === 1) return `Jahr ${entry.year}: Krieg — ${place} wechselt an ${CONTROL_NAME[entry.faction] || "eine Macht"}.`;
  if (entry.kind === 2) return `Jahr ${entry.year}: ${place} verliert seine Herrschaft und bleibt frei.`;
  if (entry.kind === 3 && entry.faction === 0) {
    return `Jahr ${entry.year}: ${place} löst sich aus dem Reich und bleibt frei.`;
  }
  if (entry.kind === 3) return `Jahr ${entry.year}: ${place} fällt an ${CONTROL_NAME[entry.faction] || "eine Macht"}.`;
  return `Jahr ${entry.year}: ${place} gründet neue Siedlungen (${CONTROL_NAME[entry.faction] || "eine Macht"}).`;
}

export function worldCivs() {
  return CIVS;
}
