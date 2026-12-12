// Agitar — extensión para Entia
// © 2026 Moonlight
// SPDX-License-Identifier: MIT

// ============================================================================================
//  Extensión «Agitar» para Entia
// ============================================================================================
//  Al agitar la ventana de Entia sale un GIF de la carpeta gifs mientras se agita, y se queda
//  unos segundos más al dejar de agitarla.
//  Qué GIF sale: todos por turnos (por orden alfabético o al azar, sin repetir hasta que hayan
//  salido todos) o siempre uno, elegido de la carpeta gifs.
//  En la pestaña Extensiones de Entia: «Activar», el desplegable «GIF» (En orden / Al azar /
//  Un solo GIF) y «Tamaño agitar» (en % del lienzo; al cambiarlo se ve el GIF un momento). Con
//  «Activar» apagado, el desplegable y el tamaño salen en gris.
//  Los ajustes se guardan en agitar.cfg, en la carpeta de la extensión.
//  Detectar la agitación es de Windows (en otros sistemas, por ahora, no hace nada).

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entia_extension.h"
#include "gifanim.h"

#include <time.h>

#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #include <commdlg.h>
#endif

#define HOLD_SECONDS 4.0   // lo que se queda el GIF al dejar de agitar
#define PREVIEW_HOLD 1.5   // al cambiar el tamaño, el GIF se ve hasta 1,5 s después de la última pulsación
#define PATH_MAX_LEN 1024
#define NAME_LEN     128
#define BAG_MAX      64

static const EntiaHost *host;
static char gifFolder[PATH_MAX_LEN];

static EntiaToggle toggles[1] = {
    { "Activar", "Mostrar un GIF al agitar la ventana de Entia", 1 },
};

enum { MODE_ORDER, MODE_RANDOM, MODE_ONE, MODE_COUNT };   // opciones del desplegable «GIF»
static char modeTooltip[NAME_LEN + 300];   // (dice qué GIF está elegido: cambia sobre la marcha)
static const char *const MODE_NAMES[MODE_COUNT] = { "En orden", "Al azar", "Un solo GIF" };
static EntiaChoice choices[1] = {
    { "GIF", modeTooltip, MODE_NAMES, MODE_COUNT, MODE_ORDER },
};
#define MODE (choices[0].selected)

static char chosen[NAME_LEN];      // el GIF de «Un solo GIF» (nombre dentro de gifs)

static void UpdateModeTooltip(void)
{
    if (MODE == MODE_ONE && chosen[0] != '\0')
        snprintf(modeTooltip, sizeof modeTooltip,
                 "Qué GIF sale: siempre «%.100s». Para cambiarlo, vuelve a elegir «Un solo GIF»", chosen);
    else
        snprintf(modeTooltip, sizeof modeTooltip,
                 "Qué GIF sale. En orden: todos, por orden alfabético. Al azar: todos, sin repetir hasta que "
                 "hayan salido todos. Un solo GIF: siempre el mismo, elegido de la carpeta gifs");
}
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
    char line[NAME_LEN + 64], key[64];
    int  value;
    while (fgets(line, sizeof line, f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "gif_elegido = ", 14) == 0) { snprintf(chosen, sizeof chosen, "%.127s", line + 14); continue; }
        if (sscanf(line, " %63[^= ] = %d", key, &value) != 2) continue;
        if (strcmp(key, "agitar") == 0) toggles[0].on = value != 0;
        if (strcmp(key, "modo") == 0 && value >= 0 && value < MODE_COUNT) MODE = value;
        if (strcmp(key, "tamano") == 0 && value >= numbers[0].min && value <= numbers[0].max) numbers[0].value = value;
    }
    fclose(f);
    if (chosen[0] == '\0' && MODE == MODE_ONE) MODE = MODE_ORDER;   // (sin GIF elegido no tiene sentido)
}

static void SaveConfig(void)
{
    FILE *f = OpenConfig("wb");
    if (f == NULL) return;
    fprintf(f, "# Extensión Agitar de Entia (se puede borrar)\nagitar = %d\nmodo = %d\ntamano = %d\ngif_elegido = %s\n",
            toggles[0].on, MODE, numbers[0].value, chosen);
    fclose(f);
}

