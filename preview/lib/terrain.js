/* Gelände der Region: Welt aus Kernstand und Seed, einmal gebacken.
   Reine Darstellung; die Zahlen kommen aus dem Kern. */
import { game, TILE, SITE_DRAWING, SPAN, SOLID, LAYOUT } from "./state.js";
import { paint, frameOf } from "./scene.js";
import { generateLook, CELL } from "./world-look.js";
import { hash } from "./pixel-kit.js";
import { drawRooms, drawRoofs, roofedRooms } from "./rooms.js";

export const WORLD_COLS = 128;   /* SIMCORE_REGION_FIELD_COLS */
export const WORLD_ROWS = 80;    /* SIMCORE_REGION_FIELD_ROWS */

/* ---------- Welt aus Kernstand plus Seed ---------- */
export function buildWorld(state) {
  /* Große Region: aus dem weiten Blick lässt sich bauen und planen. */
  const look = generateLook(game.seed, WORLD_COLS, WORLD_ROWS);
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

/* Streuung gegen die Kachelwiederholung: weiche Flecken über mehrere Felder,
   Grasbüschel und Fundstücke an freien Stellen. Alles aus dem Seed, damit das
   Bild beim Neuladen dasselbe bleibt. */
function scatterGround(ctx, world) {
  const soft = new Set(["grass", "grass-tuft", "grass-dry", "forest-floor", "mud"]);
  for (let y = 0; y < world.rows; y += 2) {
    for (let x = 0; x < world.cols; x += 2) {
      const roll = hash(x >> 1, y >> 1, game.seed + 41);
      const tone = roll < 0.34 ? "rgba(40,58,28,0.20)" : roll < 0.67 ? "rgba(140,150,90,0.10)" : null;
      if (!tone) continue;
      ctx.fillStyle = tone;
      ctx.fillRect(x * TILE, y * TILE, TILE * 2, TILE * 2);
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
      paint(ctx, world.look.terrain[y][x], x * TILE, y * TILE, 0, TILE / CELL, false);
    }
  }
  scatterGround(ctx, world);
  const props = world.look.props.slice().sort((a, b) => a.row - b.row || a.col - b.col);
  for (const prop of props) paint(ctx, prop.id, prop.col * TILE, prop.row * TILE, 0);

  /* Räume liegen über Gelände und Störsteinen: ein Haus deckt, was darunter war. */
  drawRooms(ctx, (game.state && game.state.rooms) || []);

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
