/* Gemeinsamer Spielzustand und Maße. */
export const TILE = 32;                 /* 16-px-Zeichnung bei 2x */
/* Sichtbarer Weltausschnitt in Weltpunkten. Die Leinwand ist 960 x 540
   Bildpunkte; bei Zoom 1 ist der Ausschnitt 960 x 540 Weltpunkte weit. */
export const VIEW = { w: 960, h: 540, zoom: 1 };
export const SPEED = 46;                /* Weltbildpunkte je Sekunde */

export const SITE_DRAWING = {
  tree: "tree", bush: "bush-berry", stone_scatter: "stone-scatter", ore_node: "ore-node",
  coal_node: "coal-node", clear_ground: "clear-ground", field: "field", firepit: "firepit",
  store_tent: "store-tent", forge: "forge", engineering_shop: "engineering-shop",
};
export const SPAN = { field: [2, 2], store_tent: [2, 2], forge: [3, 3], engineering_shop: [4, 3] };
/* Anzeigenamen der Stätten: content/sites.json trägt nur Kennung und Preise.
   Eine Tabelle für Inspektor, Bewohnerzeile und Auswahlzeile. */
export const SITE_WORD = {
  store_tent: "Lager", firepit: "Feuerstelle", field: "Feld", tree: "Wald",
  bush: "Staude", stone_scatter: "Stein", ore_node: "Erz", coal_node: "Kohle",
  clear_ground: "Freifläche", forge: "Schmiede", engineering_shop: "Mechanikwerkstatt",
};
export const SOLID = new Set(["store_tent", "firepit", "forge", "engineering_shop", "tree", "stone_scatter", "ore_node", "coal_node"]);

/* Kontrollfarben der Mächte. Dieselbe Tabelle für Karte und Region, damit ein
   Besitzwechsel überall dieselbe Farbe hat. */
export const CONTROL_COLOR = { 1: "#e8a33c", 2: "#c2453f", 3: "#7fc4a2", 4: "#a58bd0" };

export const el = (id) => document.getElementById(id);

/* Handlungen des Kerns (simcore_citizen_action_t). Die Darstellung liest sie,
   entscheidet sie nicht: die Reihenfolge ist die des C-Enums. */
export const ACTIONS = [
  "arbeitet", "geht zum Essen", "isst", "geht ruhen", "ruht", "wartet auf Vorrat",
];

export const game = {
  seed: 20261128, commands: [], state: null, meta: null, atlas: null, paused: false, panelPause: false, busy: false,
  images: new Map(), world: null, bake: null, camera: { x: 0, y: 0 },
  actors: new Map(), holdUntil: 0, lastDay: 0, spriteAt: {}, grid: false,
  mode: "region", selectedRegion: null, mapDrag: null,
  /* Ticks je Umlauf der Uhr: 3 ist rasch, 6 eilig. */
  speed: 3,
  /* Die Bauliste ist zu, bis der Griff „Bauen“ sie öffnet. */
  buildOpen: false,
  /* Bauen: gewählte Raumart, Rasterfeld unter dem Zeiger, Gerüst bis zum Klick. */
  build: { type: null, span: null, hover: null, site: null },
};
window.game = game;
