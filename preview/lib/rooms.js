/* Räume der Siedlung: gezeichnete Bausteine aus dem Atlas auf dem Bauraster.
   Die Darstellung setzt die Kacheln zusammen; belegt und bezahlt wird im Kern.
   Wände liegen als Bänder auf den Außenkanten des ganzen Komplexes, deshalb
   schließt ein Gebäude ohne Fuge an das nächste an. */
import { game, TILE, VIEW, CONTROL_COLOR } from "./state.js";

export const ART = {
  wallN: "raum-wand-n",
  wallS: "raum-wand-s",
  wallW: "raum-wand-w",
  wallE: "raum-wand-e",
  post: "raum-wand-ecke",
  floor: "raum-boden",
  stoneFloor: "raum-boden-stein",
  door: "raum-tuer",
  bed: "raum-bett",
  anvil: "raum-amboss",
  crate: "raum-kiste",
  fence: "raum-zaun",
  path: "raum-weg",
  shoulder: "raum-weg-saum",
  scaffold: "raum-geruest",
  select: "raum-auswahl",
  occupied: "raum-belegt",
  soil: "karte-acker-1",
  soilAlt: "karte-acker-2",
};

const PROP = {
  house: [ART.bed],
  workshop: [ART.anvil],
  storage: [ART.crate, ART.crate],
};

const key = (x, y) => `${x},${y}`;

/* Eine Kachel auf ein Feld setzen. rotate dreht um die Feldmitte, damit
   Kantenbänder und Zaun für alle vier Seiten aus derselben Zeichnung kommen. */
export function paintCell(ctx, id, x, y, rotate = 0, alpha = 1) {
  const sprite = game.images.get(id);
  if (!sprite) return;
  const canvas = sprite.frames[0].canvas;
  if (alpha !== 1) ctx.globalAlpha = alpha;
  if (!rotate) {
    ctx.drawImage(canvas, x, y, TILE, TILE);
  } else {
    ctx.save();
    ctx.translate(x + TILE / 2, y + TILE / 2);
    ctx.rotate((rotate * Math.PI) / 2);
    ctx.drawImage(canvas, -TILE / 2, -TILE / 2, TILE, TILE);
    ctx.restore();
  }
  if (alpha !== 1) ctx.globalAlpha = 1;
}

export function roomAt(rooms, col, row) {
  for (const room of rooms) {
    if (col >= room.col && col < room.col + room.w
      && row >= room.row && row < room.row + room.h) return room;
  }
  return null;
}

export function roomSignature(rooms) {
  return rooms.map((room) => `${room.id}:${room.type}:${room.col}:${room.row}`).join("|");
}

function compoundCells(rooms) {
  const cells = new Set();
  for (const room of rooms) {
    if (room.type === "road") continue;
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) cells.add(key(room.col + x, room.row + y));
    }
  }
  return cells;
}

function roadCells(rooms) {
  const cells = new Set();
  for (const room of rooms) {
    if (room.type !== "road") continue;
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) cells.add(key(room.col + x, room.row + y));
    }
  }
  return cells;
}

/* Ein Raum: Boden über die ganze Fläche, Wände nur nach außen, Einrichtung
   im Inneren. Acker bekommt Zaun statt Wand und Furchen im Inneren. */
function drawRoom(ctx, room, compound, roads) {
  const x0 = room.col * TILE;
  const y0 = room.row * TILE;

  if (room.type === "road") {
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) {
        const gx = room.col + x;
        const gy = room.row + y;
        paintCell(ctx, ART.path, (gx) * TILE, (gy) * TILE);
        const sides = [[0, -1, 0], [1, 0, 1], [0, 1, 2], [-1, 0, 3]];
        for (const [dx, dy, rotate] of sides) {
          const nk = key(gx + dx, gy + dy);
          if (roads.has(nk) || compound.has(nk)) continue;
          paintCell(ctx, ART.shoulder, gx * TILE, gy * TILE, rotate);
        }
      }
    }
    return;
  }

  if (room.type === "field") {
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) {
        const id = (x + y) % 2 ? ART.soilAlt : ART.soil;
        paintCell(ctx, id, (room.col + x) * TILE, (room.row + y) * TILE);
      }
    }
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) {
        const edgeY = y === 0 || y === room.h - 1;
        const edgeX = x === 0 || x === room.w - 1;
        if (!edgeX && !edgeY) continue;
        paintCell(ctx, ART.fence, (room.col + x) * TILE, (room.row + y) * TILE, edgeX && !edgeY ? 1 : 0);
      }
    }
    return;
  }

  /* Jede Raumart hat ihren eigenen Boden: Wohnen Diele, Arbeiten Stein. */
  const floor = room.type === "workshop" ? ART.stoneFloor : ART.floor;
  for (let y = 0; y < room.h; y++) {
    for (let x = 0; x < room.w; x++) {
      paintCell(ctx, floor, (room.col + x) * TILE, (room.row + y) * TILE);
    }
  }

  const doorX = room.col + Math.floor(room.w / 2);
  for (let y = 0; y < room.h; y++) {
    for (let x = 0; x < room.w; x++) {
      const gx = room.col + x;
      const gy = room.row + y;
      const px = gx * TILE;
      const py = gy * TILE;
      const openN = !compound.has(key(gx, gy - 1));
      const openS = !compound.has(key(gx, gy + 1));
      const openW = !compound.has(key(gx - 1, gy));
      const openE = !compound.has(key(gx + 1, gy));
      if (openN) paintCell(ctx, ART.wallN, px, py);
      if (openS) {
        paintCell(ctx, gy === room.row + room.h - 1 && gx === doorX ? ART.door : ART.wallS, px, py);
      }
      if (openW) paintCell(ctx, ART.wallW, px, py);
      if (openE) paintCell(ctx, ART.wallE, px, py);
      if (openN && openW) paintCell(ctx, ART.post, px, py, 0);
      if (openN && openE) paintCell(ctx, ART.post, px, py, 1);
      if (openS && openE) paintCell(ctx, ART.post, px, py, 2);
      if (openS && openW) paintCell(ctx, ART.post, px, py, 3);
    }
  }

  /* Einrichtung: innen, ein Feld je Teil, damit der Raum bewohnt wirkt. */
  const inner = [];
  for (let y = 1; y < room.h - 1; y++) {
    for (let x = 1; x < room.w - 1; x++) inner.push([x, y]);
  }
  const props = PROP[room.type] || [];
  props.forEach((id, index) => {
    const spot = inner[index % Math.max(1, inner.length)];
    if (!spot) return;
    paintCell(ctx, id, (room.col + spot[0]) * TILE, (room.row + spot[1]) * TILE);
  });
}

