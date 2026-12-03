/* Fassade statt Raylib: nur was der Host beim Start und im Argumentpfad zieht.

   Der Headless-Bau kompiliert die echte sim_host.c unveraendert. Alles, was zur
   Darstellung gehoert, liegt hinter dem Fensterzweig und wird nie erreicht,
   weil --dump-draw vor jeder Kontexterzeugung zurueckkehrt. Dieser Header
   liefert die wenigen Deklarationen, die schon der gemeinsame Code braucht. */
#ifndef HOST_HEADLESS_RAYLIB_H
#define HOST_HEADLESS_RAYLIB_H

#include <stdbool.h>

typedef struct Texture2D {
    unsigned int id;
    int width;
    int height;
    int mipmaps;
    int format;
} Texture2D;

typedef struct RenderTexture2D {
    unsigned int id;
    Texture2D texture;
    Texture2D depth;
} RenderTexture2D;

typedef struct Vector2 {
    float x;
    float y;
} Vector2;

typedef struct Color {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} Color;

typedef struct Rectangle {
    float x;
    float y;
    float width;
    float height;
} Rectangle;

/* Raylib liefert WHITE als CLITERAL; im Attrappenheader genuegt das Makro. */
#define WHITE (Color){ 255, 255, 255, 255 }

typedef enum {
    FLAG_VSYNC_HINT = 0x00000040
} ConfigFlags;

typedef enum {
    TEXTURE_FILTER_POINT = 0
} TextureFilter;

typedef enum {
    MOUSE_BUTTON_LEFT = 0
} MouseButton;

void SetConfigFlags(unsigned int flags);
void InitWindow(int width, int height, const char *title);
bool IsWindowReady(void);
void CloseWindow(void);
void SetWindowMinSize(int width, int height);
void SetTargetFPS(int fps);
RenderTexture2D LoadRenderTexture(int width, int height);
void SetTextureFilter(Texture2D texture, int filter);
void DrawTexturePro(Texture2D texture, Rectangle source, Rectangle dest,
                    Vector2 origin, float rotation, Color tint);
bool WindowShouldClose(void);
int GetScreenWidth(void);
int GetScreenHeight(void);
bool IsMouseButtonPressed(int button);
Vector2 GetMousePosition(void);
void UnloadRenderTexture(RenderTexture2D target);

/* Verzeichnispruefung ist keine Darstellung: sie liest das Dateisystem. */
bool DirectoryExists(const char *path);

#endif