// ---------- Qué GIF toca ----------
// 'candidate' es el que saldrá la próxima vez: se elige al prepararlo y solo se da por "salido"
// cuando de verdad sale al agitar (la vista previa del tamaño no cuenta)

static char lastShown[NAME_LEN];    // el último que salió
static char candidate[NAME_LEN];    // el que toca ("" = aún sin elegir)
static char bag[BAG_MAX][NAME_LEN]; // al azar: los que faltan por salir en esta vuelta
static int  bagCount = 0;

static void Swap(char *a, char *b)
{
    char tmp[NAME_LEN];
    memcpy(tmp, a, NAME_LEN);
    memcpy(a, b, NAME_LEN);
    memcpy(b, tmp, NAME_LEN);
}

static void RefillBag(void)
{
    int n = GifAnimCount();
    if (n > BAG_MAX) n = BAG_MAX;
    bagCount = 0;
    for (int i = 0; i < n; i++) snprintf(bag[bagCount++], NAME_LEN, "%.127s", GifAnimName(i));
    for (int i = bagCount - 1; i > 0; i--) Swap(bag[i], bag[rand() % (i + 1)]);   // barajar
    // Que la vuelta nueva no empiece por el último que salió (se saca del final)
    if (bagCount > 1 && strcmp(bag[bagCount - 1], lastShown) == 0) Swap(bag[0], bag[bagCount - 1]);
}

static void SetCandidate(const char *name) { snprintf(candidate, sizeof candidate, "%.127s", name); }

static void PickNext(void)
{
    int n = GifAnimCount();
    candidate[0] = '\0';
    if (n == 0) return;

    if (MODE == MODE_ONE && GifAnimFind(chosen) >= 0) {   // siempre el mismo
        SetCandidate(chosen);
        return;
    }
    if (MODE == MODE_RANDOM) {   // al azar, sin repetir hasta que salgan todos
        for (int round = 0; round < 2; round++) {
            while (bagCount > 0) {
                const char *name = bag[--bagCount];
                if (GifAnimFind(name) >= 0) { SetCandidate(name); return; }
            }
            RefillBag();
        }
        return;
    }
    // Por orden alfabético: el siguiente al último que salió (y después, otra vez el primero)
    for (int i = 0; i < n; i++)
        if (strcmp(GifAnimName(i), lastShown) > 0) { SetCandidate(GifAnimName(i)); return; }
    SetCandidate(GifAnimName(0));
}

static int ChooseGif(void)   // (lo llama gifanim cada vez que prepara uno)
{
    if (candidate[0] == '\0' || GifAnimFind(candidate) < 0) PickNext();
    int index = GifAnimFind(candidate);
    return index >= 0 ? index : 0;
}

#if defined(_WIN32)   // (agitar solo se nota en Windows)
static void MarkShown(void)
{
    snprintf(lastShown, sizeof lastShown, "%s", candidate);
    candidate[0] = '\0';
}
#endif

static void ResetChoice(void)
{
    candidate[0] = '\0';
    bagCount     = 0;
    if (!GifAnimShowing()) GifAnimDropPrepared();
}

// ---------- Elegir el GIF (ventana Abrir de Windows, en la carpeta gifs) ----------

