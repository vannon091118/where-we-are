/* Slot-Verwaltung im Browser: drei Plätze, Export, Import.

   Jeder Slot zeigt, was drin ist: Seed, Tag, Tick und den Kern-Hash. Laden
   heißt: Befehlsstrom an den Kern schicken und den neuen Hash vergleichen. */
import { SLOT_COUNT, listSlots, writeSlot, removeSlot, toExport, fromExport } from "./save.js";
import { setPanelOpen } from "./panel-clock.js";

const short = (hash) => (hash ? `${hash.slice(0, 12)}…` : "—");

function stamp(iso) {
  const date = new Date(iso);
  if (Number.isNaN(date.getTime())) return "unbekannt";
  return date.toLocaleString("de-DE", { day: "2-digit", month: "2-digit", hour: "2-digit", minute: "2-digit" });
}

export function mountSaves({ snapshot, restore, capture, say }) {
  const panel = document.getElementById("savePanel");
  const list = document.getElementById("slotList");
  const note = document.getElementById("saveNote");
  const open = document.getElementById("saves");
  const close = document.getElementById("saveClose");
  const exportButton = document.getElementById("saveExport");
  const importInput = document.getElementById("saveImport");

  const announce = (text, tone) => {
    note.textContent = text;
    note.className = `saveNote${tone ? " " + tone : ""}`;
    if (say) say(text, tone);
  };

  async function draw() {
    let rows = [];
    try {
      rows = await listSlots();
    } catch (error) {
      list.innerHTML = `<p class="slotEmpty">${error.message}</p>`;
      return;
    }
    list.innerHTML = "";
    for (const { slot, record } of rows) {
      const row = document.createElement("div");
      row.className = `slot${record ? "" : " empty"}`;
      const title = document.createElement("b");
      title.textContent = `Slot ${slot}`;
      const meta = document.createElement("span");
      meta.className = "slotMeta";
      meta.textContent = record
        ? `Seed ${record.seed} · Tag ${record.day} · Tick ${record.tick} · Hash ${short(record.hash)} · ${stamp(record.savedAt)}`
        : "leer";
      row.append(title, meta);

      const save = document.createElement("button");
      save.textContent = "Speichern";
      save.dataset.slot = String(slot);
      save.addEventListener("click", async () => {
        try {
          const stand = await capture();
          const written = await writeSlot(slot, stand);
          await draw();
          announce(`Slot ${slot} gespeichert: Tag ${written.day}, Hash ${short(written.hash)}.`, "good");
        } catch (error) {
          announce(error.message, "bad");
        }
      });

      const load = document.createElement("button");
      load.textContent = "Spielstand laden";
      load.dataset.load = String(slot);
      load.disabled = !record;
      load.addEventListener("click", async () => {
        try {
          const fresh = await restore({ ...record });
          const equal = fresh && record.hash && fresh === record.hash;
          announce(
            `Slot ${slot} geladen: Tag ${record.day}. Kern-Hash ${short(fresh)} ${equal ? "gleich dem gespeicherten" : "weicht ab"}.`,
            equal ? "good" : "bad",
          );
        } catch (error) {
          announce(error.message, "bad");
        }
      });

      const drop = document.createElement("button");
      drop.textContent = "Löschen";
      drop.disabled = !record;
      drop.addEventListener("click", async () => {
        await removeSlot(slot);
        await draw();
        announce(`Slot ${slot} geleert.`, "warn");
      });

      row.append(save, load, drop);
      list.append(row);
    }
    const current = snapshot();
    document.getElementById("saveHash").textContent =
      `Kern-Hash jetzt: ${short(current.hash)} · Tag ${current.day} · Tick ${current.tick}`;
  }

  open.addEventListener("click", async () => {
    const visible = panel.hidden;
    panel.hidden = !visible;
    open.setAttribute("aria-pressed", String(visible));
    setPanelOpen("save", visible);
    if (visible) await draw();
  });
  close.addEventListener("click", () => {
    panel.hidden = true;
    open.setAttribute("aria-pressed", "false");
    setPanelOpen("save", false);
  });

  exportButton.addEventListener("click", async () => {
    try {
      const stand = await capture();
      if (!stand.hash) throw new Error("Es gibt noch keinen Stand zum Exportieren.");
      const blob = new Blob([toExport({ slot: 1, ...stand })], { type: "application/json" });
      const url = URL.createObjectURL(blob);
      const link = document.createElement("a");
      link.href = url;
      link.download = `where-we-are-seed-${stand.seed}-tag-${stand.day}.json`;
      link.click();
      URL.revokeObjectURL(url);
      announce(`Export geschrieben: Tag ${stand.day}, Hash ${short(stand.hash)}.`, "good");
    } catch (error) {
      announce(error.message, "bad");
    }
  });

  importInput.addEventListener("change", async () => {
    const file = importInput.files && importInput.files[0];
    if (!file) return;
    try {
      const record = fromExport(await file.text());
      await writeSlot(record.slot > 0 && record.slot <= SLOT_COUNT ? record.slot : 1, record);
      const fresh = await restore(record);
      await draw();
      const equal = fresh && record.hash && fresh === record.hash;
      announce(
        `Import geladen: Seed ${record.seed}, Tag ${record.day}. Kern-Hash ${short(fresh)} ${equal ? "gleich dem Export" : "weicht ab"}.`,
        equal ? "good" : "bad",
      );
    } catch (error) {
      announce(error.message, "bad");
    } finally {
      importInput.value = "";
    }
  });

  window.saveStands = { refresh: draw, snapshot };
  return draw;
}
