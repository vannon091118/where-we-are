/* Spiel-HUD: kein Hash, kein Tick, keine ASCII-Ersatzschreibung. Die sichtbaren
   Texte stehen in content/strings.json; die Schrift zeichnet Grundbuchstaben
   und setzt over den Umlauten zwei Punkte. */
#include "hud.h"
#include "generated_content.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static const char *txt(const char *id) {
    for (size_t i = 0; i < HOST_STRING_COUNT; ++i) {
        if (strcmp(HOST_STRINGS[i].id, id) == 0) return HOST_STRINGS[i].text;
    }
    return id;
}

static const char *fmt(const char *id, const char *key, const char *value) {
    static char buffers[8][256];
    static int slot = 0;
    char *out = buffers[slot];
    slot = (slot + 1) % 8;
    const char *tmpl = txt(id);
    char needle[48];
    snprintf(needle, sizeof(needle), "{%s}", key);
    const char *at = strstr(tmpl, needle);
    if (!at) {
        snprintf(out, 256, "%s", tmpl);
        return out;
    }
    size_t prefix = (size_t)(at - tmpl);
    snprintf(out, 256, "%.*s%s%s", (int)prefix, tmpl, value, at + strlen(needle));
    return out;
}

static const char *milli_text(int64_t value) {
    static char buffers[4][32];
    static int slot = 0;
    char *buf = buffers[slot];
    slot = (slot + 1) % 4;
    bool neg = value < 0;
    uint64_t v = neg ? (uint64_t)(-value) : (uint64_t)value;
    snprintf(buf, 32, "%s%llu,%01llu", neg ? "-" : "",
             (unsigned long long)(v / 1000),
             (unsigned long long)((v % 1000) / 100));
    return buf;
}

/* Ein Zeichen mit fester Laufweite; die Raylib-Standardschrift hat keine
   Umlaute, deshalb werden sie als Grundbuchstabe plus zwei Punkte gesetzt. */
static int glyph_width(int size) {
    return MeasureText("M", size) + 1;
}

static int draw_glyph(unsigned int cp, int x, int y, int size, Color color) {
    char base[2] = { 0, 0 };
    bool umlaut = false;
    switch (cp) {
    case 0xC4: base[0] = 'A'; umlaut = true; break;
    case 0xD6: base[0] = 'O'; umlaut = true; break;
    case 0xDC: base[0] = 'U'; umlaut = true; break;
    case 0xE4: base[0] = 'a'; umlaut = true; break;
    case 0xF6: base[0] = 'o'; umlaut = true; break;
    case 0xFC: base[0] = 'u'; umlaut = true; break;
    case 0xDF: base[0] = 's'; break;
    default:
        if (cp < 32 || cp > 126) {
            base[0] = '?';
        } else {
            base[0] = (char)cp;
        }
        break;
    }
    DrawText(base, x, y, size, color);
    if (umlaut) {
        int dot = size / 8 + 1;
        int top = y - dot - 2;
        DrawRectangle(x + size / 5, top, dot, dot, color);
        DrawRectangle(x + size * 3 / 5, top, dot, dot, color);
    }
    return glyph_width(size);
}

static int text_utf8(const char *text, int x, int y, int size, Color color) {
    int cursor = x;
    const unsigned char *p = (const unsigned char *)text;
    while (p && *p) {
        unsigned int cp = *p;
        int bytes = 1;
        if ((cp & 0xE0) == 0xC0 && p[1]) {
            cp = ((cp & 0x1F) << 6) | (p[1] & 0x3F);
            bytes = 2;
        } else if ((cp & 0xF0) == 0xE0 && p[1] && p[2]) {
            cp = ((cp & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            bytes = 3;
        }
        cursor += draw_glyph(cp, cursor, y, size, color);
        p += bytes;
    }
    return cursor - x;
}

static int width_utf8(const char *text, int size) {
    int width = 0;
    const unsigned char *p = (const unsigned char *)text;
    while (p && *p) {
        int bytes = 1;
        if ((*p & 0xE0) == 0xC0 && p[1]) bytes = 2;
        else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) bytes = 3;
        width += glyph_width(size);
        p += bytes;
    }
    return width;
}

static const char *site_name(uint32_t site_id) {
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (HOST_SITES[i].id != site_id) continue;
        char key[64];
        snprintf(key, sizeof(key), "ui.site.%s", HOST_SITES[i].type_key);
        const char *name = txt(key);
        return name == key ? HOST_SITES[i].type_key : name;
    }
    return txt("ui.hud.none");
}

