/* Szene: Atlaszeichnungen zu Pixeln, Kamera, Tag und Nacht.
   Liest nur den Zustand, den der Kern liefert. */
import { game, el, TILE, VIEW } from "./state.js";
import { CELL } from "./world-look.js";
import { figureId } from "./figures.js";
import { drawWorldMap } from "./world-map.js";
import { drawBuildOverlay } from "./rooms.js";

/* ---------- Atlas zu Bildern ---------- */
export function decode(drawing, palette) {
  const frames = drawing.frames.map((frame) => {
    const canvas = document.createElement("canvas");
    canvas.width = drawing.width;
    canvas.height = drawing.height;
    const ctx = canvas.getContext("2d");
    const image = ctx.createImageData(drawing.width, drawing.height);
    frame.pixels.forEach((row, y) => {
      [...row].forEach((ch, x) => {
        const hex = palette.colors[ch];
        if (!hex) return;
        const i = (y * drawing.width + x) * 4;
        image.data[i] = parseInt(hex.slice(1, 3), 16);
        image.data[i + 1] = parseInt(hex.slice(3, 5), 16);
        image.data[i + 2] = parseInt(hex.slice(5, 7), 16);
        image.data[i + 3] = 255;
      });
    });
    ctx.putImageData(image, 0, 0);
    return { canvas, durationMs: frame.durationMs };
  });
  return { width: drawing.width, height: drawing.height, anchor: drawing.anchor, frames };
}

export function frameOf(sprite, elapsed) {
  const total = sprite.frames.reduce((sum, frame) => sum + frame.durationMs, 0);
  let point = elapsed % total;
  for (const frame of sprite.frames) {
    if (point < frame.durationMs) return frame;
    point -= frame.durationMs;
  }
  return sprite.frames[0];
}

export function paint(ctx, id, x, y, elapsed, scale = TILE / CELL, bottom = true) {
  const sprite = game.images.get(id);
  if (!sprite) return;
  const frame = frameOf(sprite, elapsed);
  const w = sprite.width * scale;
  const h = sprite.height * scale;
  const px = Math.round(bottom ? x - w / 2 + TILE / 2 : x);
  const py = Math.round(bottom ? y + TILE - h : y);
  ctx.drawImage(frame.canvas, px, py, w, h);
}

/* Kamera führt weich zur Handlung: beim Tragen zum Träger, sonst zur Mitte
   aller Figuren. Senkrecht bleibt jede Figur im Bild, waagerecht zieht die
   Kamera nach, damit niemand aus der Sicht läuft. */
export function frameActors() {
  if (!game.world || !game.actors.size) return;
  const cam = game.camera;
  const list = [...game.actors.values()];
  let head = Infinity;
  let foot = -Infinity;
  for (const actor of list) {
    head = Math.min(head, actor.y - 52);
    foot = Math.max(foot, actor.y + 8);
  }
  if (head < cam.y) cam.y = Math.max(0, head);
  if (foot > cam.y + VIEW.h) {
    cam.y = Math.max(0, Math.min(game.world.rows * TILE - VIEW.h, foot - VIEW.h));
  }

  const hero = list.find((actor) => actor.carrying) || null;
  const middle = hero
    ? hero.x
    : list.reduce((sum, actor) => sum + actor.x, 0) / list.length;
  const target = Math.max(0, Math.min(game.world.cols * TILE - VIEW.w, middle - VIEW.w / 2));
  if (Math.abs(target - cam.x) > 1) cam.x += (target - cam.x) * 0.08;

  /* Lager, Feuer und Staude sind bedienbar: sie bleiben im Bild, sonst ist
     der Ernte-Klick nicht erreichbar. */
  const focus = game.world.sites.filter((entry) =>
    entry.site.type === "store_tent" || entry.site.type === "firepit" || entry.site.type === "bush");
  if (focus.length) {
    const left = Math.min(...focus.map((entry) => entry.col * TILE));
    const right = Math.max(...focus.map((entry) => (entry.col + entry.span[0]) * TILE));
    const limit = Math.max(0, game.world.cols * TILE - VIEW.w);
    if (right - left <= VIEW.w) {
      const lo = Math.max(0, Math.min(right - VIEW.w, limit));
      const hi = Math.max(lo, Math.min(left, limit));
      cam.x = Math.max(lo, Math.min(hi, cam.x));
    }
  }
}

