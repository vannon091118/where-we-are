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

/* Räume mit Dach: im weiten Blick ein Baukörper, nah ein Grundriss. */
const ROOFED = new Set(["house", "workshop", "storage"]);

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

/* Dächer: sie decken den Grundriss, solange der Blick weit ist. Jede Raumart
   hat Material und Form — Wohnung Stroh als Satteldach, Werkstatt Ziegel als
   Satteldach mit Schornstein, Lager Schindeln als Pultdach mit Ladeluke.
   Der First läuft über die lange Seite, die Traufe liegt außen, die
   Giebelseiten bekommen eine schmale Kante. Stoßen zwei Dächer aneinander,
   teilen sie die Kante statt zwei Traufen zu zeigen. */
const ROOF = {
  house: { material: "stroh", shape: "gable", extra: null },
  workshop: { material: "ziegel", shape: "gable", extra: "dach-schornstein" },
  storage: { material: "schindel", shape: "shed", extra: "dach-luke" },
};

export function roofedRooms(rooms) {
  return (rooms || []).filter((room) => ROOF[room.type]);
}

function roofArt(room) {
  const { material } = ROOF[room.type];
  return {
    field: `dach-${material}`,
    ridge: `dach-${material}-first`,
    eave: `dach-${material}-traufe`,
  };
}

/* Ein Aufbau sitzt auf dem Dach: Schornstein auf dem First, Ladeluke in der
   Fläche davor, damit sie nicht dieselbe Stelle belegen. */
function drawRoofExtra(ctx, room, horizontal, ridge) {
  const extra = ROOF[room.type].extra;
  if (!extra) return;
  let col = room.col + Math.floor(room.w / 2);
  let row = room.row + (ridge >= 0 ? ridge : Math.floor(room.h / 2));
  if (extra === "dach-luke") {
    if (horizontal && row > room.row) row -= 1;
    else if (!horizontal && col > room.col) col -= 1;
  }
  paintCell(ctx, extra, col * TILE, row * TILE, horizontal ? 0 : 1);
}

/* Zwei Flächen unter einem Dach: die Sonne steht im Norden, der First wirft
   Schatten nach Süden. Beim Pultdach fällt das Licht von der hohen Kante. */
function shadeRoof(ctx, room, horizontal, shape, ridge) {
  const x0 = room.col * TILE;
  const y0 = room.row * TILE;
  const w = room.w * TILE;
  const h = room.h * TILE;
  const gradient = horizontal
    ? ctx.createLinearGradient(0, y0, 0, y0 + h)
    : ctx.createLinearGradient(x0, 0, x0 + w, 0);
  if (shape === "gable" && ridge >= 0) {
    const seam = horizontal
      ? (room.row + ridge + 1) * TILE
      : (room.col + ridge + 1) * TILE;
    const base = horizontal ? y0 : x0;
    const length = horizontal ? h : w;
    const at = Math.max(0.08, Math.min(0.92, (seam - base) / length));
    gradient.addColorStop(0, "rgba(255,246,220,0.12)");
    gradient.addColorStop(Math.max(0, at - 0.03), "rgba(255,246,220,0.05)");
    gradient.addColorStop(at, "rgba(24,18,12,0.03)");
    gradient.addColorStop(Math.min(1, at + 0.03), "rgba(24,18,12,0.18)");
    gradient.addColorStop(1, "rgba(24,18,12,0.24)");
  } else {
    gradient.addColorStop(0, "rgba(255,246,220,0.12)");
    gradient.addColorStop(1, "rgba(24,18,12,0.26)");
  }
  ctx.save();
  ctx.beginPath();
  ctx.rect(x0, y0, w, h);
  ctx.clip();
  ctx.fillStyle = gradient;
  ctx.fillRect(x0, y0, w, h);
  ctx.restore();
}

