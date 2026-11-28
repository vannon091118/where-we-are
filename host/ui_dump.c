/* UI-Dump: dieselben Rechtecke, Texte, Objekte und Trefferflaechen, die
   gezeichnet wurden. Der Dump wird nach dem Frame geschrieben, nie im Hash
   verwendet. */
#include "ui_dump.h"
#include "actions.h"
#include "font.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static host_ui_widget_t widgets[HOST_UI_MAX_WIDGETS];
static int widget_count;
static char context_version[16] = "M3.2";
static char context_sequence[16] = "S0";
static host_selection_t context_selection;
static host_click_trace_t context_click;
static bool context_has_click;
static bool context_has_action;
static char context_tool[16];
static char context_notice[96];
static bool context_action_ok;
static char context_action_key[24];
static uint32_t context_action_citizen;
static uint32_t context_action_site;
static uint32_t context_action_room;
static int32_t context_action_col;
static int32_t context_action_row;

void host_ui_dump_reset(void) {
    widget_count = 0;
    memset(widgets, 0, sizeof(widgets));
    context_has_action = false;
}

void host_ui_dump_set_context(const char *ui_version, const char *sequence,
                              const host_selection_t *selection,
                              const host_click_trace_t *click) {
    snprintf(context_version, sizeof(context_version), "%s",
             ui_version ? ui_version : "M3.2");
    snprintf(context_sequence, sizeof(context_sequence), "%s",
             sequence ? sequence : "S0");
    if (selection) {
        context_selection = *selection;
    } else {
        context_selection.kind = HOST_SELECT_NONE;
        context_selection.id = 0;
    }
    if (click) {
        context_click = *click;
        context_has_click = true;
    } else {
        memset(&context_click, 0, sizeof(context_click));
        context_has_click = false;
    }
    context_has_action = false;
}

void host_ui_dump_set_action(const struct host_action_state *state) {
    if (!state) {
        context_has_action = false;
        return;
    }
    context_has_action = true;
    snprintf(context_tool, sizeof(context_tool), "%s",
             host_tool_key(state->tool));
    snprintf(context_notice, sizeof(context_notice), "%s", state->notice);
    context_action_ok = state->has_action && state->action_ok;
    snprintf(context_action_key, sizeof(context_action_key), "%s",
             state->has_action ? state->action_key : "");
    context_action_citizen = state->has_action ? state->action_citizen : 0;
    context_action_site = state->has_action ? state->action_site : 0;
    context_action_room = state->has_action ? state->action_room : 0;
    context_action_col = state->has_action ? state->action_col : 0;
    context_action_row = state->has_action ? state->action_row : 0;
}

void host_ui_dump_add(const char *id, const char *role, Rectangle rect,
                      const char *text, int font_size, bool focused,
                      bool disabled, const char *reason, bool has_hit,
                      Rectangle hitbox) {
    if (widget_count >= HOST_UI_MAX_WIDGETS) return;
    host_ui_widget_t *w = &widgets[widget_count++];
    snprintf(w->id, sizeof(w->id), "%s", id ? id : "");
    snprintf(w->role, sizeof(w->role), "%s", role ? role : "");
    w->rect = rect;
    snprintf(w->text, sizeof(w->text), "%s", text ? text : "");
    w->font_size = font_size;
    w->focused = focused;
    w->disabled = disabled;
    snprintf(w->reason, sizeof(w->reason), "%s", reason ? reason : "");
    w->has_hit = has_hit;
    w->hitbox = hitbox;
    if (text && text[0] && font_size > 0) {
        w->text_bounds = host_font_measure(text, font_size);
    }
}

void host_ui_dump_mark_object(const char *kind, uint32_t id, bool selected) {
    if (widget_count <= 0) return;
    host_ui_widget_t *w = &widgets[widget_count - 1];
    snprintf(w->object_kind, sizeof(w->object_kind), "%s", kind ? kind : "");
    w->object_id = id;
    w->selected = selected;
}

static void json_string(FILE *f, const char *text) {
    fputc('"', f);
    for (const unsigned char *p = (const unsigned char *)(text ? text : ""); *p; ++p) {
        if (*p == '"' || *p == '\\') {
            fputc('\\', f);
            fputc(*p, f);
        } else if (*p < 0x20) {
            fprintf(f, "\\u%04x", *p);
        } else {
            fputc(*p, f);
        }
    }
    fputc('"', f);
}