/* Handlung und Blickrichtung bestimmen das Bild. Essen und Ruhen laufen
   weiter, Gehen nur solange die Beine in Bewegung sind. */
export function actorAction(actor, now) {
  if (actor.action === 2) return "eat";
  if (actor.action === 4) return "rest";
  if (actor.carrying || now < actor.carryUntil) return "carry";
  if (actor.moving) return "walk";
  /* Arbeit (0) sieht man am Werkzeug, Untätige stehen ohne Werkzeug da. */
  if (actor.action === 0) return "work";
  return "idle";
}

/* ---------- Szene ---------- */
const SKY = [
  { at: 0.0, top: "#0d1420", bottom: "#1a2430" },
  { at: 0.2, top: "#2f3f4a", bottom: "#6f5f4a" },
  { at: 0.4, top: "#3f6f8a", bottom: "#a8b58c" },
  { at: 0.6, top: "#4b7fa0", bottom: "#b9c193" },
  { at: 0.8, top: "#7a6470", bottom: "#d29a6a" },
  { at: 0.95, top: "#3a4152", bottom: "#4a4740" },
];
function mix(a, b, t) {
  const pa = [1, 3, 5].map((i) => parseInt(a.slice(i, i + 2), 16));
  const pb = [1, 3, 5].map((i) => parseInt(b.slice(i, i + 2), 16));
  return `rgb(${pa.map((v, i) => Math.round(v + (pb[i] - v) * t)).join(",")})`;
}
function skyAt(progress) {
  for (let i = 1; i < SKY.length; i++) {
    if (progress <= SKY[i].at) {
      const a = SKY[i - 1];
      const b = SKY[i];
      return { top: mix(a.top, b.top, (progress - a.at) / (b.at - a.at || 1)), bottom: mix(a.bottom, b.bottom, (progress - a.at) / (b.at - a.at || 1)) };
    }
  }
  return { top: SKY[0].top, bottom: SKY[0].bottom };
}

