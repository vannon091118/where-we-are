/* Der Zug an der Siedlungsgrenze.

   Die Bedrohung ist kein Panel: solange der Zug marschiert, steht er als
   Kolonne am Rand der Sicht — in der Richtung, aus der er auf der Weltkarte
   kommt. Die zwei Entscheidungen hängen an dieser Kolonne (Karte `raidCard`);
   der Befehl selbst bleibt `watch`/`peace` aus dem Kern. */
import { game, el, VIEW, CONTROL_COLOR } from "./state.js";
import { regions } from "./world-map.js";
import { castSilhouette } from "./light.js";

/* Abstand des Lagers vom Bildrand und Trefferfläche in Bildpunkten. */
const EDGE = 46;
const HIT = 34;

export function marchingRaid() {
  const threat = game.state && game.state.threat;
  if (!threat || !threat.active || Number(threat.state) !== 1) return null;
  return threat;
}

/* Richtung aus der Karte: von der Heimat zu der Region, in der der Zug heute
   steht. Der Zug kommt von dort, also steht er dort am Rand. */
function raidDirection(threat) {
  const list = regions();
  const home = list.find((region) => region.id === (game.state.world && game.state.world.home));
  const here = list.find((region) => region.id === threat.region);
  if (!home || !here) return { x: 0, y: -1 };
  const dx = here.col - home.col;
  const dy = here.row - home.row;
  if (dx === 0 && dy === 0) return { x: 0, y: -1 };
  const length = Math.hypot(dx, dy);
  return { x: dx / length, y: dy / length };
}

/* Punkt in Sichtkoordinaten (0..VIEW), auf dem Rand des Ausschnitts. */
export function raidEdgePoint() {
  const threat = marchingRaid();
  if (!threat) return null;
  const dir = raidDirection(threat);
  const cx = VIEW.w / 2;
  const cy = VIEW.h / 2;
  const halfW = Math.max(1, VIEW.w / 2 - EDGE);
  const halfH = Math.max(1, VIEW.h / 2 - EDGE);
  const sx = halfW / Math.max(Math.abs(dir.x), 1e-6);
  const sy = halfH / Math.max(Math.abs(dir.y), 1e-6);
  const distance = Math.min(sx, sy);
  return { x: cx + dir.x * distance, y: cy + dir.y * distance, dir };
}

/* Eine Figur als schwarze Silhouette, das Speerblatt in der Kontrollfarbe der
   Macht. Keine zweite Zeichnung: dieselbe Figur, nur als Schatten. */
function drawSpear(ctx, x, y, scale, color) {
  const sprite = game.images.get("human-worker-idle-left");
  if (!sprite) return;
  const w = 16 * scale;
  const h = 24 * scale;
  const px = x - w / 2;
  const py = y - h;
  castSilhouette(ctx, sprite.frames[0].canvas, px, py, w, h, 0.82);
  /* Speer: senkrechter Schaft vor der Figur, Blatt als Spitze. */
  ctx.save();
  ctx.strokeStyle = "rgba(28,22,16,0.9)";
  ctx.lineWidth = Math.max(1, scale * 1.2);
  ctx.beginPath();
  ctx.moveTo(px + w * 0.16, py + h);
  ctx.lineTo(px + w * 0.16, py - h * 0.28);
  ctx.stroke();
  ctx.fillStyle = color;
  ctx.beginPath();
  ctx.moveTo(px + w * 0.16, py - h * 0.42);
  ctx.lineTo(px + w * 0.16 - scale * 2.4, py - h * 0.24);
  ctx.lineTo(px + w * 0.16 + scale * 2.4, py - h * 0.24);
  ctx.closePath();
  ctx.fill();
  ctx.restore();
}