bool host_ui_dump_write(const char *path, int64_t tick, const char *hash,
                        host_layout_t layout) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    fprintf(f,
            "{\n  \"uiVersion\": ");
    json_string(f, context_version);
    fputs(",\n  \"sequence\": ", f);
    json_string(f, context_sequence);
    fputs(",\n  \"selection\": {\"kind\": ", f);
    json_string(f, host_select_kind_key(context_selection.kind));
    fprintf(f, ", \"id\": %u},\n", context_selection.id);
    if (context_has_action) {
        fputs("  \"tool\": ", f);
        json_string(f, context_tool);
        fputs(",\n  \"notice\": ", f);
        json_string(f, context_notice);
        fputs(",\n  \"lastAction\": ", f);
        if (context_action_key[0]) {
            fputs("{\"key\": ", f);
            json_string(f, context_action_key);
            fprintf(f, ", \"ok\": %s, \"citizen\": %u, \"site\": %u, "
                    "\"room\": %u, \"col\": %d, \"row\": %d}",
                    context_action_ok ? "true" : "false",
                    context_action_citizen, context_action_site,
                    context_action_room, context_action_col,
                    context_action_row);
        } else {
            fputs("null", f);
        }
        fputs(",\n", f);
    }
    if (context_has_click) {
        fputs("  \"interaction\": {\"type\": \"click\", \"screen\": [", f);
        fprintf(f, "%.2f, %.2f], \"virtual\": [%.2f, %.2f], \"hit\": %s",
                context_click.screen.x, context_click.screen.y,
                context_click.virtual_point.x, context_click.virtual_point.y,
                context_click.hit ? "true" : "false");
        fputs(", \"outside\": ", f);
        fputs(context_click.outside ? "true" : "false", f);
        fputs(", \"widget\": ", f);
        json_string(f, context_click.widget);
        fprintf(f, ", \"hitbox\": [%.0f, %.0f, %.0f, %.0f]},\n",
                context_click.rect.x, context_click.rect.y,
                context_click.rect.width, context_click.rect.height);
    } else {
        fputs("  \"interaction\": null,\n", f);
    }
    fprintf(f,
            "  \"tick\": %lld,\n  \"hash\": \"%s\",\n"
            "  \"resolution\": \"%dx%d\",\n  \"scale\": %d,\n"
            "  \"letterbox\": [%d, %d],\n  \"viewport\": [%d, %d],\n"
            "  \"clip\": [0, 0, %d, %d],\n  \"widgets\": [\n",
            (long long)tick, hash ? hash : "", layout.screen_w, layout.screen_h,
            layout.scale, layout.x, layout.y, layout.width, layout.height,
            HOST_VIEW_W, HOST_VIEW_H);
    for (int i = 0; i < widget_count; ++i) {
        const host_ui_widget_t *w = &widgets[i];
        fputs("    {\"id\": ", f); json_string(f, w->id);
        fputs(", \"role\": ", f); json_string(f, w->role);
        fprintf(f, ", \"rect\": [%.0f, %.0f, %.0f, %.0f]", w->rect.x,
                w->rect.y, w->rect.width, w->rect.height);
        fputs(", \"text\": ", f); json_string(f, w->text);
        fprintf(f, ", \"fontSize\": %d, \"textBounds\": [%.0f, %.0f, %.0f, %.0f]",
                w->font_size, w->rect.x, w->rect.y, w->text_bounds.x,
                w->text_bounds.y);
        fprintf(f, ", \"fits\": %s",
                w->text_bounds.x <= w->rect.width + 0.01f
                && w->text_bounds.y <= w->rect.height + 0.01f ? "true" : "false");
        fprintf(f, ", \"focus\": %s, \"disabled\": %s",
                w->focused ? "true" : "false", w->disabled ? "true" : "false");
        fputs(", \"reason\": ", f); json_string(f, w->reason);
        if (w->has_hit) {
            fprintf(f, ", \"hitbox\": [%.0f, %.0f, %.0f, %.0f]",
                    w->hitbox.x, w->hitbox.y, w->hitbox.width, w->hitbox.height);
        } else {
            fputs(", \"hitbox\": null", f);
        }
        if (w->object_kind[0]) {
            fputs(", \"object\": {\"kind\": ", f);
            json_string(f, w->object_kind);
            fprintf(f, ", \"id\": %u}, \"selected\": %s", w->object_id,
                    w->selected ? "true" : "false");
        }
        fputs("}", f);
        if (i + 1 < widget_count) fputc(',', f);
        fputc('\n', f);
    }
    fputs("  ]\n}\n", f);
    fclose(f);
    return true;
}