export function draw() {
  const canvas = el("world");
  const ctx = canvas.getContext("2d");
  ctx.setTransform(1, 0, 0, 1, 0, 0);
  ctx.imageSmoothingEnabled = false;
  ctx.setTransform(VIEW.zoom, 0, 0, VIEW.zoom, 0, 0);
  const state = game.state;
  const progress = state ? (state.tick % game.meta.ticksPerDay) / game.meta.ticksPerDay : 0.35;
  const night = progress < 0.06 || progress > 0.94;
  const sky = skyAt(progress);

  const air = ctx.createLinearGradient(0, 0, 0, VIEW.h);
  air.addColorStop(0, sky.top);
  air.addColorStop(1, sky.bottom);
  ctx.fillStyle = air;
  ctx.fillRect(0, 0, VIEW.w, VIEW.h);

  if (game.mode === "map") {
    drawWorldMap(ctx);
    return;
  }

  if (!game.bake) return;
  const cam = game.camera;
  const worldW = game.world.cols * TILE;
  const worldH = game.world.rows * TILE;
  /* Weit heraus skaliert weich (kein Flimmern beim Schieben), nah heran scharf
     (Kacheln bleiben Pixel). */
  ctx.imageSmoothingEnabled = VIEW.zoom < 1;
  ctx.imageSmoothingQuality = "high";
  if (worldW <= VIEW.w || worldH <= VIEW.h) {
    /* Weiter als die Region: außen liegt offenes Land, die Region steht mittig. */
    ctx.fillStyle = "#0f1a22";
    ctx.fillRect(0, 0, VIEW.w, VIEW.h);
    ctx.drawImage(game.bake, Math.round((VIEW.w - worldW) / 2 - cam.x), Math.round((VIEW.h - worldH) / 2 - cam.y), worldW, worldH);
  } else {
    ctx.drawImage(game.bake, Math.round(cam.x), Math.round(cam.y), VIEW.w, VIEW.h, 0, 0, VIEW.w, VIEW.h);
  }
  ctx.imageSmoothingEnabled = false;
  if (game.grid) drawBuildGrid(ctx, cam);
  /* Gerüst, Rasterkante und Belegungsmarke der gewählten Bauart. */
  drawBuildOverlay(ctx, cam);

  const now = performance.now();
  if (state) {
    const fire = game.world.sites.find((entry) => entry.site.type === "firepit");
    if (fire) {
      const fx = fire.col * TILE + TILE / 2 - cam.x;
      const fy = fire.row * TILE + TILE / 2 - cam.y;
      const light = ctx.createRadialGradient(fx, fy, 4, fx, fy, 120);
      light.addColorStop(0, `rgba(240,170,80,${night ? 0.62 : 0.26})`);
      light.addColorStop(1, "rgba(240,170,80,0)");
      ctx.fillStyle = light;
      ctx.fillRect(fx - 130, fy - 130, 260, 260);
    }
  }

  for (const actor of game.actors.values()) {
    const action = actorAction(actor, now);
    const sprite = game.images.get(figureId(action, actor.face || "down"));
    if (!sprite) continue;
    const scale = TILE / CELL;
    const animated = action === "eat" || action === "rest" || action === "work";
    const elapsed = animated ? now : actor.anim || 0;
    ctx.drawImage(frameOf(sprite, elapsed).canvas,
      Math.round(actor.x - cam.x - sprite.anchor.x * scale), Math.round(actor.y - cam.y - sprite.anchor.y * scale),
      sprite.width * scale, sprite.height * scale);
  }

  /* Auswahl: ein Ring am Boden zeigt, wessen Zahlen in der Zeile stehen. */
  const picked = state && game.actors.get(Number(state.selected || 0));
  if (picked) {
    ctx.strokeStyle = "rgba(255,215,106,0.95)";
    ctx.lineWidth = 2 / VIEW.zoom;
    ctx.beginPath();
    ctx.ellipse(picked.x - cam.x, picked.y - cam.y + 3, 13, 6, 0, 0, Math.PI * 2);
    ctx.stroke();
  }

  if (night) {
    ctx.fillStyle = "rgba(10,14,24,0.2)";
    ctx.fillRect(0, 0, VIEW.w, VIEW.h);
  }
}

/* Baufläche: Raster über jedem Feld, belegte Felder sind getönt.
   So sieht man beim weiten Blick, wo noch gebaut werden kann. */
function drawBuildGrid(ctx, cam) {
  const world = game.world;
  if (!world) return;
  const x0 = Math.max(0, Math.floor(cam.x / TILE));
  const y0 = Math.max(0, Math.floor(cam.y / TILE));
  const x1 = Math.min(world.cols, Math.ceil((cam.x + VIEW.w) / TILE));
  const y1 = Math.min(world.rows, Math.ceil((cam.y + VIEW.h) / TILE));
  for (let y = y0; y < y1; y++) {
    for (let x = x0; x < x1; x++) {
      if (!world.blocked[y][x]) continue;
      ctx.fillStyle = "rgba(196,92,64,0.30)";
      ctx.fillRect(x * TILE, y * TILE, TILE, TILE);
    }
  }
  ctx.strokeStyle = "rgba(255,248,232,0.22)";
  ctx.lineWidth = 1 / VIEW.zoom;
  ctx.beginPath();
  for (let x = x0; x <= x1; x++) {
    ctx.moveTo(x * TILE, y0 * TILE);
    ctx.lineTo(x * TILE, y1 * TILE);
  }
  for (let y = y0; y <= y1; y++) {
    ctx.moveTo(x0 * TILE, y * TILE);
    ctx.lineTo(x1 * TILE, y * TILE);
  }
  ctx.stroke();
}
