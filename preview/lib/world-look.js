/* Gelände einer Region aus dem Seed. Reine Darstellung, kein Simulationszustand.
   Erzeugt nur Kennungen, die im Atlas liegen (assets/atlas). */
import { hash } from "./pixel-kit.js";

export const CELL = 16;

const SEA = 0.34;   /* darunter Wasser */
const PEAK = 0.74;  /* darüber Berg, mit Abbruchkante */

function valueNoise(x, y, seed) {
  const x0 = Math.floor(x);
  const y0 = Math.floor(y);
  const tx = x - x0;
  const ty = y - y0;
  const sx = tx * tx * (3 - 2 * tx);
  const sy = ty * ty * (3 - 2 * ty);
  const n00 = hash(x0, y0, seed);
  const n10 = hash(x0 + 1, y0, seed);
  const n01 = hash(x0, y0 + 1, seed);
  const n11 = hash(x0 + 1, y0 + 1, seed);
  return n00 * (1 - sx) * (1 - sy) + n10 * sx * (1 - sy) + n01 * (1 - sx) * sy + n11 * sx * sy;
}

function fbm(x, y, seed) {
  return valueNoise(x, y, seed) * 0.56
    + valueNoise(x * 2.05, y * 2.05, seed + 17) * 0.28
    + valueNoise(x * 4.2, y * 4.2, seed + 29) * 0.16;
}

const inside = (cols, rows, x, y) => x >= 0 && y >= 0 && x < cols && y < rows;

/* Ein Fluss folgt dem Gefälle, bis er ins Wasser trifft. */
function carveRiver(height, water, cols, rows, seed) {
  let start = null;
  for (let y = 1; y < rows - 1; y++) {
    for (let x = 1; x < cols - 1; x++) {
      if (height[y][x] < 0.66) continue;
      const roll = hash(x, y, seed);
      if (!start || roll > start.roll) start = { x, y, roll };
    }
  }
  if (!start) return;
  let { x, y } = start;
  const seen = new Set();
  for (let step = 0; step < cols + rows + 24; step++) {
    if (!inside(cols, rows, x, y) || seen.has(y * cols + x)) break;
    seen.add(y * cols + x);
    water[y][x] = true;
    let best = null;
    for (let dy = -1; dy <= 1; dy++) {
      for (let dx = -1; dx <= 1; dx++) {
        if (!dx && !dy) continue;
        const xx = x + dx;
        const yy = y + dy;
        if (!inside(cols, rows, xx, yy) || seen.has(yy * cols + xx)) continue;
        if (!best || height[yy][xx] < best.h) best = { x: xx, y: yy, h: height[yy][xx] };
      }
    }
    if (!best || best.h > height[y][x] + 0.02) break;
    x = best.x;
    y = best.y;
  }
}

/* Uferkachel nach der Seite, an der das Wasser liegt. */
function shoreFor(dirs) {
  const key = ["n", "e", "s", "w"].filter((dir) => dirs.includes(dir)).join("");
  const corner = { ne: "shore-corner-sw", se: "shore-corner-nw", sw: "shore-corner-ne", nw: "shore-corner-se" };
  if (corner[key]) return corner[key];
  if (key.length === 1) return { n: "shore-s", s: "shore-n", e: "shore-w", w: "shore-e" }[key];
  return dirs.includes("n") ? "shore-s" : dirs.includes("s") ? "shore-n" : dirs.includes("e") ? "shore-w" : "shore-e";
}

/* Kante, an der das Gelände am stärksten abfällt. */
function cliffFor(height, x, y, cols, rows) {
  const here = height[y][x];
  let best = null;
  for (const [dir, dx, dy] of [["s", 0, 1], ["w", -1, 0], ["n", 0, -1], ["e", 1, 0]]) {
    if (!inside(cols, rows, x + dx, y + dy)) continue;
    const drop = here - height[y + dy][x + dx];
    if (!best || drop > best.drop) best = { dir, drop };
  }
  if (!best || best.drop < 0.07) return "mountain";
  return `cliff-${best.dir}`;
}

