/* Gelände einer Region aus dem Seed. Reine Darstellung, kein Simulationszustand.
   Erzeugt nur Kennungen, die im Atlas liegen (assets/atlas).
   Formen wie bei einer Aufsichtskarte: zusammenhängende Wälder, Bergmassive,
   ein Bandfluss, ein Lagerplatz, der ins Gras ausfranst. */
import { hash } from "./pixel-kit.js";

export const CELL = 16;

const SEA = 0.34;
const PEAK = 0.72;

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
  return valueNoise(x, y, seed) * 0.55
    + valueNoise(x * 2.02, y * 2.02, seed + 17) * 0.28
    + valueNoise(x * 4.1, y * 4.1, seed + 29) * 0.17;
}

const inside = (cols, rows, x, y) => x >= 0 && y >= 0 && x < cols && y < rows;

/* Ein Fluss folgt dem Gefälle. Danach wird er auf zwei Kacheln verbreitert. */
function carveRiver(height, water, cols, rows, seed) {
  let start = null;
  for (let y = 1; y < rows - 1; y++) {
    for (let x = 1; x < cols - 1; x++) {
      if (height[y][x] < 0.58 || height[y][x] >= PEAK) continue;
      const roll = hash(x, y, seed);
      if (!start || roll > start.roll) start = { x, y, roll };
    }
  }
  if (!start) return;
  let { x, y } = start;
  const seen = new Set();
  const course = [];
  for (let step = 0; step < cols + rows + 28; step++) {
    if (!inside(cols, rows, x, y) || seen.has(y * cols + x)) break;
    seen.add(y * cols + x);
    course.push([x, y]);
    water[y][x] = true;
    let best = null;
    for (let dy = -1; dy <= 1; dy++) {
      for (let dx = -1; dx <= 1; dx++) {
        if (!dx && !dy) continue;
        const xx = x + dx;
        const yy = y + dy;
        if (!inside(cols, rows, xx, yy) || seen.has(yy * cols + xx)) continue;
        const h = height[yy][xx];
        if (!best || h < best.h) best = { x: xx, y: yy, h };
      }
    }
    if (!best || best.h > height[y][x] + 0.035) break;
    x = best.x;
    y = best.y;
  }
  for (let i = 0; i < course.length; i++) {
    const [cx, cy] = course[i];
    const prev = course[Math.max(0, i - 1)];
    const next = course[Math.min(course.length - 1, i + 1)];
    const dx = next[0] - prev[0];
    const dy = next[1] - prev[1];
    const side = Math.abs(dx) >= Math.abs(dy) ? [0, 1] : [1, 0];
    const sign = hash(cx, cy, seed + 3) < 0.5 ? 1 : -1;
    const sx = cx + side[0] * sign;
    const sy = cy + side[1] * sign;
    if (inside(cols, rows, sx, sy) && height[sy][sx] < PEAK) water[sy][sx] = true;
  }
}

/* Uferkachel nach der Seite, an der das Wasser liegt. Der Name nennt das Land. */
function shoreFor(dirs) {
  const key = ["n", "e", "s", "w"].filter((dir) => dirs.includes(dir)).join("");
  const corner = { ne: "shore-corner-sw", se: "shore-corner-nw", sw: "shore-corner-ne", nw: "shore-corner-se" };
  if (corner[key]) return corner[key];
  if (key.length === 1) return { n: "shore-s", s: "shore-n", e: "shore-w", w: "shore-e" }[key];
  if (dirs.includes("n") && dirs.includes("s")) return dirs.includes("e") ? "shore-w" : "shore-e";
  if (dirs.includes("e") && dirs.includes("w")) return dirs.includes("n") ? "shore-s" : "shore-n";
  return dirs.includes("n") ? "shore-s" : dirs.includes("s") ? "shore-n" : dirs.includes("e") ? "shore-w" : "shore-e";
}

/* Klippe nur am Rand des Massivs. Im Inneren bleibt der Fels als Berg. */
function cliffFor(height, x, y, cols, rows) {
  const here = height[y][x];
  let best = null;
  for (const [dir, dx, dy] of [["s", 0, 1], ["w", -1, 0], ["n", 0, -1], ["e", 1, 0]]) {
    if (!inside(cols, rows, x + dx, y + dy)) continue;
    const there = height[y + dy][x + dx];
    if (there >= PEAK) continue;
    const drop = here - there;
    if (!best || drop > best.drop) best = { dir, drop };
  }
  if (!best || best.drop < 0.045) return "mountain";
  return `cliff-${best.dir}`;
}

const SOFT = new Set(["grass", "grass-tuft", "grass-dry", "sand"]);

