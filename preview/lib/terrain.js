/* Gelände der Region: Welt aus Kernstand und Seed, einmal gebacken.
   Reine Darstellung; die Zahlen kommen aus dem Kern. */
import { game, TILE, VIEW, SITE_DRAWING, SPAN, SOLID } from "./state.js";
import { paint, frameOf } from "./scene.js";
import { CELL } from "./world-look.js";
import { hash } from "./pixel-kit.js";
import { castSilhouette } from "./light.js";
import { drawRooms, drawRoofs, roofedRooms } from "./rooms.js";

export const WORLD_COLS = 128;   /* SIMCORE_REGION_FIELD_COLS */
export const WORLD_ROWS = 80;    /* SIMCORE_REGION_FIELD_ROWS */

/* Reihenfolge aus simcore_field_type_t. Die Seite liest die Karte aus dem
   Kern; sie erzeugt kein zweites Gelände (D-72, D-75). */
const CORE_TERRAIN = [
  "grass", "grass-tuft", "grass-dry", "forest-floor", "sand",
  "water-shallow", "water-deep", "mountain",
  "cliff-n", "cliff-e", "cliff-s", "cliff-w",
  "shore-n", "shore-e", "shore-s", "shore-w",
  "clear-ground", "soil-fertile", "road-h", "road-v", "road-cross",
  "ford", "mud",
];

/* Nur diese Feldarten blockieren einen Bau. Belegung, Kosten und Material
   prüft der Kernplan; hier steht allein, was man auf dem Bild sieht. */
const CORE_BLOCKED = new Set([
  "forest-floor", "water-shallow", "water-deep", "mountain",
  "cliff-n", "cliff-e", "cliff-s", "cliff-w",
]);

/* Varianten je Geländeart. Die Wahl hängt nur an der Feldposition, nicht am
   Zufall oder am Renderer: Browser und Raylib treffen dieselbe Auswahl, und
   große Flächen bekommen kein wiederkehrendes Zufallsmuster. */
const TERRAIN_VARIANTS = {
  grass: ["grass", "grass-b", "grass-c", "grass-wildflower"],
  "grass-tuft": ["grass-tuft", "grass-tuft-b"],
  "grass-dry": ["grass-dry", "grass-dry-b"],
  "forest-floor": ["forest-floor", "forest-floor-b", "forest-floor-roots"],
  sand: ["sand", "sand-b", "sand-pebbles"],
  /* Wasser bleibt auf den animierten Basiszeichnungen; statische Wellen-
     Varianten sind weiterhin im Katalog, werden aber nicht mehr gebacken. */
  "water-shallow": ["water-shallow"],
  "water-deep": ["water-deep"],
};

/* Derselbe 32-Bit-Mix wie im Raylib-Host. Damit liegen Varianten und
   Animationsphasen auf identischen Feldern, unabhängig von Plattform/Zufall. */
function visualHash(x, y, salt) {
  let value = (
    Math.imul(x >>> 0, 374761393)
    + Math.imul(y >>> 0, 668265263)
    + Math.imul(salt >>> 0, 2246822519)
  ) >>> 0;
  value = Math.imul(value ^ (value >>> 13), 1274126177) >>> 0;
  return (value ^ (value >>> 16)) >>> 0;
}

function terrainTile(id, col, row) {
  const list = TERRAIN_VARIANTS[id];
  if (!list) return id;
  return list[visualHash(col, row, 7) % list.length];
}

/* Animation bleibt aus dem Chunk-/Canvas-Bake heraus. Nur sichtbare Felder
   werden pro Bild über die statische Fläche gelegt. */
export function drawAnimatedTerrain(ctx, elapsedMs) {
  const world = game.world;
  if (!world) return;
  const waterGlint = game.images.get("water-glint");
  const grassWind = game.images.get("grass-wind");
  const camera = game.camera;
  const x0 = Math.max(0, Math.floor(camera.x / TILE) - 1);
  const y0 = Math.max(0, Math.floor(camera.y / TILE) - 1);
  const x1 = Math.min(world.cols, Math.ceil((camera.x + VIEW.w) / TILE) + 1);
  const y1 = Math.min(world.rows, Math.ceil((camera.y + VIEW.h) / TILE) + 1);

  for (let y = y0; y < y1; y++) {
    for (let x = x0; x < x1; x++) {
      const id = world.look.terrain[y][x];
      const seed = visualHash(x, y, 607);
      const px = Math.round(x * TILE - camera.x);
      const py = Math.round(y * TILE - camera.y);
      const phaseMs = seed % 1000;

      if (id === "water-shallow" || id === "water-deep") {
        const water = game.images.get(id);
        if (water) {
          const frame = frameOf(water, elapsedMs + phaseMs);
          ctx.drawImage(frame.canvas, px, py, TILE, TILE);
        }
        if (waterGlint && seed % 5 === 0) {
          const frame = frameOf(waterGlint, elapsedMs + phaseMs);
          ctx.drawImage(frame.canvas, px, py, TILE, TILE);
        }
      } else if ((id === "grass" || id === "grass-tuft" || id === "grass-dry")
          && !world.blocked[y][x] && grassWind && seed % 13 === 0) {
        const frame = frameOf(grassWind, elapsedMs + phaseMs);
        ctx.drawImage(frame.canvas, px, py, TILE, TILE);
      }
    }
  }
}

