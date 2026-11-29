/* Bürger als Pixelreihen: vier Blickrichtungen, Gehzyklus, Tragen, Essen, Ruhen.
   Nichts davon ist eine Bilddatei. `decode` in scene.js macht aus den Reihen
   Canvas-Bilder, genau wie bei den Atlaszeichnungen. */

const W = 16;
const H = 24;
const ANCHOR = { x: 8, y: 22 };
const C = { dark: "1", skin: "2", hair: "3", tunic: "4", pants: "5", boot: "6", bundle: "v", basket: "6", mouth: "v", haft: "k", blade: "q" };

export const DIRECTIONS = ["down", "up", "left", "right"];
export const ACTION_IDS = {
  idle: "human-worker-idle",
  walk: "human-worker-walk",
  carry: "human-worker-carry",
  eat: "human-worker-eat",
  rest: "human-worker-rest",
  work: "human-worker-work",
};

/* Vier Phasen: Bein vor, zusammen, anderes Bein vor, zusammen. Bei den
   Zusammen-Phasen hebt sich der Körper um einen Pixel. */
const CYCLE = [
  { leg: 1, lift: 0 },
  { leg: 0, lift: 1 },
  { leg: -1, lift: 0 },
  { leg: 0, lift: 1 },
];

function empty() {
  return Array.from({ length: H }, () => Array(W).fill("."));
}

function put(grid, x, y, ch) {
  if (y >= 0 && y < H && x >= 0 && x < W) grid[y][x] = ch;
}

function box(grid, x, y, w, h, ch) {
  for (let row = 0; row < h; row++) for (let col = 0; col < w; col++) put(grid, x + col, y + row, ch);
}

function mirror(grid) {
  return grid.map((row) => row.slice().reverse());
}

function rows(grid) {
  return grid.map((row) => row.join(""));
}

/* Kopf: von vorn mit Augen, von hinten nur Haar, im Profil mit Nase zur Blickseite. */
function head(grid, dir, top) {
  if (dir === "down") {
    box(grid, 6, top, 5, 2, C.hair);
    box(grid, 6, top + 2, 5, 3, C.skin);
    put(grid, 7, top + 3, C.dark);
    put(grid, 9, top + 3, C.dark);
    put(grid, 8, top + 5, C.skin);
  } else if (dir === "up") {
    box(grid, 6, top, 5, 4, C.hair);
    box(grid, 6, top + 4, 5, 1, C.skin);
    put(grid, 8, top + 5, C.skin);
  } else {
    box(grid, 6, top, 5, 2, C.hair);
    box(grid, 5, top + 2, 5, 3, C.skin);
    box(grid, 9, top + 2, 2, 1, C.hair);
    put(grid, 6, top + 3, C.dark);
    put(grid, 8, top + 5, C.skin);
  }
}

/* Rumpf mit Ärmeln und Gürtel. `carry` legt die Arme nach vorn. */
function torso(grid, dir, top, carry) {
  const y = top + 6;
  if (dir === "down") {
    box(grid, 5, y, 6, 4, C.tunic);
    box(grid, 4, y, 1, carry ? 2 : 3, C.hair);
    box(grid, 11, y, 1, carry ? 2 : 3, C.hair);
    if (!carry) {
      put(grid, 4, y + 3, C.skin);
      put(grid, 11, y + 3, C.skin);
    }
    box(grid, 5, y + 4, 6, 1, C.dark);
  } else if (dir === "up") {
    box(grid, 5, y, 6, 4, C.tunic);
    box(grid, 4, y, 1, 3, C.hair);
    box(grid, 11, y, 1, 3, C.hair);
    put(grid, 4, y + 3, C.skin);
    put(grid, 11, y + 3, C.skin);
    box(grid, 5, y + 4, 6, 1, C.dark);
  } else {
    /* Profil nach links: Arme vor und hinter dem Rumpf sichtbar. */
    box(grid, 5, y, 5, 4, C.tunic);
    box(grid, 9, y, 1, 3, C.hair);
    put(grid, 9, y + 3, C.skin);
    box(grid, 5, y + 4, 5, 1, C.dark);
  }
  if (carry) bundle(grid, dir, top);
}

/* Die Last: vorn getragen, im Profil vor dem Bauch, von hinten seitlich. */
function bundle(grid, dir, top) {
  const y = top + 6;
  if (dir === "down") {
    box(grid, 5, y + 1, 6, 1, C.basket);
    box(grid, 5, y + 2, 6, 1, C.bundle);
    put(grid, 4, y + 2, C.skin);
    put(grid, 11, y + 2, C.skin);
  } else if (dir === "up") {
    box(grid, 12, y + 1, 3, 1, C.basket);
    box(grid, 12, y + 2, 3, 1, C.bundle);
    put(grid, 11, y + 2, C.skin);
  } else {
    box(grid, 2, y, 4, 1, C.basket);
    box(grid, 2, y + 1, 4, 1, C.bundle);
    put(grid, 6, y + 1, C.skin);
  }
}

