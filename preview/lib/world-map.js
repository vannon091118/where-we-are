/* Weltkarte: Regionen, Grenzen, Kontrolle, Karawanen und Ereignisse.
   Liest nur, was der Kern liefert (`game.state.world`). Gezeichnet wird auf
   derselben Leinwand wie die Region, mit derselben Sicht und Kamera. */
import { game, el, TILE, VIEW } from "./state.js";
import { bakeMapTerrain, MAP_REGION_W as REGION_W, MAP_REGION_H as REGION_H } from "./world-terrain.js";

export { REGION_W, REGION_H };
const TERRAIN_NAME = ["Ebene", "Wald", "Hügel", "Gebirge", "Küste", "Moor"];
const CLIMATE_NAME = ["warm", "gemäßigt", "kalt"];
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

/* Grenzen: dünne Linie zwischen allen Regionen, dicke Kontrollkante nur dort,
   wo der Besitzer wechselt. So bleibt die Karte politisch lesbar, ohne dass
   jede Region ein farbiger Rahmen wird. */
function drawBorders(ctx) {
  const bounds = mapBounds();
  const byPlace = new Map();
  for (const region of regions()) byPlace.set(`${region.col}:${region.row}`, region);

  ctx.lineWidth = 1.5 / VIEW.zoom;
  ctx.strokeStyle = "rgba(12,18,14,0.75)";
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

  const band = 7;
  for (const region of regions()) {
    const color = CONTROL_COLOR[region.faction];
    if (!color) continue;
    const x0 = region.col * REGION_W;
    const y0 = region.row * REGION_H;
    const sides = [
      ["n", x0, y0, REGION_W, band, 0, -1],
      ["s", x0, y0 + REGION_H - band, REGION_W, band, 0, 1],
      ["w", x0, y0, band, REGION_H, -1, 0],
      ["e", x0 + REGION_W - band, y0, band, REGION_H, 1, 0],
    ];
    for (const [, bx, by, bw, bh, dx, dy] of sides) {
      const other = byPlace.get(`${region.col + dx}:${region.row + dy}`);
      if (other && other.faction === region.faction) continue;
      ctx.fillStyle = color;
      ctx.globalAlpha = 0.85;
      ctx.fillRect(bx, by, bw, bh);
      ctx.globalAlpha = 1;
    }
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
  /* Die Karte liegt in Weltpunkten; die Kamera verschiebt sie wie die Region. */
  ctx.save();
  ctx.translate(-Math.round(game.camera.x), -Math.round(game.camera.y));
  ctx.fillStyle = "#0e1a20";
  ctx.fillRect(game.camera.x - 8, game.camera.y - 8, VIEW.w + 16, VIEW.h + 16);

  /* Kartenblatt: die Welt liegt auf einem Bogen, nicht im Nichts. */
  const margin = 26;
  ctx.fillStyle = "#171d16";
  ctx.fillRect(-margin, -margin, bounds.w + margin * 2, bounds.h + margin * 2);

  /* Gezeichnetes Gelände: eine gebackene Fläche, beim Zoomen nur skaliert. */
  const terrain = regions().length ? bakeMapTerrain(game.seed, regions()) : null;
  if (terrain) {
    ctx.imageSmoothingEnabled = VIEW.zoom < 1;
    ctx.imageSmoothingQuality = "high";
    ctx.drawImage(terrain, 0, 0);
    ctx.imageSmoothingEnabled = false;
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
  ctx.restore();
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