/* ---------- Welt aus dem Kernstand ---------- */
function coreTerrain(state) {
  const cells = state.terrain && state.terrain.cells;
  const valid = typeof cells === "string" && cells.length === WORLD_COLS * WORLD_ROWS;
  const rows = [];
  for (let y = 0; y < WORLD_ROWS; y++) {
    const row = [];
    for (let x = 0; x < WORLD_COLS; x++) {
      const code = valid ? cells.charCodeAt(y * WORLD_COLS + x) - 65 : 0;
      row.push(CORE_TERRAIN[code] || CORE_TERRAIN[0]);
    }
    rows.push(row);
  }
  return rows;
}

export function buildWorld(state) {
  const terrain = coreTerrain(state);
  const blocked = terrain.map((row) => row.map((id) => CORE_BLOCKED.has(id)));
  const sites = [];
  const ordered = [...state.sites].sort((a, b) => {
    const rank = (site) => (SPAN[site.type] ? 0 : site.type === "firepit" ? 1 : site.type === "clear_ground" ? 2 : 3);
    return rank(a) - rank(b) || a.id - b.id;
  });
  /* Die Stätte steht auf ihrer Kartenstelle, nicht auf dem M3-Raster: `x`/`y`
     im Kern sind Rasterkoordinaten, `siteMap` ist die Region (M4). Sonst liegt
     die Siedlung am Kartenrand, und der Bauplan des Kerns hat dort kein Feld. */
  const siteMap = (game.meta && game.meta.siteMap) || {};
  for (const site of ordered) {
    const span = SPAN[site.type] || [1, 1];
    const at = siteMap[site.id];
    const col = Number(at ? at[0] : site.x);
    const row = Number(at ? at[1] : site.y);
    if (!Number.isInteger(col) || !Number.isInteger(row)) continue;
    if (col < 0 || row < 0 || col + span[0] > WORLD_COLS || row + span[1] > WORLD_ROWS) continue;
    if (SOLID.has(site.type)) {
      for (let y = 0; y < span[1]; y++) {
        for (let x = 0; x < span[0]; x++) blocked[row + y][col + x] = true;
      }
    }
    sites.push({ site, col, row, span });
  }
  const look = { cols: WORLD_COLS, rows: WORLD_ROWS, terrain, props: [] };
  return { look, blocked, sites, cols: WORLD_COLS, rows: WORLD_ROWS };
}

/* Streuung gegen die Kachelwiederholung: weiche Flecken über mehrere Felder,
   Grasbüschel und Fundstücke an freien Stellen. Alles aus dem Seed, damit das
   Bild beim Neuladen dasselbe bleibt. */
function scatterGround(ctx, world) {
  const soft = new Set(["grass", "grass-tuft", "grass-dry", "forest-floor", "mud"]);
  /* Weiche Flecken in unregelmäßiger Form: Ellipsen mit weichem Rand, deren
     Lage und Größe aus dem Seed kommt. Rechtecke über dem Feldraster hätten
     auf weiter Sicht ein Karomuster ergeben — genau die Wiederholung, die weg
     soll. Wasser bleibt ausgenommen. */
  const blotches = [
    { step: 11, radius: 10, tone: ["26,42,20", "150,160,96"], alpha: 0.12 },
    { step: 5, radius: 4.5, tone: ["30,46,22", "140,150,88"], alpha: 0.09 },
  ];
  for (const blotch of blotches) {
    for (let y = 0; y < world.rows; y += blotch.step) {
      for (let x = 0; x < world.cols; x += blotch.step) {
        const ground = world.look.terrain[Math.min(world.rows - 1, y)][Math.min(world.cols - 1, x)];
        if (ground.startsWith("water") || ground.startsWith("shore")) continue;
        const roll = hash(x, y, game.seed + 131 + blotch.step);
        if (roll > 0.6) continue;
        const jitterX = (hash(x, y, game.seed + 132) - 0.5) * blotch.step;
        const jitterY = (hash(x, y, game.seed + 133) - 0.5) * blotch.step;
        const cx = (x + 0.5 + jitterX) * TILE;
        const cy = (y + 0.5 + jitterY) * TILE;
        const radius = blotch.radius * (0.7 + hash(x, y, game.seed + 134) * 0.9) * TILE;
        const shade = roll < 0.3 ? blotch.tone[0] : blotch.tone[1];
        const gradient = ctx.createRadialGradient(cx, cy, radius * 0.15, cx, cy, radius);
        gradient.addColorStop(0, `rgba(${shade},${blotch.alpha})`);
        gradient.addColorStop(1, `rgba(${shade},0)`);
        ctx.fillStyle = gradient;
        ctx.beginPath();
        ctx.ellipse(cx, cy, radius, radius * (0.62 + hash(x, y, game.seed + 135) * 0.6),
          hash(x, y, game.seed + 136) * Math.PI, 0, Math.PI * 2);
        ctx.fill();
      }
    }
  }
  for (let y = 0; y < world.rows; y++) {
    for (let x = 0; x < world.cols; x++) {
      if (!soft.has(world.look.terrain[y][x])) continue;
      const roll = hash(x, y, game.seed + 77);
      const ox = hash(x, y, game.seed + 78) * (TILE - 12);
      const oy = hash(x, y, game.seed + 79) * (TILE - 12);
      if (roll > 0.9) {
        const tuft = game.images.get("grass-tuft");
        if (tuft) {
          ctx.globalAlpha = 0.75;
          ctx.drawImage(tuft.frames[0].canvas, x * TILE + ox, y * TILE + oy, 12, 12);
          ctx.globalAlpha = 1;
        }
      } else if (roll < 0.04) {
        const stone = game.images.get("stone-scatter");
        if (stone) {
          ctx.globalAlpha = 0.8;
          ctx.drawImage(stone.frames[0].canvas, x * TILE + ox, y * TILE + oy, 10, 10);
          ctx.globalAlpha = 1;
        }
      }
    }
  }
}