/* Beine von vorn: das vorlaufende Bein tritt heraus, das andere bleibt kürzer. */
function legsFront(grid, top, leg) {
  const y0 = top + 11;
  const leftX = leg > 0 ? 4 : 5;
  const rightX = leg < 0 ? 9 : 8;
  const leftEnd = leg < 0 ? 19 : 20;
  const rightEnd = leg > 0 ? 19 : 20;
  for (let y = y0; y <= leftEnd; y++) {
    put(grid, leftX, y, C.pants);
    put(grid, leftX + 1, y, C.pants);
  }
  for (let y = y0; y <= rightEnd; y++) {
    put(grid, rightX, y, C.pants);
    put(grid, rightX + 1, y, C.pants);
  }
  box(grid, leftX - (leg > 0 ? 1 : 0), leftEnd + 1, 3, 22 - leftEnd, C.boot);
  box(grid, rightX, rightEnd + 1, 3, 22 - rightEnd, C.boot);
}

/* Beine im Profil: ein Bein tritt nach vorn, das andere bleibt zurück. */
function legsSide(grid, top, leg) {
  const y0 = top + 11;
  const front = leg > 0 ? 3 : leg < 0 ? 6 : 5;
  const back = leg < 0 ? 10 : leg > 0 ? 8 : 8;
  for (let y = y0; y <= 20; y++) {
    put(grid, front, y, C.pants);
    put(grid, front + 1, y, C.pants);
    put(grid, back, y, C.pants);
    put(grid, back + 1, y, C.pants);
  }
  box(grid, front - 1, 21, 4, 2, C.boot);
  box(grid, back, 21, 3, 2, C.boot);
}

/* Sitzend: Beine angewinkelt vor dem Körper, Füße auf dem Boden. */
function legsSitting(grid, top) {
  const y0 = top + 11;
  box(grid, 5, y0 - 2, 6, 2, C.pants);
  box(grid, 4, y0, 7, 2, C.pants);
  box(grid, 4, y0 + 2, 3, 2, C.boot);
  box(grid, 8, y0 + 2, 3, 2, C.boot);
}

/* Werkzeug: Axt mit Stiel in der Hand. `raised` holt zum Schlag aus.
   box() nimmt Breite und Höhe, nicht die zweite Ecke. */
function tool(grid, dir, top, raised) {
  const hand = top + 11;
  if (dir === "left") {
    /* Seitenansicht: senkrechter Stiel vor der Brust, Blatt oben oder unten. */
    if (raised) {
      box(grid, 3, top + 2, 1, 10, C.haft);
      box(grid, 2, top + 2, 3, 2, C.blade);
    } else {
      box(grid, 3, hand, 1, 10, C.haft);
      box(grid, 2, top + 19, 3, 2, C.blade);
    }
    put(grid, 3, hand, C.skin);
  } else if (dir === "down") {
    const oben = raised ? top + 1 : top + 9;
    box(grid, 12, oben, 1, 8, C.haft);
    box(grid, 11, oben, 3, 2, C.blade);
    put(grid, 12, oben + 8, C.skin);
  } else {
    const oben = raised ? top + 1 : top + 9;
    box(grid, 3, oben, 1, 8, C.haft);
    box(grid, 2, oben, 3, 2, C.blade);
    put(grid, 3, oben + 8, C.skin);
  }
}

/* Ein vollständiges Bild in einer Richtung. */
function figure(dir, action, phase) {
  const grid = empty();
  const step = phase === undefined ? { leg: 0, lift: 0 } : CYCLE[phase % CYCLE.length];
  const sitting = action === "eat" || action === "rest";
  /* Sitzend sitzt der Körper tiefer, damit die Füße auf dem Anker bleiben. */
  const top = (sitting ? 8 : 2) - step.lift;
  const side = dir === "left" || dir === "right";

  head(grid, dir, top);
  torso(grid, dir, top, action === "carry");
  if (sitting) {
    legsSitting(grid, top);
    const y = top + 6;
    if (action === "eat") {
      box(grid, 5, y + 3, 5, 1, C.basket);
      box(grid, 5, y + 4, 4, 1, C.bundle);
      put(grid, 6, y + 2, C.skin);
      if (phase % 2) put(grid, 6, y + 1, C.skin);
      put(grid, 8, top + 4, C.mouth);
    } else {
      put(grid, 5, y + 2, C.skin);
      put(grid, 10, y + 2, C.skin);
      box(grid, 7, top + 3, 2, 1, C.dark);
    }
  } else if (side) {
    legsSide(grid, top, step.leg);
  } else {
    legsFront(grid, top, step.leg);
  }
  /* Rechts wird gespiegelt, deshalb zeichnet rechts das Werkzeug wie links. */
  if (action === "work") tool(grid, dir === "right" ? "left" : dir, top, phase % 2 === 0);

  if (dir === "right") return mirror(grid);
  return grid;
}

/* Zeichnungen: je Richtung und Handlung ein Satz Frames. */
const PLAN = {
  idle: { frames: [0, 1], ms: 620 },
  walk: { frames: [0, 1, 2, 3], ms: 118 },
  carry: { frames: [0, 1, 2, 3], ms: 132 },
  work: { frames: [0, 1], ms: 320 },
  eat: { frames: [0, 1], ms: 420 },
  rest: { frames: [0, 1], ms: 900 },
};

export function figureId(action, dir) {
  return `${ACTION_IDS[action]}-${dir}`;
}

export function figureSet() {
  const drawings = [];
  for (const dir of DIRECTIONS) {
    for (const [action, plan] of Object.entries(PLAN)) {
      drawings.push({
        id: figureId(action, dir),
        display: `Bürger, ${action}, Blick ${dir}`,
        width: W,
        height: H,
        anchor: ANCHOR,
        frames: plan.frames.map((phase) => ({ durationMs: plan.ms, pixels: rows(figure(dir, action, phase)) })),
      });
    }
  }
  return drawings;
}
