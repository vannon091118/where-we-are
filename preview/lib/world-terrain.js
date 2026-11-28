/* Gelände der Weltkarte als gezeichnete Kacheln.

   Eine Region ist 12 x 9 Kacheln groß; die Kacheln liegen auf einem Raster über
   die ganze Karte, damit sie an Regionsgrenzen ohne Versatz aneinanderliegen.
   Ufer, Wald-, Fels-, Sand- und Sumpfkanten sind eigene Zeichnungen, die über
   die Nachbarkachel gelegt und dafür gedreht werden.

   Das Ergebnis wird einmal gebacken: dieselbe Saat ergibt dasselbe Bild, und
   beim Zoomen wird nur die fertige Fläche skaliert. */
import { game } from "./state.js";
import { hash } from "./pixel-kit.js";

export const MAP_REGION_COLS = 12;
export const MAP_REGION_ROWS = 9;
export const MAP_CELL = 32;
export const MAP_REGION_W = MAP_REGION_COLS * MAP_CELL;   /* 384 */
export const MAP_REGION_H = MAP_REGION_ROWS * MAP_CELL;   /* 288 */

const SETS = {
  gras: ["karte-gras-1", "karte-gras-2", "karte-gras-3"],
  acker: ["karte-acker-1", "karte-acker-2"],
  wald: ["karte-wald-1", "karte-wald-2", "karte-wald-3"],
  huegel: ["karte-huegel-1", "karte-huegel-2", "karte-huegel-3"],
  berg: ["karte-berg-1", "karte-berg-2"],
  sand: ["karte-sand-1", "karte-sand-2"],
  wasser: ["karte-wasser-1", "karte-wasser-2"],
  sumpf: ["karte-sumpf-1", "karte-sumpf-2"],
};

/* Welche Kante eine Fläche zu einer niedrigeren Nachbarfläche zieht. */
const EDGE = {
  gras: "karte-ufersaum",
  wald: "karte-waldrand",
  berg: "karte-steinrand",
  huegel: "karte-steinrand",
  sand: "karte-sandrand",
  sumpf: "karte-sumpfrand",
  wasser: "karte-wassersaum",
};
const RANK = { wasser: 0, gras: 1, sand: 2, sumpf: 3, huegel: 4, wald: 5, berg: 6 };

const SIDE_ANGLE = [0, Math.PI / 2, Math.PI, -Math.PI / 2];   /* Nord, Ost, Süd, West */
const SIDE_OFFSET = [[0, -1], [1, 0], [0, 1], [-1, 0]];

let cache = null;

function coarse(gx, gy, scale, seed) {
  return hash(Math.floor(gx / scale), Math.floor(gy / scale), seed);
}

/* Aus Region und Raster wird die Geländeart der einzelnen Kachel. */
function cellTerrain(region, gx, gy, seed) {
  const ix = gx % MAP_REGION_COLS;
  const iy = gy % MAP_REGION_ROWS;
  const side = Math.floor(hash(region.id, 5, seed) * 4);
  const along = side % 2 === 0 ? iy : ix;
  const across = side % 2 === 0 ? ix : iy;

  switch (region.terrain) {
    case 1: { /* Wald: Lichtungen und dichter Kern */
      const clearing = coarse(gx, gy, 4, seed + 61);
      if (clearing < 0.12) return "gras";
      return "wald";
    }
    case 2: { /* Hügel: Felsrücken im Gras */
      if (hash(gx, gy, seed + 62) > 0.87) return "berg";
      return "huegel";
    }
    case 3: /* Gebirge */
      return "berg";
    case 4: { /* Küste: Wasserband, Sand, dahinter Wiese */
      if (across < 2) return "wasser";
      if (across < 5) return "sand";
      if (hash(gx, gy, seed + 63) > 0.9) return "sumpf";
      return coarse(gx, gy, 3, seed + 64) > 0.6 ? "acker" : "gras";
    }
    case 5: { /* Moor: Wasserlöcher in nassem Grund */
      const pool = coarse(gx, gy, 3, seed + 65);
      if (pool > 0.72) return "wasser";
      if (pool > 0.62) return "sumpf";
      return "sumpf";
    }
    default: { /* Ebene: Wiese mit bestellten Flecken */
      const field = coarse(gx, gy, 4, seed + 66);
      /* Äcker liegen in Flecken und fransen am Rand aus, statt Rechtecke zu bilden. */
      if (field > 0.70 && field < 0.82) {
        const fray = hash(gx, gy, seed + 68);
        if (fray > 0.3) return "acker";
      }
      return "gras";
    }
  }
}