/* Einmal backen: Gelände, Streuung und Stätten ändern sich nur mit dem Stand. */
export function bakeWorld() {
  const world = game.world;
  const canvas = document.createElement("canvas");
  canvas.width = world.cols * TILE;
  canvas.height = world.rows * TILE;
  const ctx = canvas.getContext("2d");
  ctx.imageSmoothingEnabled = false;

  for (let y = 0; y < world.rows; y++) {
    for (let x = 0; x < world.cols; x++) {
      const id = terrainTile(world.look.terrain[y][x], x, y);
      paint(ctx, id, x * TILE, y * TILE, 0, TILE / CELL, false);
    }
  }
  scatterGround(ctx, world);
  const props = world.look.props.slice().sort((a, b) => a.row - b.row || a.col - b.col);
  /* Licht aus Nordwesten: jede Störung bekommt ihren Schatten, bevor sie steht. */
  for (const prop of props) paint(ctx, prop.id, prop.col * TILE, prop.row * TILE, 0, TILE / CELL, true, 0.3);

  /* Räume liegen über Gelände und Störsteinen: ein Haus deckt, was darunter war. */
  drawRooms(ctx, (game.state && game.state.rooms) || []);

  for (const entry of world.sites.slice().sort((a, b) => a.row - b.row || a.col - b.col)) {
    const id = entry.site.type === "bush"
      ? ((game.state.bush[game.meta.foodResource] || 0) > 0 ? "bush-berry" : "bush")
      : SITE_DRAWING[entry.site.type];
    if (entry.span[0] > 1 || entry.span[1] > 1) {
      const sprite = game.images.get(id);
      if (!sprite) continue;
      const art = frameOf(sprite, 0).canvas;
      castSilhouette(ctx, art, entry.col * TILE, entry.row * TILE,
        entry.span[0] * TILE, entry.span[1] * TILE, 0.3);
      ctx.drawImage(art, entry.col * TILE, entry.row * TILE,
        entry.span[0] * TILE, entry.span[1] * TILE);
    } else {
      paint(ctx, id, entry.col * TILE, entry.row * TILE, 0, TILE / CELL, true, 0.3);
    }
  }
  game.bake = canvas;
  bakeRoofs();
}

/* Dachschicht getrennt backen: sie erscheint nur im weiten Blick. Die Fläche
   deckt nur die Siedlung, nicht die ganze Region — ein zweites Vollbild wäre
   teuer und brächte nichts. */
export function bakeRoofs() {
  const roofed = roofedRooms((game.state && game.state.rooms) || []);
  if (!roofed.length) {
    game.roofBake = null;
    return;
  }
  let minCol = Infinity;
  let minRow = Infinity;
  let maxCol = -Infinity;
  let maxRow = -Infinity;
  for (const room of roofed) {
    minCol = Math.min(minCol, room.col);
    minRow = Math.min(minRow, room.row);
    maxCol = Math.max(maxCol, room.col + room.w);
    maxRow = Math.max(maxRow, room.row + room.h);
  }
  /* Ein Feld Rand für den Schatten an der Süd- und Ostseite. */
  minCol -= 1;
  minRow -= 1;
  maxCol += 1;
  maxRow += 1;
  const canvas = document.createElement("canvas");
  canvas.width = (maxCol - minCol) * TILE;
  canvas.height = (maxRow - minRow) * TILE;
  const ctx = canvas.getContext("2d");
  ctx.imageSmoothingEnabled = false;
  ctx.translate(-minCol * TILE, -minRow * TILE);
  drawRoofs(ctx, roofed);
  game.roofBake = { canvas, x: minCol * TILE, y: minRow * TILE };
}