/* Kolonne, Banner und Weg: die Bedrohung als Ding am Rand, nicht als Zahl. */
export function drawRaidEdge(ctx) {
  const threat = marchingRaid();
  const point = raidEdgePoint();
  if (!threat || !point) return;
  const zoom = VIEW.zoom || 1;
  const unit = 1 / zoom;
  const color = CONTROL_COLOR[threat.faction] || "#c2453f";
  const { x, y, dir } = point;

  /* Der Weg herein: der Zug kommt von außen, das Stück Weg liegt außerhalb. */
  ctx.save();
  ctx.strokeStyle = "rgba(224,132,79,0.8)";
  ctx.lineWidth = 3 * unit;
  ctx.setLineDash([9 * unit, 7 * unit]);
  ctx.beginPath();
  ctx.moveTo(x + dir.x * 30 * unit, y + dir.y * 30 * unit);
  ctx.lineTo(x - dir.x * 26 * unit, y - dir.y * 26 * unit);
  ctx.stroke();
  ctx.restore();

  /* Drei Speerträger, versetzt hintereinander, Fußlinie auf dem Punkt. */
  const scale = 1.5 * Math.min(1, unit + 0.35);
  const side = { x: -dir.y, y: dir.x };
  for (let i = 0; i < 3; i += 1) {
    const back = i * 13 * unit;
    const across = (i - 1) * 9 * unit;
    drawSpear(
      ctx,
      x - dir.x * back + side.x * across,
      y - dir.y * back + side.y * across,
      scale,
      color,
    );
  }

  /* Banner: Stange mit Wimpel in der Farbe der Macht, die zieht. */
  const poleX = x + side.x * 18 * unit;
  const poleY = y + side.y * 18 * unit;
  ctx.save();
  ctx.strokeStyle = "rgba(28,22,16,0.9)";
  ctx.lineWidth = Math.max(1, 2 * unit);
  ctx.beginPath();
  ctx.moveTo(poleX, poleY);
  ctx.lineTo(poleX, poleY - 34 * unit);
  ctx.stroke();
  ctx.fillStyle = color;
  ctx.beginPath();
  ctx.moveTo(poleX, poleY - 34 * unit);
  ctx.lineTo(poleX + 20 * unit, poleY - 28 * unit);
  ctx.lineTo(poleX, poleY - 21 * unit);
  ctx.closePath();
  ctx.fill();
  ctx.restore();
}

/* Die Karte hängt am Objekt: sie steht über der Kolonne und wandert mit der
   Kamera, weil der Rand der Sicht wandert. */
export function positionRaidCard() {
  const card = el("raidCard");
  const canvas = el("world");
  const point = raidEdgePoint();
  if (!card) return;
  /* Die Karte gehört zur Region; auf der Weltkarte trägt der Token die Auskunft. */
  if (!point || game.mode === "map") {
    card.hidden = true;
    return;
  }
  card.hidden = false;
  if (!canvas) return;
  const rect = canvas.getBoundingClientRect();
  const stage = canvas.parentElement.getBoundingClientRect();
  const left = rect.left - stage.left + (point.x / VIEW.w) * rect.width;
  const top = rect.top - stage.top + (point.y / VIEW.h) * rect.height;
  const width = card.offsetWidth || 238;
  const height = card.offsetHeight || 120;
  /* Die Karte steht unter der Kolonne; ist unten kein Platz, klappt sie nach
     oben. Waagerecht bleibt sie am Objekt und weicht nur dem Bildrand aus. */
  const minLeft = width / 2 + 8;
  const maxLeft = Math.max(minLeft, stage.width - width / 2 - 8);
  card.style.left = `${Math.round(Math.max(minLeft, Math.min(maxLeft, left)))}px`;
  if (top + 14 + height > stage.height - 10) {
    card.style.transform = "translate(-50%,-100%)";
    card.style.top = `${Math.round(Math.max(8, top - 14))}px`;
  } else {
    card.style.transform = "translate(-50%,0)";
    card.style.top = `${Math.round(top + 14)}px`;
  }
}

/* Klick auf die Kolonne: derselbe Weg wie der Kartenknopf der Statusleiste. */
export function hitRaid(viewX, viewY) {
  const point = raidEdgePoint();
  if (!point) return false;
  const reach = HIT / (VIEW.zoom || 1);
  return Math.hypot(viewX - point.x, viewY - point.y) <= reach;
}

/* Prüfhaken für den Durchklick: was der Rand zeigt, ohne Bild zu lesen. */
export function raidInfo() {
  const threat = marchingRaid();
  const point = raidEdgePoint();
  return {
    marching: Boolean(threat),
    wave: threat ? threat.wave : 0,
    arrivesDay: threat ? threat.arrivesDay : 0,
    strength: threat ? threat.strength : 0,
    point: point ? { x: Math.round(point.x), y: Math.round(point.y) } : null,
    cardOpen: Boolean(el("raidCard") && !el("raidCard").hidden),
  };
}

