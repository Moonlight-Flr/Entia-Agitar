// Agitar — extensión para Entia
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

// ============================================================================================
//  Extensión «Agitar» para Entia
// ============================================================================================
//  Al agitar la ventana de Entia sale un GIF de la carpeta gifs (se van turnando) mientras se
//  agita, y se queda unos segundos más al dejar de agitarla.
//  En Opciones: «Agitar» (activarlo o no) y «Tamaño agitar» (en % del lienzo).
//  Lo que se elige se guarda en agitar.cfg, en la carpeta de la extensión.
//  Detectar la agitación es de Windows (en otros sistemas, por ahora, no hace nada).

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entia_extension.h"
#include "gifanim.h"

#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#endif

#define HOLD_SECONDS 4.0   // lo que se queda el GIF al dejar de agitar
#define PATH_MAX_LEN 1024

static const EntiaHost *host;

static EntiaToggle toggles[1] = {
    { "Agitar", "Mostrar un GIF al agitar la ventana de Entia (extensión Agitar)", 1 },
};
static EntiaNumber numbers[1] = {
    { "Tamaño agitar", "Tamaño del GIF al agitar, en % del lienzo: nunca se sale de él (mantener pulsado repite)",
      "%", 20, 90, 5, 50 },
};

// ---------- Configuración (agitar.cfg) ----------

static FILE *OpenConfig(const char *mode)
{
    char path[PATH_MAX_LEN];
    snprintf(path, sizeof path, "%sagitar.cfg", host->folder);
#if defined(_WIN32)
    wchar_t wpath[PATH_MAX_LEN], wmode[8];
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, PATH_MAX_LEN)) return NULL;
    if (!MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 8)) return NULL;
    return _wfopen(wpath, wmode);
#else
    return fopen(path, mode);
#endif
}

static void LoadConfig(void)
{
    FILE *f = OpenConfig("rb");
    if (f == NULL) return;
    char line[128], key[64];
    int  value;
    while (fgets(line, sizeof line, f) != NULL) {
        if (sscanf(line, " %63[^= ] = %d", key, &value) != 2) continue;
        if (strcmp(key, "agitar") == 0) toggles[0].on = value != 0;
        if (strcmp(key, "tamano") == 0 && value >= numbers[0].min && value <= numbers[0].max) numbers[0].value = value;
    }
    fclose(f);
}

static void SaveConfig(void)
{
    FILE *f = OpenConfig("wb");
    if (f == NULL) return;
    fprintf(f, "# Extensión Agitar de Entia (se puede borrar)\nagitar = %d\ntamano = %d\n", toggles[0].on, numbers[0].value);
    fclose(f);
}

// ---------- Notar la agitación (Windows) ----------

#if defined(_WIN32)

// Agitar = arrastrar la ventana cambiando de sentido varias veces en poco tiempo. Se escuchan
// los mensajes de movimiento (WM_MOVING), que llegan también mientras se arrastra.
// Aquí no se hace nada pesado: el GIF ya está preparado de antes, en segundo plano
#define SHAKE_REVERSALS  4      // cambios de sentido necesarios...
#define SHAKE_WINDOW_MS  1500   // ...dentro de este tiempo
#define SHAKE_MIN_STEP   12     // recorrido mínimo (píxeles) para contar un cambio de sentido

static HWND      window       = NULL;
static WNDPROC   originalProc = NULL;
static LONG      lastX, lastY, turnX, turnY;
static int       dirX, dirY;
static ULONGLONG turns[SHAKE_REVERSALS];
static int       turnCount;

static void Shaking(void)
{
    if (!toggles[0].on) return;
    if (GifAnimShowing()) GifAnimKeep(HOLD_SECONDS);   // sigue agitando: se queda
    else                  GifAnimShow(HOLD_SECONDS);
}

static void NoteTurn(void)
{
    ULONGLONG now = GetTickCount64();
    memmove(turns, turns + 1, sizeof turns - sizeof turns[0]);
    turns[SHAKE_REVERSALS - 1] = now;
    if (turnCount < SHAKE_REVERSALS) turnCount++;
    if (turnCount == SHAKE_REVERSALS && now - turns[0] <= SHAKE_WINDOW_MS) Shaking();
}