export function drawRoofs(ctx, rooms) {
  const roofed = roofedRooms(rooms);
  if (!roofed.length) return;
  const covered = new Set();
  for (const room of roofed) {
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) covered.add(key(room.col + x, room.row + y));
    }
  }

  for (const room of roofed) {
    const art = roofArt(room);
    const { shape } = ROOF[room.type];
    const horizontal = room.w >= room.h;          /* First über die lange Seite */
    const depth = horizontal ? room.h : room.w;   /* quer zum First */
    const ridge = shape === "gable" ? Math.floor((depth - 1) / 2) : -1;
    for (let y = 0; y < room.h; y++) {
      for (let x = 0; x < room.w; x++) {
        const along = horizontal ? y : x;
        const gx = room.col + x;
        const gy = room.row + y;
        let id;
        let turn = horizontal ? 0 : 1;
        if (ridge >= 0 && along === ridge) {
          id = art.ridge;
        } else if (along === depth - 1) {
          const outer = horizontal ? key(gx, gy + 1) : key(gx + 1, gy);
          if (covered.has(outer)) {
            id = art.field;   /* Anschluss: die Kante gehört beiden Dächern */
          } else {
            id = art.eave;
            turn = horizontal ? 0 : 3;
          }
        } else if (along === 0) {
          id = art.field;   /* Wandband oben zeichnet die Kante */
        } else {
          id = art.field;
        }
        paintCell(ctx, id, gx * TILE, gy * TILE, turn);
      }
    }
    /* Giebelseiten: zwei Pixel Kante, nur wo kein Nachbardach anschließt. */
    ctx.save();
    ctx.beginPath();
    ctx.rect(room.col * TILE, room.row * TILE, room.w * TILE, room.h * TILE);
    ctx.clip();
    ctx.fillStyle = "rgba(26,20,14,0.6)";
    const westOpen = [...Array(room.h)].some((_, y) => !covered.has(key(room.col - 1, room.row + y)));
    const eastOpen = [...Array(room.h)].some((_, y) => !covered.has(key(room.col + room.w, room.row + y)));
    const northOpen = [...Array(room.w)].some((_, x) => !covered.has(key(room.col + x, room.row - 1)));
    if (westOpen) ctx.fillRect(room.col * TILE, room.row * TILE, 2, room.h * TILE);
    if (eastOpen) ctx.fillRect((room.col + room.w) * TILE - 2, room.row * TILE, 2, room.h * TILE);
    if (northOpen) {
      /* Wand oben: dunkler Abschluss und eine helle Kante darunter. */
      ctx.fillRect(room.col * TILE, room.row * TILE, room.w * TILE, 3);
      ctx.fillStyle = "rgba(240,226,190,0.16)";
      ctx.fillRect(room.col * TILE, room.row * TILE + 3, room.w * TILE, 1);
    }
    ctx.restore();
    shadeRoof(ctx, room, horizontal, shape, ridge);
    drawRoofExtra(ctx, room, horizontal, ridge);
  }

  /* Schatten liegt unter allen Dächern, nicht zwischen ihnen: nur freie
     Südkanten werfen ihn, damit der Anschluss nicht wie eine Fuge wirkt. */
  ctx.save();
  ctx.fillStyle = "rgba(12,10,8,0.32)";
  for (const room of roofed) {
    let freeSouth = 0;
    let freeEast = 0;
    for (let x = 0; x < room.w; x++) if (!covered.has(key(room.col + x, room.row + room.h))) freeSouth++;
    for (let y = 0; y < room.h; y++) if (!covered.has(key(room.col + room.w, room.row + y))) freeEast++;
    if (freeSouth === room.w) {
      ctx.fillRect(room.col * TILE + 8, (room.row + room.h) * TILE - 3, room.w * TILE - 8, 7);
    }
    if (freeEast === room.h) {
      ctx.fillRect((room.col + room.w) * TILE - 3, room.row * TILE + 8, 7, room.h * TILE - 8);
    }
  }
  ctx.restore();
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

/* Gelände: Wasser, Fels und Wald entstehen als Darstellung aus dem Seed und
   stehen (noch) nicht im Kern. Belegung, Grenzen, Kosten und Material kommen
   aus `simcore_plan_room`; hier steht nur, was der Kern nicht kennt. */
export function terrainProblem(world, col, row, span) {
  if (!world) return "Noch keine Welt.";
  for (const [x, y] of cellsOf(0, col, row, span)) {
    if (x < 0 || y < 0 || x >= world.cols || y >= world.rows) return "Außerhalb der Region.";
    if (world.blocked[y][x]) return "Dort ist Wasser, Fels oder Wald.";
  }
  return null;
}

/* Antwort des Kerns je Feld: '.' baubar, 'o' belegt oder außerhalb, 'm' Material
   fehlt, 's' kein Lager. Die Zeichen kommen aus `emit_plans`. */
export function planCell(build, col, row) {
  const map = build && build.plan;
  if (!map || !map.cells) return null;
  if (col < 0 || row < 0 || col >= map.cols || row >= map.rows) return "o";
  return map.cells[row * map.cols + col];
}

const PLAN_REASON = {
  o: "Belegt oder außerhalb der Region — sagt der Kern.",
  m: "Im Lager fehlt Material für diesen Raum — sagt der Kern.",
  s: "Ohne Lager lässt sich nicht bauen — sagt der Kern.",
  "?": "Der Kern lehnt diese Stelle ab.",
};

/* Ein Urteil für Maus, Finger und Tastatur. Gelände zuerst, dann der Kern. */
export function placementProblem(build, world, col, row) {
  const terrain = terrainProblem(world, col, row, build.span || [1, 1]);
  if (terrain) return terrain;
  const cell = planCell(build, col, row);
  if (cell === null) return "Der Kern hat noch keinen Bauplan geschickt.";
  return cell === "." ? null : PLAN_REASON[cell] || PLAN_REASON["?"];
}

export function drawBuildOverlay(ctx, cam) {
  const build = game.build;
  if (!build || !build.type || game.mode === "map") return;
  const span = build.span;
  const hover = build.hover;
  /* Baubare Felder aus dem Kernplan: leise Marken, damit die Welt lesbar bleibt. */
  const map = build.plan;
  if (map && map.cells) {
    const x0 = Math.max(0, Math.floor(cam.x / TILE) - 1);
    const y0 = Math.max(0, Math.floor(cam.y / TILE) - 1);
    const x1 = Math.min(map.cols, Math.ceil((cam.x + VIEW.w) / TILE) + 1);
    const y1 = Math.min(map.rows, Math.ceil((cam.y + VIEW.h) / TILE) + 1);
    ctx.save();
    ctx.globalAlpha = 0.5;
    ctx.fillStyle = "#ffeec2";
    /* Punkt je baubarem Feld: ruhig, aber vom Gelände unterscheidbar. */
    for (let row = y0; row < y1; row++) {
      for (let col = x0; col < x1; col++) {
        if (map.cells[row * map.cols + col] !== ".") continue;
        const px = col * TILE - cam.x + TILE / 2;
        const py = row * TILE - cam.y + TILE / 2;
        ctx.fillRect(px - 4, py - 4, 8, 8);
      }
    }
    ctx.restore();
  }
  if (!hover) return;
  const problem = placementProblem(build, game.world, hover.col, hover.row);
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