static bool ChooseFromFolder(void)
{
#if defined(_WIN32)
    wchar_t dir[PATH_MAX_LEN], file[PATH_MAX_LEN] = L"";
    if (!MultiByteToWideChar(CP_UTF8, 0, gifFolder, -1, dir, PATH_MAX_LEN)) return false;
    size_t len = wcslen(dir);
    if (len > 0 && (dir[len - 1] == L'\\' || dir[len - 1] == L'/')) dir[--len] = L'\0';
    CreateDirectoryW(dir, NULL);   // (por si aún no existe)

    OPENFILENAMEW ofn = { 0 };
    ofn.lStructSize     = sizeof ofn;
    ofn.hwndOwner       = (HWND)host->window;
    ofn.lpstrFilter     = L"GIF (*.gif)\0*.gif\0";
    ofn.lpstrFile       = file;
    ofn.nMaxFile        = PATH_MAX_LEN;
    ofn.lpstrInitialDir = dir;
    ofn.lpstrTitle      = L"Elegir el GIF al agitar (de la carpeta gifs)";
    ofn.Flags           = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    if (!GetOpenFileNameW(&ofn)) return false;   // cancelado

    // Tiene que estar en la carpeta gifs de la extensión (es donde se buscan)
    wchar_t *slash = wcsrchr(file, L'\\');
    if (slash == NULL) return false;
    *slash = L'\0';
    if (_wcsicmp(file, dir) != 0) {
        host->notice("Ese GIF no está en la carpeta gifs de la extensión: cópialo ahí y vuelve a elegirlo", 1);
        return false;
    }
    char name[NAME_LEN];
    if (!WideCharToMultiByte(CP_UTF8, 0, slash + 1, -1, name, sizeof name, NULL, NULL)) return false;
    GifAnimRescan();   // (puede que lo acaben de poner)
    if (GifAnimFind(name) < 0) {
        char text[NAME_LEN + 260];
        const char *why = GifAnimRejectedWhy(name);
        if (why != NULL) snprintf(text, sizeof text, "«%.100s» no se puede usar: %.200s", name, why);
        else             snprintf(text, sizeof text, "«%.100s» no se puede usar (el nombre debe acabar en .gif, en minúsculas)", name);
        host->notice(text, 1);
        return false;
    }
    snprintf(chosen, sizeof chosen, "%s", name);
    return true;
#else
    host->notice("Elegir un GIF por ahora solo funciona en Windows", 1);
    return false;
#endif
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
    if (GifAnimShowing()) {                 // sigue agitando (o se veía la vista previa): se queda
        if (GifAnimPreviewing()) MarkShown();
        GifAnimKeep(HOLD_SECONDS);
    } else {
        MarkShown();                        // (el que sale es el que tocaba)
        GifAnimShow(HOLD_SECONDS);
    }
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
    GifAnimPreview(PREVIEW_HOLD);   // para ver cómo queda
    SaveConfig();
}

// Desplegable «GIF». «Un solo GIF» abre la ventana de elegir: si se cancela, se rechaza (la
// lista sigue abierta y se queda lo que había). Elegirlo otra vez sirve para cambiar de GIF
static int OnChoice(int index, int option)
{
    (void)index;
    if (option == MODE_ONE) {
        if (!ChooseFromFolder()) return 0;
        char text[NAME_LEN + 40];
        snprintf(text, sizeof text, "Saldrá siempre «%.100s»", chosen);
        host->notice(text, 0);
    } else if (option != MODE) {
        host->notice(option == MODE_RANDOM ? "Saldrán todos los GIF, al azar" : "Saldrán todos los GIF, por orden", 0);
    }
    MODE = option;   // (Entia también lo hace al aceptar; aquí, para guardarlo ya)
    UpdateModeTooltip();
    ResetChoice();
    SaveConfig();
    return 1;
}

// Con «Activar» apagado, el desplegable y el tamaño salen en gris
static int IsEnabled(int kind, int index)
{
    (void)index;
    return kind == ENTIA_CONTROL_TOGGLE || toggles[0].on;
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
    .version     = "1.1",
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
    .choices     = choices,
    .choiceCount = 1,
    .onChoice    = OnChoice,
    .isEnabled   = IsEnabled,
};

ENTIA_EXPORT const EntiaExtension *EntiaExtensionLoad(const EntiaHost *h)
{
    if (h == NULL || h->api < ENTIA_EXTENSION_API) return NULL;   // (Entia anterior a la 0.28: sin desplegables)
    host = h;
    srand((unsigned)time(NULL));
    LoadConfig();
    UpdateModeTooltip();
#if defined(_WIN32)
    snprintf(gifFolder, sizeof gifFolder, "%sgifs\\", h->folder);
#else
    snprintf(gifFolder, sizeof gifFolder, "%sgifs/", h->folder);
#endif
    GifAnimInit(h, gifFolder, L"EntiaAgitarGif");
    GifAnimSetChooser(ChooseGif);
    GifAnimSetSizePercent(numbers[0].value);
    WatchWindow(h->window);
    return &EXTENSION;
}
