/* Pixel Operator 8/16, CC0. Die zwei Groessen werden ohne Filter gesetzt,
   damit die Schrift bei 2x/4x ein Pixelmuster bleibt. */
#include "font.h"

#include <stdbool.h>

static Font font8;
static Font font16;
static bool ready;

static int latin1_codepoints[224];

static void fill_latin1(void) {
    for (int i = 0; i < 224; ++i) latin1_codepoints[i] = 32 + i;
}

bool host_font_init(void) {
    fill_latin1();
    font8 = LoadFontEx("assets/fonts/PixelOperator8.ttf", 8,
                       latin1_codepoints, 224);
    font16 = LoadFontEx("assets/fonts/PixelOperator.ttf", 16,
                        latin1_codepoints, 224);
    if (font8.texture.id == 0 || font16.texture.id == 0) {
        return false;
    }
    SetTextureFilter(font8.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(font16.texture, TEXTURE_FILTER_POINT);
    ready = true;
    return true;
}

void host_font_unload(void) {
    if (font8.texture.id != 0) UnloadFont(font8);
    if (font16.texture.id != 0) UnloadFont(font16);
    ready = false;
}

void host_font_draw(const char *text, float x, float y, int size, Color color) {
    if (!ready || !text) return;
    Font font = size >= 16 ? font16 : font8;
    DrawTextEx(font, text, (Vector2){ x, y }, (float)size, 0.0f, color);
}

Vector2 host_font_measure(const char *text, int size) {
    if (!ready || !text) return (Vector2){ 0, 0 };
    Font font = size >= 16 ? font16 : font8;
    return MeasureTextEx(font, text, (float)size, 0.0f);
}

bool host_font_ready(void) {
    return ready;
}
