import { figureSet } from "../preview/lib/figures.js";

const ROLE_VARIANTS = [
  { id: 1, name: "Waldläufer", palette: { "3": "i", "4": "e", "5": "f" }, headwear: "cap" },
  { id: 2, name: "Bergarbeiter", palette: { "3": "j", "4": "v", "5": "a" }, headwear: "helmet" },
  { id: 3, name: "Handwerker", palette: { "3": "q", "4": "o", "5": "f" }, headwear: "band" },
];
const CYCLE_LIFT = [0, 1, 0, 1];

function rolePixels(pixels, action, phase, variant) {
  const rows = pixels.map((row) =>
    Array.from(row, (pixel) => variant.palette[pixel] ?? pixel)
  );
  const put = (x, y, color) => {
    if (y >= 0 && y < rows.length && x >= 0 && x < rows[y].length) rows[y][x] = color;
  };
  const box = (x, y, width, height, color) => {
    for (let dy = 0; dy < height; dy++) {
      for (let dx = 0; dx < width; dx++) put(x + dx, y + dy, color);
    }
  };
  const sitting = action === "eat" || action === "rest";
  const top = (sitting ? 8 : 2) - CYCLE_LIFT[phase % CYCLE_LIFT.length];

  if (variant.headwear === "cap") {
    box(6, top, 4, 1, "o");
    box(5, top + 1, 6, 1, "7");
  } else if (variant.headwear === "helmet") {
    box(6, top, 4, 1, "k");
    box(5, top + 1, 6, 1, "g");
    put(8, top - 1, "u");
  } else if (variant.headwear === "band") {
    box(6, top + 2, 5, 1, "u");
    put(8, top + 3, "v");
  }
  return rows.map((row) => row.join(""));
}

function withSource(drawing) {
  return {
    ...drawing,
    schemaVersion: 1,
    palette: "base",
    source: "preview/lib/figures.js",
    generator: "scripts/export_human_variants.mjs",
    anchor: { x: 8, y: 22 },
  };
}

const baseDrawings = figureSet();
if (baseDrawings.length !== 24) {
  throw new Error("24 figure/action/direction drawings expected, got " + baseDrawings.length);
}
const output = [];
for (const drawing of baseDrawings) {
  const action = drawing.id.slice("human-worker-".length).split("-")[0];
  output.push(withSource(structuredClone(drawing)));

  for (const role of ROLE_VARIANTS) {
    const variant = structuredClone(drawing);
    variant.id = drawing.id + "-v" + role.id;
    variant.display = drawing.display + " · " + role.name;
    variant.source = "preview/lib/figures.js";
    variant.generator = "scripts/export_human_variants.mjs";
    variant.palette = "base";
    variant.schemaVersion = 1;
    variant.anchor = { x: 8, y: 22 };
    variant.frames = variant.frames.map((frame, phase) => ({
      ...frame,
      pixels: rolePixels(frame.pixels, action, phase, role),
    }));
    output.push(variant);
  }
}
if (output.length !== 96) {
  throw new Error("96 base/role sprites expected, got " + output.length);
}
process.stdout.write(JSON.stringify(output));
