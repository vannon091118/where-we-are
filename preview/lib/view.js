/* Sicht auf die Region: Zoomstufen, Ausschnitt, Kameragrenzen.
   Weit herausgezoomt sieht man die ganze Baufläche, nah heran die Figuren.
   Nur Darstellung: der Sim-Kern kennt weder Zoom noch Kamera. */
import { game, el, TILE, VIEW } from "./state.js";
import { frameMap } from "./world-map.js";

/* Stufen von weit nach nah. 1 ist die Übersicht, 4.5 die größte Nahsicht.
   0.2 zeigt die ganze Region samt Rand: Bauflächen und Wege auf einen Blick.
   Die oberste Stufe ist bewusst deutlich über 100 %: Bauflächen brauchen Platz,
   und Kartenzeichen wie der Überfall-Token bleiben dort in Bildpunkten gleich
   groß, statt zur Briefmarke zu schrumpfen. */
export const ZOOM_STEPS = [0.2, 0.3, 0.45, 0.6, 0.8, 1, 1.5, 2, 3, 4.5];

/* DOC-011: Standard-Sichtstufe je Ansicht; der Modus-Wechsel setzt sie. */
export const HOME_ZOOM = { map: 0.45, region: 1 };

export function zoomIndex() {
  const index = ZOOM_STEPS.indexOf(VIEW.zoom);
  return index < 0 ? 3 : index;
}

/* DOC-011: Sichtmitte halten, erst danach an die Grenzen der Ansicht klemmen. */
export function setZoom(zoom) {
  const canvas = el("world");
  const step = ZOOM_STEPS.reduce((best, value) =>
    Math.abs(value - zoom) < Math.abs(best - zoom) ? value : best, ZOOM_STEPS[0]);
  const cx = game.camera.x + VIEW.w / 2;
  const cy = game.camera.y + VIEW.h / 2;
  VIEW.zoom = step;
  VIEW.w = canvas.width / step;
  VIEW.h = canvas.height / step;
  game.camera.x = cx - VIEW.w / 2;
  game.camera.y = cy - VIEW.h / 2;
  if (game.mode === "map") frameMap();
  else clampCamera();
  announce();
}

export function zoomBy(direction) {
  const next = ZOOM_STEPS[Math.max(0, Math.min(ZOOM_STEPS.length - 1, zoomIndex() + direction))];
  setZoom(next);
}

export function clampCamera() {
  const world = game.world;
  if (!world) return;
  const maxX = Math.max(0, world.cols * TILE - VIEW.w);
  const maxY = Math.max(0, world.rows * TILE - VIEW.h);
  game.camera.x = Math.max(0, Math.min(maxX, game.camera.x));
  game.camera.y = Math.max(0, Math.min(maxY, game.camera.y));
}

/* DOC-011: Ausschnitt auf ein Feld legen, damit Gebautes im Bild steht. */
export function centerOn(col, row) {
  game.camera.x = (col + 0.5) * TILE - VIEW.w / 2;
  game.camera.y = (row + 0.5) * TILE - VIEW.h / 2;
  clampCamera();
}

/* Sicht in Prozent, damit die Stufe im Bild lesbar ist. */
export function announce() {
  const label = el("zoomChip");
  if (label) label.textContent = `Sicht ${Math.round(VIEW.zoom * 100)} %`;
  const grid = el("grid");
  if (grid) grid.setAttribute("aria-pressed", game.grid ? "true" : "false");
}
