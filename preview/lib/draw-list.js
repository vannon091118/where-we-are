/* Zeichenentscheidungen der Preview ohne Canvas.

   Dieselbe Regel wie im Kern: Staetten sind Ebene 1 mit ihrer Typnummer als
   Bild, Personen stehen an ihrer Arbeitsstaette auf Ebene 2, und das Bild
   kommt aus der Handlung, die scene.js ohnehin fuer das Zeichnen ableitet. */
import { ACTION_FRAME, actorAction } from "./scene.js";

const LAYER_SITE = 1;
const LAYER_ACTOR = 2;

function actorRow(actor, site) {
  const action = actorAction(
    { action: actor.action, carrying: false, moving: false, carryUntil: 0 },
    0,
  );
  return {
    id: actor.id,
    x: site.x + (actor.id % 3) - 1,
    y: site.y + (Math.floor(actor.id / 3) % 2),
    frame: ACTION_FRAME[action],
    layer: LAYER_ACTOR,
  };
}

export function drawEntries(snapshot) {
  const sites = new Map(snapshot.sites.map((site) => [site.id, site]));
  const rows = snapshot.sites.map((site) => ({
    id: site.id,
    x: site.x,
    y: site.y,
    frame: site.type,
    layer: LAYER_SITE,
  }));
  for (const actor of snapshot.actors) {
    const site = sites.get(actor.workplace);
    if (site) rows.push(actorRow(actor, site));
  }
  rows.sort((a, b) => a.y - b.y || a.x - b.x || a.layer - b.layer || a.id - b.id);
  return rows;
}
