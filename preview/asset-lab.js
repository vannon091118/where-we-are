const grid = document.getElementById("grid");
const groupSelect = document.getElementById("group");
const animatedOnly = document.getElementById("animated");
const count = document.getElementById("count");

function decodeFrame(drawing, frame, palette) {
  const canvas = document.createElement("canvas");
  canvas.width = drawing.width;
  canvas.height = drawing.height;
  const context = canvas.getContext("2d", { alpha: true });
  const image = context.createImageData(drawing.width, drawing.height);
  frame.pixels.forEach((row, y) => {
    for (let x = 0; x < row.length; x++) {
      const symbol = row[x];
      if (symbol === ".") continue;
      const hex = palette.colors[symbol];
      if (!hex) throw new Error('Unbekannter Palettenschlüssel "' + symbol + '" in ' + drawing.id);
      const offset = (y * drawing.width + x) * 4;
      image.data[offset] = parseInt(hex.slice(1, 3), 16);
      image.data[offset + 1] = parseInt(hex.slice(3, 5), 16);
      image.data[offset + 2] = parseInt(hex.slice(5, 7), 16);
      image.data[offset + 3] = 255;
    }
  });
  context.putImageData(image, 0, 0);
  return canvas;
}

function frameAt(asset, now) {
  const total = asset.frames.reduce((sum, frame) => sum + frame.durationMs, 0);
  let cursor = (now + asset.phase) % total;
  for (let i = 0; i < asset.frames.length; i++) {
    if (cursor < asset.frames[i].durationMs) return i;
    cursor -= asset.frames[i].durationMs;
  }
  return 0;
}

function makeCard(asset) {
  const card = document.createElement("article");
  card.className = "card";
  const canvas = document.createElement("canvas");
  canvas.className = "preview";
  canvas.width = asset.width;
  canvas.height = asset.height;
  const title = document.createElement("div");
  title.className = "name";
  title.textContent = asset.display || asset.id;
  const id = document.createElement("div");
  id.className = "id";
  id.textContent = asset.id;
  const spec = document.createElement("div");
  spec.className = "spec";
  spec.textContent = asset.width + "×" + asset.height + " · " + asset.frames.length
    + " Frame" + (asset.frames.length === 1 ? "" : "s");
  const meta = document.createElement("div");
  meta.className = "meta";
  meta.append(title, id, spec);
  card.append(canvas, meta);
  return { card, canvas, lastFrame: -1 };
}

let assets = [];
let visible = [];

function renderList() {
  const group = groupSelect.value;
  const onlyAnimated = animatedOnly.checked;
  visible = assets.filter(asset => (group === "all" || asset.group === group)
    && (!onlyAnimated || asset.frames.length > 1));
  grid.replaceChildren();
  for (const asset of visible) {
    asset.card = makeCard(asset);
    grid.append(asset.card.card);
  }
  count.textContent = visible.length + " Zeichnungen · "
    + visible.filter(a => a.frames.length > 1).length + " animiert";
  if (!visible.length) {
    const empty = document.createElement("p");
    empty.className = "empty";
    empty.textContent = "Für diese Auswahl gibt es keine Zeichnungen.";
    grid.append(empty);
  }
  paintVisible(performance.now());
}

function paintVisible(now) {
  for (const asset of visible) {
    const index = frameAt(asset, now);
    if (index === asset.card.lastFrame) continue;
    const context = asset.card.canvas.getContext("2d");
    context.clearRect(0, 0, asset.width, asset.height);
    context.drawImage(asset.frames[index].canvas, 0, 0);
    asset.card.lastFrame = index;
  }
}

function animate(now) {
  paintVisible(now);
  requestAnimationFrame(animate);
}

async function boot() {
  const response = await fetch("/api/atlas");
  if (!response.ok) throw new Error("Der Asset-Katalog konnte nicht geladen werden.");
  const atlas = await response.json();
  assets = atlas.drawings.map((drawing, index) => ({
    ...drawing,
    group: drawing.group || "sonstige",
    phase: index * 73,
    frames: drawing.frames.map(frame => ({
      durationMs: frame.durationMs,
      canvas: decodeFrame(drawing, frame, atlas.palette),
    })),
  }));
  groupSelect.replaceChildren();
  const all = document.createElement("option");
  all.value = "all";
  all.textContent = "Alle Gruppen";
  groupSelect.append(all);
  for (const [id, label] of atlas.groups || []) {
    const option = document.createElement("option");
    option.value = id;
    option.textContent = label;
    groupSelect.append(option);
  }
  groupSelect.value = "gelaende";
  groupSelect.addEventListener("change", renderList);
  animatedOnly.addEventListener("change", renderList);
  renderList();
  requestAnimationFrame(animate);
}
boot().catch(error => {
  count.textContent = "Fehler";
  const message = document.createElement("p");
  message.className = "empty";
  message.textContent = error.message;
  grid.replaceChildren(message);
});