export function generateLook(seed, cols, rows) {
  const height = [];
  const moist = [];
  for (let y = 0; y < rows; y++) {
    height[y] = [];
    moist[y] = [];
    for (let x = 0; x < cols; x++) {
      const warp = fbm(x * 0.07, y * 0.07, seed);
      const warp2 = fbm(x * 0.07 + 8, y * 0.07, seed + 90);
      const wx = x + (warp - 0.5) * 9;
      const wy = y + (warp2 - 0.5) * 9;
      height[y][x] = fbm(wx * 0.1, wy * 0.1, seed + 3);
      moist[y][x] = fbm(x * 0.13 + 30, y * 0.13, seed + 11);
    }
  }
  const river = Array.from({ length: rows }, () => Array(cols).fill(false));
  carveRiver(height, river, cols, rows, seed + 200);
  carveRiver(height, river, cols, rows, seed + 260);

  const wet = (x, y) => inside(cols, rows, x, y) && (river[y][x] || height[y][x] < SEA);
  const terrain = Array.from({ length: rows }, () => Array(cols).fill("grass"));

  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      if (wet(x, y)) {
        const deep = !river[y][x] && height[y][x] < SEA - 0.06;
        terrain[y][x] = deep ? "water-deep" : "water-shallow";
        continue;
      }
      const dirs = [];
      if (wet(x, y - 1)) dirs.push("n");
      if (wet(x + 1, y)) dirs.push("e");
      if (wet(x, y + 1)) dirs.push("s");
      if (wet(x - 1, y)) dirs.push("w");
      if (dirs.length) { terrain[y][x] = shoreFor(dirs); continue; }
      if (height[y][x] >= PEAK) { terrain[y][x] = cliffFor(height, x, y, cols, rows); continue; }
      if (moist[y][x] > 0.58) terrain[y][x] = "forest-floor";
      else if (moist[y][x] < 0.34) terrain[y][x] = "grass-dry";
      else if (height[y][x] < SEA + 0.05) terrain[y][x] = "sand";
      else terrain[y][x] = hash(x, y, seed + 4) < 0.18 ? "grass-tuft" : "grass";
    }
  }

  /* Siedlungsplatz: trockene Fläche mit Wasser in der Nähe. */
  let spot = null;
  for (let y = 4; y < rows - 6; y++) {
    for (let x = 3; x < cols - 9; x++) {
      const h = height[y][x];
      if (h < 0.46 || h > 0.68 || wet(x, y) || height[y][x] >= PEAK) continue;
      let dry = true;
      let water = false;
      for (let dy = -2; dy <= 5 && dry; dy++) {
        for (let dx = -2; dx <= 9; dx++) {
          if (!inside(cols, rows, x + dx, y + dy) || wet(x + dx, y + dy)) { dry = false; break; }
        }
      }
      if (!dry) continue;
      for (let dy = -6; dy <= 8 && !water; dy++) {
        for (let dx = -6; dx <= 12; dx++) {
          if (wet(x + dx, y + dy)) { water = true; break; }
        }
      }
      if (!water) continue;
      const roll = hash(x, y, seed + 7);
      if (!spot || roll > spot.roll || Math.abs(y - rows / 2) < Math.abs(spot.y - rows / 2)) {
        spot = { x, y, roll };
      }
    }
  }
  if (!spot) spot = { x: Math.floor(cols / 2) - 5, y: Math.floor(rows / 2) - 3, roll: 0 };

  const blocked = Array.from({ length: rows }, () => Array(cols).fill(false));
  const flat = new Set(["grass", "grass-tuft", "grass-dry", "forest-floor", "sand", "clear-ground", "soil-fertile", "stone-floor"]);
  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      if (!flat.has(terrain[y][x])) blocked[y][x] = true;
    }
  }

  const clear = (x, y, w, h, ground) => {
    for (let yy = 0; yy < h; yy++) {
      for (let xx = 0; xx < w; xx++) {
        if (!inside(cols, rows, x + xx, y + yy) || wet(x + xx, y + yy)) continue;
        terrain[y + yy][x + xx] = ground;
        blocked[y + yy][x + xx] = false;
      }
    }
  };
  clear(spot.x - 1, spot.y - 1, 9, 5, "clear-ground");

  /* Weg vom Platz zum nächsten Wasser: er macht das Gelände begehbar. */
  let goal = null;
  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      if (!wet(x, y)) continue;
      const d = Math.abs(x - spot.x) + Math.abs(y - spot.y);
      if (!goal || d < goal.d) goal = { x, y, d };
    }
  }
  if (goal) {
    let x = spot.x + 4;
    let y = spot.y + 3;
    for (let step = 0; step < cols + rows; step++) {
      if (x === goal.x && y === goal.y) break;
      if (x < goal.x) x++;
      else if (x > goal.x) x--;
      else if (y < goal.y) y++;
      else if (y > goal.y) y--;
      if (!inside(cols, rows, x, y)) break;
      if (wet(x, y)) { terrain[y][x] = "ford"; blocked[y][x] = false; break; }
      const prevY = y;
      terrain[y][x] = prevY !== y ? "road-v" : "road-h";
      blocked[y][x] = false;
    }
  }

  /* Streuung: nur Zierde, keine zweite Ressource. Feste Stücke blockieren den Weg. */
  const props = [];
  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      if (blocked[y][x]) continue;
      const ground = terrain[y][x];
      const roll = hash(x, y, seed + 15);
      const near = Math.abs(x - spot.x) < 8 && Math.abs(y - spot.y) < 6;
      if (ground === "forest-floor" && roll < 0.55) {
        const kind = height[y][x] > 0.62 ? "tree-pine" : roll < 0.06 ? "tree-bare" : "tree";
        props.push({ id: kind, col: x, row: y, solid: true });
      } else if (ground.startsWith("shore") && roll < 0.2) {
        props.push({ id: "reed", col: x, row: y, solid: false });
      } else if (ground === "grass" && !near && roll < 0.035) {
        props.push({ id: roll < 0.012 ? "bush-berry" : "bush", col: x, row: y, solid: false });
      } else if ((ground === "grass-dry" || ground === "mountain" || ground.startsWith("cliff")) && !near && roll < 0.05) {
        props.push({ id: "stone-scatter", col: x, row: y, solid: true });
      } else if ((ground === "mountain" || ground.startsWith("cliff")) && roll < 0.03) {
        props.push({ id: "ore-node", col: x, row: y, solid: true });
      }
    }
  }

  return { seed, cols, rows, terrain, props, blocked, spot };
}
