/* Licht aus Nordwesten. Alles, was steht, wirft einen Schatten nach Südosten.
   Der Schatten ist die Silhouette der Zeichnung, schwarz und halbtransparent —
   keine zweite Zeichnung, keine eigene Palette. Die Silhouette wird einmal je
   Bild gebaut und gemerkt: Schatten kosten danach nur ein drawImage und keinen
   Filter je Bild. */

/* Versatz in Pixeln, Schatten also immer nach rechts unten. */
export const LIGHT = { dx: 2.2, dy: 1.6 };

const silhouettes = new WeakMap();

/* Dieselbe Form, nur schwarz: erst die Zeichnung, dann alles Sichtbare
   übermalen, ohne die Transparenz zu verlieren. */
export function shadowOf(image) {
  if (!image) return null;
  const cached = silhouettes.get(image);
  if (cached) return cached;
  const canvas = document.createElement("canvas");
  canvas.width = image.width;
  canvas.height = image.height;
  const ctx = canvas.getContext("2d");
  ctx.drawImage(image, 0, 0);
  ctx.globalCompositeOperation = "source-in";
  ctx.fillStyle = "#000";
  ctx.fillRect(0, 0, canvas.width, canvas.height);
  silhouettes.set(image, canvas);
  return canvas;
}

/* Schatten einer Zeichnung an ihrer Stelle. `w`/`h` sind die gezeichnete Größe
   in Pixeln; der Schatten liegt um den Lichtversatz darunter. */
export function castSilhouette(ctx, image, x, y, w, h, alpha = 0.27) {
  const shade = shadowOf(image);
  if (!shade) return;
  ctx.save();
  ctx.globalAlpha = alpha;
  ctx.drawImage(shade, x + LIGHT.dx, y + LIGHT.dy, w, h);
  ctx.restore();
}

/* Bodenschatten einer Figur: etwas flacher, damit die Füße auf dem Boden
   stehen und die Gestalt nicht über ihm schwebt. */
export function castFigureShadow(ctx, image, x, y, w, h) {
  const shade = shadowOf(image);
  if (!shade) return;
  ctx.save();
  ctx.globalAlpha = 0.24;
  ctx.drawImage(shade, x + LIGHT.dx * 0.7, y + LIGHT.dy, w, h * 0.94);
  ctx.restore();
}
