/* Nahzoom: der Boden bekommt Struktur.
   Die gebackene Fläche ist für die weite Sicht richtig — dort würde Detail nur
   flimmern. Erst ab der doppelten Sicht lohnt es: dann liegen Grashalme, Erdkrume
   und Kiesel auf dem Feld. Die Lage kommt aus Seed und Feldposition, nicht aus
   Zufall zur Laufzeit; dieselbe Welt zeigt dieselben Halme. */
import { game, TILE, VIEW } from "./state.js";
import { hash } from "./pixel-kit.js";

/* Was auf welchem Boden liegt: Farbe und Form, in **Bildpunkten**. Ein Halm ist
   schmal und hoch, eine Scholle breit und flach, ein Kiesel klein und rund.
   Bildpunkte, nicht Felder: sonst wächst das Detail mit dem Zoom zum Balken. */
const GROUND = {
  grass: { marks: 3, tones: ["#3d5c2f", "#547a3b"], w: 1.1, h: 4.2 },
  "grass-tuft": { marks: 4, tones: ["#42642f", "#5d8340"], w: 1.1, h: 6 },
  "grass-dry": { marks: 3, tones: ["#8a8046", "#a3965a"], w: 1.1, h: 3.6 },
  "forest-floor": { marks: 3, tones: ["#33402a", "#5b4630"], w: 2.6, h: 1.4 },
  sand: { marks: 2, tones: ["#c9b784", "#d9c99c"], w: 1.6, h: 1.3 },
  "soil-fertile": { marks: 3, tones: ["#6b4a2e", "#7f5c3a"], w: 2.8, h: 1.6 },
  "clear-ground": { marks: 3, tones: ["#6b4a2e", "#8a6a44"], w: 2.6, h: 1.5 },
  mud: { marks: 3, tones: ["#4a3a28", "#5e4a33"], w: 2.8, h: 1.4 },
  "stone-floor": { marks: 2, tones: ["#7a7b72", "#585a52"], w: 1.6, h: 1.3 },
  "road-h": { marks: 3, tones: ["#7a5a38", "#8f6d45"], w: 2.4, h: 1.4 },
  "road-v": { marks: 3, tones: ["#7a5a38", "#8f6d45"], w: 2.4, h: 1.4 },
  "road-cross": { marks: 3, tones: ["#7a5a38", "#8f6d45"], w: 2.4, h: 1.4 },
};

/* Unter Räumen liegt kein Boden: dort hat das Haus ihn gedeckt. */
function coveredTiles() {
  const covered = new Set();
  for (const room of (game.state && game.state.rooms) || []) {
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) covered.add(`${room.col + x}:${room.row + y}`);
    }
  }
  return covered;
}

export function drawGroundDetail(ctx) {
  if (VIEW.zoom < 2 || !game.world) return;
  const cam = game.camera;
  const terrain = game.world.look.terrain;
  const cols = game.world.cols;
  const rows = game.world.rows;
  const fromCol = Math.max(0, Math.floor(cam.x / TILE));
  const toCol = Math.min(cols - 1, Math.floor((cam.x + VIEW.w) / TILE));
  const fromRow = Math.max(0, Math.floor(cam.y / TILE));
  const toRow = Math.min(rows - 1, Math.floor((cam.y + VIEW.h) / TILE));
  const covered = coveredTiles();
  const unit = 1 / VIEW.zoom;
  for (let row = fromRow; row <= toRow; row++) {
    for (let col = fromCol; col <= toCol; col++) {
      if (covered.has(`${col}:${row}`)) continue;
      const ground = GROUND[terrain[row][col]];
      if (!ground) continue;
      for (let index = 0; index < ground.marks; index++) {
        const pick = hash(col * 3 + index, row * 5 + index, game.seed + 71 + index);
        const across = hash(col + index, row * 2, game.seed + 91);
        if (pick > 0.72) continue;
        const x = (col + 0.12 + across * 0.72) * TILE - cam.x;
        const y = (row + 0.3 + pick * 0.9) * TILE - cam.y;
        ctx.fillStyle = ground.tones[index % ground.tones.length];
        ctx.fillRect(x, y, ground.w * unit, ground.h * unit);
      }
    }
  }
}