static void TrackAxis(LONG pos, LONG *last, LONG *turnAt, int *dir)
{
    int step = (pos > *last) ? 1 : (pos < *last) ? -1 : 0;
    *last = pos;
    if (step == 0) return;
    if (*dir == 0) { *dir = step; *turnAt = pos; return; }
    if (step != *dir) {
        if (labs(pos - *turnAt) >= SHAKE_MIN_STEP) NoteTurn();
        *dir    = step;
        *turnAt = pos;
    }
}

static LRESULT CALLBACK WatchProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
        case WM_ENTERSIZEMOVE: {
            RECT r;
            turnCount = 0;
            dirX = dirY = 0;
            if (GetWindowRect(hwnd, &r)) { lastX = turnX = r.left; lastY = turnY = r.top; }
            break;
        }
        case WM_MOVING: {
            const RECT *r = (const RECT *)lParam;
            TrackAxis(r->left, &lastX, &turnX, &dirX);
            TrackAxis(r->top,  &lastY, &turnY, &dirY);
            break;
        }
        default: break;
    }
    LRESULT result = CallWindowProcW(originalProc, hwnd, msg, wParam, lParam);
    if (msg == WM_MOVE || msg == WM_SIZE) GifAnimReposition();   // el GIF sigue a Entia
    return result;
}

static void WatchWindow(void *handle)
{
    window = (HWND)handle;
    if (window != NULL) originalProc = (WNDPROC)SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)WatchProc);
}

// Muy importante: antes de que Entia suelte la extensión, su ventana vuelve a su función
// original (si no, quedaría apuntando a código que ya no existe)
static void UnwatchWindow(void)
{
    if (window != NULL && originalProc != NULL) SetWindowLongPtrW(window, GWLP_WNDPROC, (LONG_PTR)originalProc);
    window = NULL;
    originalProc = NULL;
}

#else
static void WatchWindow(void *handle) { (void)handle; }
static void UnwatchWindow(void)       { }
#endif

// ---------- Lo que Entia llama ----------

static void OnToggle(int index)
{
    (void)index;
    if (!toggles[0].on) { GifAnimHide(); GifAnimDropPrepared(); }
    SaveConfig();
}

static void OnNumber(int index)
{
    (void)index;
    GifAnimSetSizePercent(numbers[0].value);
    SaveConfig();
}

static void Frame(const EntiaFrame *f, EntiaOverlay *overlay)
{
    GifAnimFrame(f, overlay);
    // Siempre hay uno preparado (en segundo plano) para que salga al instante al agitar
    if (toggles[0].on && !GifAnimShowing()) GifAnimPrepare();
}

static void Shutdown(void)
{
    UnwatchWindow();
    GifAnimShutdown();
}

static const EntiaExtension EXTENSION = {
    .api         = ENTIA_EXTENSION_API,
    .name        = "Agitar",
    .version     = "1.0",
    .author      = "Moonlight",
    .description = "Un GIF al agitar la ventana de Entia",
    .toggles     = toggles,
    .toggleCount = 1,
    .onToggle    = OnToggle,
    .numbers     = numbers,
    .numberCount = 1,
    .onNumber    = OnNumber,
    .frame       = Frame,
    .shutdown    = Shutdown,
};

ENTIA_EXPORT const EntiaExtension *EntiaExtensionLoad(const EntiaHost *h)
{
    if (h == NULL || h->api != ENTIA_EXTENSION_API) return NULL;
    host = h;
    LoadConfig();
    char gifs[PATH_MAX_LEN];
#if defined(_WIN32)
    snprintf(gifs, sizeof gifs, "%sgifs\\", h->folder);
#else
    snprintf(gifs, sizeof gifs, "%sgifs/", h->folder);
#endif
    GifAnimInit(h, gifs, L"EntiaAgitarGif");
    GifAnimSetSizePercent(numbers[0].value);
    WatchWindow(h->window);
    return &EXTENSION;
}