function terrainAt(world, gx, gy) {
  if (gx < 0 || gy < 0) return null;
  const col = Math.floor(gx / MAP_REGION_COLS);
  const row = Math.floor(gy / MAP_REGION_ROWS);
  const region = world.regionGrid.get(`${col}:${row}`);
  if (!region) return null;
  return cellTerrain(region, gx, gy, world.seed);
}

function sprite(id) {
  const image = game.images.get(id);
  if (!image) return null;
  return image.frames[0].canvas;
}

/* Eine Kante der Kachel zur Seite `side` legen (0 = Nord, 1 = Ost, 2 = Süd, 3 = West). */
function drawEdge(ctx, canvas, x, y, side) {
  ctx.save();
  ctx.translate(x + MAP_CELL / 2, y + MAP_CELL / 2);
  ctx.rotate(SIDE_ANGLE[side]);
  ctx.drawImage(canvas, -MAP_CELL / 2, -MAP_CELL / 2, MAP_CELL, MAP_CELL);
  ctx.restore();
}

function drawBase(ctx, id, x, y) {
  const canvas = sprite(id);
  if (!canvas) {
    ctx.fillStyle = "#2b3a20";
    ctx.fillRect(x, y, MAP_CELL, MAP_CELL);
    return;
  }
  ctx.drawImage(canvas, x, y, MAP_CELL, MAP_CELL);
}

function buildGrid(regions) {
  const grid = new Map();
  for (const region of regions) grid.set(`${region.col}:${region.row}`, region);
  return grid;
}

/* Backt das Gelände der ganzen Karte in eine Fläche in Weltpunkten. */
export function bakeMapTerrain(seed, regions) {
  const key = `${seed}:${regions.map((region) => `${region.id}${region.terrain}`).join("")}`;
  if (cache && cache.key === key) return cache.canvas;

  const grid = buildGrid(regions);
  let cols = 1;
  let rows = 1;
  for (const region of grid.values()) {
    cols = Math.max(cols, region.col + 1);
    rows = Math.max(rows, region.row + 1);
  }
  const canvas = document.createElement("canvas");
  canvas.width = cols * MAP_REGION_W;
  canvas.height = rows * MAP_REGION_H;
  const ctx = canvas.getContext("2d");
  ctx.imageSmoothingEnabled = false;

  const settings = { seed, regionGrid: grid };
  for (let gy = 0; gy < rows * MAP_REGION_ROWS; gy++) {
    for (let gx = 0; gx < cols * MAP_REGION_COLS; gx++) {
      const terrain = terrainAt(settings, gx, gy);
      if (!terrain) continue;
      const x = gx * MAP_CELL;
      const y = gy * MAP_CELL;
      const variants = SETS[terrain];
      /* Variante je 2x2-Block: die Fläche bleibt ruhig, statt zu flirren. */
      const roll = coarse(gx, gy, 3, seed + 71);
      const pick = variants[Math.floor(roll * variants.length) % variants.length];
      const wet = terrain === "wasser";
      const nearLand = wet && SIDE_OFFSET.some(([dx, dy]) => {
        const other = terrainAt(settings, gx + dx, gy + dy);
        return other && other !== "wasser";
      });
      drawBase(ctx, nearLand ? "karte-wasser-ufer" : pick, x, y);

      for (let side = 0; side < 4; side++) {
        const [dx, dy] = SIDE_OFFSET[side];
        const other = terrainAt(settings, gx + dx, gy + dy);
        if (!other || other === terrain) continue;
        const mine = RANK[terrain] ?? 1;
        const theirs = RANK[other] ?? 1;
        /* Am Wasser liegt immer der Ufersaum: Land bekommt Sand und Kies,
           Wasser bekommt Schaum. Sonst zöge jede Fläche ihre eigene Kante. */
        let edgeId = null;
        if (other === "wasser" && terrain !== "wasser") edgeId = "karte-ufersaum";
        else if (terrain === "wasser" && other !== "wasser") edgeId = "karte-wassersaum";
        else if (mine > theirs) edgeId = EDGE[terrain];
        const edge = edgeId ? sprite(edgeId) : null;
        if (edge) drawEdge(ctx, edge, x, y, side);
      }
    }
  }
  cache = { key, canvas, grid };
  return canvas;
}

/* Nur für Prüfhaken: welche Kachel liegt an dieser Stelle? */
export function terrainCodeAt(gx, gy) {
  if (!cache) return null;
  const regions = (game.state && game.state.world && game.state.world.regions) || [];
  return terrainAt({ seed: game.seed, regionGrid: cache.grid }, gx, gy) || null;
}