/* Hoheitsrand: die Siedlung liegt in der Farbe der Macht, der die Region
   gehört. Nur ein Rand, die Kacheln darunter bleiben sichtbar. */
function drawOwnership(ctx, rooms) {
  const world = game.state && game.state.world;
  if (!world || !world.regions) return;
  const home = world.regions.find((region) => region.id === world.home);
  const color = home && CONTROL_COLOR[home.faction];
  if (!color) return;
  let minCol = Infinity;
  let minRow = Infinity;
  let maxCol = -Infinity;
  let maxRow = -Infinity;
  for (const room of rooms) {
    minCol = Math.min(minCol, room.col);
    minRow = Math.min(minRow, room.row);
    maxCol = Math.max(maxCol, room.col + room.w);
    maxRow = Math.max(maxRow, room.row + room.h);
  }
  const pad = 6;
  ctx.save();
  ctx.strokeStyle = color;
  ctx.globalAlpha = 0.85;
  ctx.lineWidth = 5;
  ctx.strokeRect(minCol * TILE - pad, minRow * TILE - pad,
    (maxCol - minCol) * TILE + pad * 2, (maxRow - minRow) * TILE + pad * 2);
  ctx.restore();
}

export function drawRooms(ctx, rooms) {
  if (!rooms || !rooms.length) return;
  const compound = compoundCells(rooms);
  const roads = roadCells(rooms);
  const ordered = [...rooms].sort((a, b) => a.row - b.row || a.col - b.col);
  for (const room of ordered) drawRoom(ctx, room, compound, roads);
  drawOwnership(ctx, rooms);
}

/* ---------- Platzieren: Raster, Prüfung, Vorschau ---------- */

export function cellsOf(type, col, row, span) {
  const cells = [];
  for (let y = 0; y < span[1]; y++) {
    for (let x = 0; x < span[0]; x++) cells.push([col + x, row + y]);
  }
  return cells;
}

/* Vorprüfung für die Anzeige. Der Kern entscheidet endgültig: er kennt das
   Gelände nicht, wohl aber Belegung, Grenzen und Vorrat. */
export function placementProblem(world, rooms, type, col, row, span) {
  if (!world) return "Noch keine Welt.";
  for (const [x, y] of cellsOf(type, col, row, span)) {
    if (x < 0 || y < 0 || x >= world.cols || y >= world.rows) return "Außerhalb der Region.";
    if (world.blocked[y][x]) return "Dort ist Wasser, Fels oder Wald.";
    if (roomAt(rooms, x, y)) return "Dieses Feld ist schon belegt.";
  }
  return null;
}

export function drawBuildOverlay(ctx, cam) {
  const build = game.build;
  if (!build || !build.type || game.mode === "map") return;
  const rooms = (game.state && game.state.rooms) || [];
  const span = build.span;
  const hover = build.hover;
  if (!hover) return;
  const problem = placementProblem(game.world, rooms, build.type, hover.col, hover.row, span);
  const x0 = hover.col * TILE - cam.x;
  const y0 = hover.row * TILE - cam.y;
  const w = span[0] * TILE;
  const h = span[1] * TILE;

  for (const [x, y] of cellsOf(build.type, hover.col, hover.row, span)) {
    paintCell(ctx, ART.scaffold, x * TILE - cam.x, y * TILE - cam.y, 0, 0.85);
  }
  if (problem) {
    ctx.fillStyle = "rgba(196,74,60,0.34)";
    ctx.fillRect(x0, y0, w, h);
  }
  ctx.strokeStyle = problem ? "#d98b7f" : "#e8a33c";
  ctx.lineWidth = 2 / (VIEW.zoom || 1);
  ctx.strokeRect(x0 + 1, y0 + 1, w - 2, h - 2);
  paintCell(ctx, ART.select, hover.col * TILE - cam.x, hover.row * TILE - cam.y);
}

/* Belegung anzeigen: ein belegtes Feld bekommt die Marke, damit sichtbar ist,
   warum dort nicht gebaut wird. */
export function drawOccupiedMark(ctx, cam, col, row) {
  paintCell(ctx, ART.occupied, col * TILE - cam.x, row * TILE - cam.y, 0, 0.9);
}
