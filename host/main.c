/* Gate-0-Host: ein echtes Fenster, ein Testframe und ein PNG.
   Der Host linkt den C11-Kern direkt über sein C-ABI. Die Welt selbst wird
   erst in M1 aufgebaut; hier steht nur der Beweis, dass Fenster und Kern
   zusammen starten. */
#include "raylib.h"
#include "rlgl.h"
#include "simcore.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define HOST_MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define HOST_MKDIR(path) mkdir(path, 0777)
#endif

#define HOST_WIDTH 1280
#define HOST_HEIGHT 720
#define HOST_OUT_DIR "artifacts/evidence/M0"
#define HOST_SHOT HOST_OUT_DIR "/window.png"
#define HOST_RUN HOST_OUT_DIR "/run.json"

static bool ensure_dir(const char *path) {
    if (DirectoryExists(path)) {
        return true;
    }
    return HOST_MKDIR(path) == 0;
}

static const char *gl_name(int version) {
    switch (version) {
    case RL_OPENGL_11: return "OpenGL 1.1";
    case RL_OPENGL_21: return "OpenGL 2.1";
    case RL_OPENGL_33: return "OpenGL 3.3";
    case RL_OPENGL_43: return "OpenGL 4.3";
    case RL_OPENGL_ES_20: return "OpenGL ES 2.0";
    case RL_OPENGL_ES_30: return "OpenGL ES 3.0";
    default: return "OpenGL unbekannt";
    }
}

static void draw_grid(void) {
    for (int x = 0; x <= HOST_WIDTH; x += 16) {
        DrawLine(x, 0, x, HOST_HEIGHT, (Color){ 34, 42, 54, 255 });
    }
    for (int y = 0; y <= HOST_HEIGHT; y += 16) {
        DrawLine(0, y, HOST_WIDTH, y, (Color){ 34, 42, 54, 255 });
    }
}

static void draw_frame(const char *gl, bool core_ok) {
    ClearBackground((Color){ 18, 22, 30, 255 });
    draw_grid();

    DrawRectangle(64, 56, HOST_WIDTH - 128, 96, (Color){ 28, 36, 48, 255 });
    DrawRectangleLines(64, 56, HOST_WIDTH - 128, 96, (Color){ 88, 112, 140, 255 });
    DrawText("WHERE WE ARE", 88, 72, 32, (Color){ 232, 226, 206, 255 });
    DrawText("Gate 0 - Raylib-Host", 88, 112, 20, (Color){ 160, 184, 200, 255 });

    DrawRectangle(64, 180, 480, 270, (Color){ 24, 30, 40, 255 });
    DrawRectangleLines(64, 180, 480, 270, (Color){ 120, 148, 168, 255 });
    DrawText("480 x 270", 88, 204, 20, (Color){ 200, 210, 210, 255 });
    DrawText("Renderpuffer fuer M2", 88, 232, 16, (Color){ 140, 160, 170, 255 });

    for (int i = 0; i < 9; ++i) {
        int x = 96 + i * 48;
        int y = 392;
        DrawRectangle(x, y, 24, 24, (Color){ 200, 160, 80, 255 });
        DrawRectangleLines(x, y, 24, 24, (Color){ 240, 220, 170, 255 });
    }

    DrawText(TextFormat("raylib %s", RAYLIB_VERSION), 64, 600, 20,
             (Color){ 200, 210, 210, 255 });
    DrawText(TextFormat("Grafik: %s", gl), 64, 626, 20,
             (Color){ 200, 210, 210, 255 });
    DrawText(core_ok ? "Kern: gelinkt" : "Kern: Fehler", 64, 652, 20,
             core_ok ? (Color){ 120, 200, 140, 255 } : (Color){ 220, 110, 100, 255 });
    DrawText("Fenster offen, PNG folgt", 64, 678, 16,
             (Color){ 150, 166, 178, 255 });
}

int main(void) {
    if (!ensure_dir("artifacts") || !ensure_dir("artifacts/evidence")
        || !ensure_dir(HOST_OUT_DIR)) {
        fprintf(stderr, "BLOCK: Zielverzeichnis %s fehlt und ist nicht anlegbar.\n",
                HOST_OUT_DIR);
        return 1;
    }

    simcore_world_t *world = NULL;
    bool core_ok = simcore_create(&world) == SIMCORE_OK && world != NULL;
    if (world) {
        simcore_destroy(world);
    }

    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(HOST_WIDTH, HOST_HEIGHT, "Where We Are - Gate 0");
    if (!IsWindowReady()) {
        fprintf(stderr, "BLOCK: raylib konnte kein Fenster oeffnen.\n");
        return 1;
    }

    SetTargetFPS(60);
    int gl = rlGetVersion();
    const char *gl_text = gl_name(gl);

    for (int frame = 0; frame < 3; ++frame) {
        BeginDrawing();
        draw_frame(gl_text, core_ok);
        EndDrawing();
    }

    /* TakeScreenshot verwirft Verzeichnisanteile; ExportImage schreibt den
       vollstaendigen Pfad. Das Bild kommt direkt aus dem Fensterpuffer. */
    Image screen = LoadImageFromScreen();
    bool shot_ok = ExportImage(screen, HOST_SHOT);
    UnloadImage(screen);
    if (!shot_ok) {
        fprintf(stderr, "BLOCK: Screenshot %s konnte nicht geschrieben werden.\n",
                HOST_SHOT);
        CloseWindow();
        return 1;
    }

    FILE *run = fopen(HOST_RUN, "wb");
    if (!run) {
        fprintf(stderr, "BLOCK: %s ist nicht schreibbar.\n", HOST_RUN);
        CloseWindow();
        return 1;
    }
    fprintf(run,
            "{\n"
            "  \"slice\": \"M0.4\",\n"
            "  \"raylib\": \"%s\",\n"
            "  \"graphics\": \"%s\",\n"
            "  \"width\": %d,\n"
            "  \"height\": %d,\n"
            "  \"window\": \"Where We Are - Gate 0\",\n"
            "  \"core\": \"%s\",\n"
            "  \"screenshot\": \"%s\"\n"
            "}\n",
            RAYLIB_VERSION, gl_text, HOST_WIDTH, HOST_HEIGHT,
            core_ok ? "linked" : "error", HOST_SHOT);
    fclose(run);

    printf("Gate 0: Fenster %dx%d, %s, Kern %s, PNG %s\n", HOST_WIDTH,
           HOST_HEIGHT, gl_text, core_ok ? "gelinkt" : "Fehler", HOST_SHOT);
    CloseWindow();
    return core_ok ? 0 : 1;
}