static void bar(Rectangle rect, Color fill, Color border) {
    DrawRectangleRec(rect, fill);
    DrawRectangleLinesEx(rect, 1, border);
}

static void hud_button(int x, int y, int w, int h, const char *label,
                       int size, bool active) {
    bar((Rectangle){ (float)x, (float)y, (float)w, (float)h },
        active ? (Color){ 54, 70, 82, 245 } : (Color){ 30, 40, 52, 245 },
        active ? (Color){ 210, 184, 112, 255 } : (Color){ 88, 108, 124, 255 });
    text_utf8(label, x + 5, y + (h - size) / 2 - 1, size,
              active ? (Color){ 246, 224, 174, 255 }
                     : (Color){ 226, 222, 210, 255 });
}

void host_hud_draw(const simcore_world_t *world, uint32_t selected_site,
                   float zoom, host_layout_t layout) {
    int u = layout.scale > 0 ? layout.scale : 1;
    int x = layout.x;
    int y = layout.y;
    int w = layout.width;
    int h = layout.height;
    int top = 17 * u;
    int bottom = 24 * u;
    int size = 6 * u;
    Color ink = { 236, 230, 210, 255 };
    Color muted = { 154, 174, 184, 255 };
    Color panel = { 22, 29, 38, 238 };
    Color border = { 72, 92, 108, 255 };

    bar((Rectangle){ (float)x, (float)y, (float)w, (float)top }, panel, border);
    bar((Rectangle){ (float)x, (float)y + (float)(h - bottom), (float)w,
                     (float)bottom }, panel, border);

    int64_t day = 0;
    int64_t food = 0;
    uint32_t citizens = 0;
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_day(world, &day);
    simcore_get_provisions(world, &provisions);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_resource(world, (simcore_resource_t)HOST_FOOD_RESOURCE, &food);

    int cursor = x + 4 * u;
    int line = y + 5 * u;
    cursor += text_utf8(fmt("ui.hud.day", "day",
                            TextFormat("%lld", (long long)day)),
                        cursor, line, size, ink) + 3 * u;
    cursor += text_utf8(fmt("ui.hud.store", "amount", milli_text(food)),
                        cursor, line, size, ink) + 3 * u;
    cursor += text_utf8(fmt("ui.hud.hunger", "level",
                            TextFormat("%d", provisions.level)),
                        cursor, line, size, ink) + 3 * u;
    text_utf8(fmt("ui.hud.citizens", "count",
                  TextFormat("%u", citizens)),
              cursor, line, size, ink);

    const char *zoom_text = fmt("ui.hud.zoom", "zoom",
                                TextFormat("%d", (int)(zoom * 100.0f + 0.5f)));
    int zoom_w = width_utf8(zoom_text, size);
    text_utf8(zoom_text, x + w - zoom_w - 4 * u, line, size, muted);

    int by = y + h - bottom + 4 * u;
    int bw = 50 * u;
    int bh = 15 * u;
    int bs = 5 * u;
    int bx = x + 4 * u;
    hud_button(bx, by, bw, bh, txt("ui.hud.work"), bs, false);
    bx += bw + 2 * u;
    hud_button(bx, by, bw, bh, txt("ui.hud.build"), bs, false);
    bx += bw + 2 * u;
    hud_button(bx, by, bw, bh, txt("ui.hud.map"), bs, false);
    bx += bw + 2 * u;
    hud_button(bx, by, bw, bh, txt("ui.hud.pause"), bs, true);
    bx += bw + 2 * u;
    hud_button(bx, by, bw, bh, txt("ui.hud.step"), bs, false);
    bx += bw + 2 * u;
    hud_button(bx, by, bw, bh, txt("ui.hud.day_step"), bs, false);

    const char *selected = selected_site
        ? fmt("ui.hud.selected", "name", site_name(selected_site))
        : txt("ui.hud.none");
    int selected_w = width_utf8(selected, size);
    text_utf8(selected, x + w - selected_w - 4 * u, by + 4 * u, size, ink);
}