function smoothSoft(terrain, cols, rows) {
  const next = terrain.map((row) => row.slice());
  for (let pass = 0; pass < 2; pass++) {
    for (let y = 1; y < rows - 1; y++) {
      for (let x = 1; x < cols - 1; x++) {
        if (!SOFT.has(terrain[y][x])) continue;
        const count = {};
        for (let dy = -1; dy <= 1; dy++) {
          for (let dx = -1; dx <= 1; dx++) {
            const id = terrain[y + dy][x + dx];
            if (!SOFT.has(id)) continue;
            count[id] = (count[id] || 0) + 1;
          }
        }
        let best = terrain[y][x];
        let n = 0;
        for (const [id, c] of Object.entries(count)) {
          if (c > n) { best = id; n = c; }
        }
        if (n >= 5) next[y][x] = best;
      }
    }
    for (let y = 0; y < rows; y++) terrain[y] = next[y].slice();
  }
}

export function generateLook(seed, cols, rows) {
  const height = [];
  const moist = [];
  for (let y = 0; y < rows; y++) {
    height[y] = [];
    moist[y] = [];
    for (let x = 0; x < cols; x++) {
      const warp = fbm(x * 0.055, y * 0.055, seed);
      const warp2 = fbm(x * 0.055 + 8, y * 0.055, seed + 90);
      const wx = x + (warp - 0.5) * 10;
      const wy = y + (warp2 - 0.5) * 10;
      height[y][x] = fbm(wx * 0.085, wy * 0.085, seed + 3);
      moist[y][x] = fbm(x * 0.09 + 20, y * 0.09, seed + 11);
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
        const deep = !river[y][x] && height[y][x] < SEA - 0.07
          && wet(x - 1, y) && wet(x + 1, y) && wet(x, y - 1) && wet(x, y + 1);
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
      if (moist[y][x] > 0.54 && height[y][x] < PEAK - 0.04) terrain[y][x] = "forest-floor";
      else if (moist[y][x] < 0.3) terrain[y][x] = "grass-dry";
      else if (height[y][x] < SEA + 0.045) terrain[y][x] = "sand";
      else terrain[y][x] = "grass";
    }
  }
  smoothSoft(terrain, cols, rows);

  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      if (terrain[y][x] !== "grass") continue;
      const patch = fbm(x * 0.35, y * 0.35, seed + 4);
      if (patch > 0.62) terrain[y][x] = "grass-tuft";
    }
  }

  /* Siedlungsplatz: trockene Fläche mit Wasser in der Nähe, nicht mitten im Wald. */
  let spot = null;
  for (let y = 3; y < rows - 7; y++) {
    for (let x = 3; x < cols - 10; x++) {
      const h = height[y][x];
      if (h < 0.42 || h > 0.66 || wet(x, y)) continue;
      let dry = true;
      let waterDist = 99;
      let woods = 0;
      for (let dy = -1; dy <= 6 && dry; dy++) {
        for (let dx = -2; dx <= 9; dx++) {
          if (!inside(cols, rows, x + dx, y + dy) || wet(x + dx, y + dy)) { dry = false; break; }
          if (terrain[y + dy][x + dx] === "forest-floor") woods++;
        }
      }
      if (!dry || woods > 22) continue;
      for (let dy = -8; dy <= 10; dy++) {
        for (let dx = -8; dx <= 14; dx++) {
          if (!wet(x + dx, y + dy)) continue;
          const dist = Math.abs(dx) + Math.abs(dy);
          if (dist < waterDist) waterDist = dist;
        }
      }
      if (waterDist < 4 || waterDist > 14) continue;
      const roll = hash(x, y, seed + 7);
      const score = roll - woods * 0.008 - Math.abs(waterDist - 7) * 0.02;
      if (!spot || score > spot.score) spot = { x, y, score };
    }
  }
  if (!spot) spot = { x: Math.floor(cols / 2) - 5, y: Math.floor(rows / 2) - 3, score: 0 };

  const blocked = Array.from({ length: rows }, () => Array(cols).fill(false));
  const flat = new Set(["grass", "grass-tuft", "grass-dry", "forest-floor", "sand", "clear-ground", "soil-fertile", "stone-floor", "mud"]);
  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      if (!flat.has(terrain[y][x])) blocked[y][x] = true;
    }
  }

  const stamp = (x, y, ground, open) => {
    if (!inside(cols, rows, x, y) || wet(x, y)) return;
    terrain[y][x] = ground;
    if (open) blocked[y][x] = false;
  };

  /* Hof klein und ausgefressen. Der Rest der Lichtung bleibt Wiese, damit kein braunes Rechteck entsteht. */
  const yard = [
    [1, 1, 3, 2],
    [4, 2, 2, 2],
  ];
  for (const [ox, oy, w, h] of yard) {
    for (let yy = 0; yy < h; yy++) {
      for (let xx = 0; xx < w; xx++) stamp(spot.x + ox + xx, spot.y + oy + yy, "clear-ground", true);
    }
  }
  const cx = spot.x + 3.2;
  const cy = spot.y + 2.2;
  for (let y = spot.y - 2; y <= spot.y + 6; y++) {
    for (let x = spot.x - 3; x <= spot.x + 10; x++) {
      if (!inside(cols, rows, x, y) || wet(x, y)) continue;
      const dx = (x - cx) / 5.6;
      const dy = (y - cy) / 3.8;
      const d = dx * dx + dy * dy;
      if (d > 1.05) continue;
      blocked[y][x] = false;
      if (terrain[y][x] === "clear-ground") continue;
      const fringe = hash(x, y, seed + 21);
      if (d < 0.28 && fringe < 0.4) terrain[y][x] = "soil-fertile";
      else if (terrain[y][x] === "forest-floor" || terrain[y][x] === "grass-dry") {
        terrain[y][x] = fringe < 0.25 ? "grass-tuft" : "grass";
      }
    }
  }

  /* Weg vom Hof zum nächsten Wasser. Quer und längs bleiben unterscheidbar. */
  let goal = null;
  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      if (!wet(x, y)) continue;
      const d = Math.abs(x - (spot.x + 4)) + Math.abs(y - (spot.y + 4));
      if (!goal || d < goal.d) goal = { x, y, d };
    }
  }
  if (goal) {
    let x = spot.x + 4;
    let y = spot.y + 4;
    let axis = "";
    for (let step = 0; step < cols + rows; step++) {
      if (wet(x, y)) { terrain[y][x] = "ford"; blocked[y][x] = false; break; }
      const nx = x + Math.sign(goal.x - x);
      const ny = y + (nx === x ? Math.sign(goal.y - y) : 0);
      const nextAxis = ny !== y ? "v" : "h";
      if (axis && axis !== nextAxis && terrain[y][x] !== "clear-ground") terrain[y][x] = "road-cross";
      else if (terrain[y][x] !== "clear-ground") terrain[y][x] = nextAxis === "v" ? "road-v" : "road-h";
      blocked[y][x] = false;
      axis = nextAxis;
      if (nx === goal.x && ny === goal.y) {
        if (inside(cols, rows, nx, ny) && wet(nx, ny)) {
          terrain[ny][nx] = "ford";
          blocked[ny][nx] = false;
        }
        break;
      }
      x = nx;
      y = ny;
      if (!inside(cols, rows, x, y)) break;
    }
  }

  /* Streuung: Wälder in Horsten, Büsche am Saum, Schilf am Ufer. Keine zweite Ressource. */
  const props = [];
  const taken = (x, y) => props.some((prop) => prop.col === x && prop.row === y);
  for (let y = 0; y < rows; y++) {
    for (let x = 0; x < cols; x++) {
      const ground = terrain[y][x];
      if (ground.startsWith("road") || ground === "ford" || ground === "clear-ground" || ground === "soil-fertile") continue;
      if (blocked[y][x] && ground !== "mountain" && !ground.startsWith("cliff")) continue;
      const roll = hash(x, y, seed + 15);
      const near = Math.abs(x - spot.x - 3) < 7 && Math.abs(y - spot.y - 2) < 5;
      let woodNeighbors = 0;
      for (let dy = -1; dy <= 1; dy++) {
        for (let dx = -1; dx <= 1; dx++) {
          if (inside(cols, rows, x + dx, y + dy) && terrain[y + dy][x + dx] === "forest-floor") woodNeighbors++;
        }
      }
      if (ground === "forest-floor" && !near) {
        const thick = 0.34 + Math.min(woodNeighbors, 6) * 0.04;
        if (roll < thick) {
          const kind = height[y][x] > 0.6 ? "tree-pine" : roll < 0.04 ? "tree-bare" : "tree";
          props.push({ id: kind, col: x, row: y, solid: true });
          blocked[y][x] = true;
        }
      } else if (ground.startsWith("shore") && roll < 0.16) {
        props.push({ id: "reed", col: x, row: y, solid: false });
      } else if ((ground === "grass" || ground === "grass-tuft") && !near && woodNeighbors > 0 && roll < 0.2) {
        props.push({ id: roll < 0.07 ? "bush-berry" : "bush", col: x, row: y, solid: false });
      } else if (ground === "grass-dry" && !near && roll < 0.03) {
        props.push({ id: "bush", col: x, row: y, solid: false });
      } else if ((ground === "mountain" || ground.startsWith("cliff")) && roll < 0.07) {
        props.push({ id: roll < 0.02 ? "ore-node" : "stone-scatter", col: x, row: y, solid: true });
      } else if (ground === "sand" && roll < 0.04 && !taken(x, y)) {
        props.push({ id: "stone-scatter", col: x, row: y, solid: false });
      }
    }
  }

  return { seed, cols, rows, terrain, props, blocked, spot };
}
