/* AppRecipes.DryRooms.asi 1.0.0: no rain and no puddles in rooms that are part of the map, in GTA San Andreas 1.0 US with Proper Shaders.
 *
 * Open San Andreas knows its rooms and those of other mods from [Indoor.Name] sections, with a Box and sometimes a Rotation around the middle
 * of the box. While the player is in one, it switches off the rain of the game. Proper Shaders draws rain and puddles itself, everywhere except
 * in the map's zones without rain (attribute zones with the flag 8). A room has no such zone, so it rains there.
 *
 * The game has space for LIMIT zones, too few for every room. So we take SLOTS places at the end of the list, and keep the closest rooms in
 * them. We look again when the camera has moved STEP metres. The zones have whole metres, so they reach up to about 1.5 m past a room. */

#include <windows.h>
#include "plugin_log.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { int16_t x, y, first_x, first_y, second_x, second_y, bottom, top, flags; } Zone; /* a corner and the two sides from it */
_Static_assert(sizeof(Zone) == 18, "the size of a zone in the game");
typedef void(__cdecl *Function)(void);

#ifndef DRY_TEST
#define GAME_PROCESS_CALL ((uint8_t *)0x53E981u) /* in Idle: call CGame::Process */
#define ZONES ((Zone *)0xC81F50u)                /* CCullZones::aAttributeZones */
#define ZONE_COUNT (*(int32_t *)0xC87AC8u)
#define CAMERA ((const float *)0xB6F9CCu)
#endif
#define LIMIT 1300
#define NO_RAIN 8
#define SLOTS 8
#define STEP 4.0f
#define NEAR_ROOM 200.0f /* metres from the camera to the middle of a room */
#define MOST_ROOMS 512

typedef struct { float x, y; Zone zone; } Room;
static Room g_rooms[MOST_ROOMS];
static int g_count;
static int g_first = -1; /* our first place in the list of the game */
static float g_x, g_y;   /* the camera when we looked last */
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

/* As the game does it: the point is between the ends of both sides. */
static int is_in(const Zone *z, float x, float y) {
    float dx = x - z->x, dy = y - z->y, a = dx * z->first_x + dy * z->first_y, b = dx * z->second_x + dy * z->second_y;
    return a >= -0.01f && a <= (float)(z->first_x * z->first_x + z->first_y * z->first_y) + 0.01f && b >= -0.01f &&
           b <= (float)(z->second_x * z->second_x + z->second_y * z->second_y) + 0.01f;
}

/* The smallest zone of whole metres that we find around a box. */
static int make_room(const float *low, const float *high, float degrees, Room *room) {
    float half_x = (high[0] - low[0]) / 2, half_y = (high[1] - low[1]) / 2, c = cosf(degrees * 0.01745329f), s = sinf(degrees * 0.01745329f);
    if (!(half_x > 0 && half_y > 0 && high[2] > low[2]) || half_x > 200 || half_y > 200) return 0;
    room->x = low[0] + half_x;
    room->y = low[1] + half_y;
    for (int step = 0; step <= 40; step++) {
        float w = half_x + (float)step * 0.05f, d = half_y + (float)step * 0.05f;
        Zone z = {(int16_t)lroundf(room->x - w * c + d * s), (int16_t)lroundf(room->y - w * s - d * c), (int16_t)lroundf(2 * w * c), (int16_t)lroundf(2 * w * s),
                  (int16_t)lroundf(-2 * d * s), (int16_t)lroundf(2 * d * c), (int16_t)floorf(low[2]), (int16_t)ceilf(high[2]), NO_RAIN};
        int inside = 1;
        for (int i = 0; i < 4; i++) {
            float a = i & 1 ? half_x : -half_x, b = i & 2 ? half_y : -half_y;
            inside &= is_in(&z, room->x + a * c - b * s, room->y + a * s + b * c);
        }
        if (inside) {
            room->zone = z;
            return 1;
        }
    }
    return 0;
}

static void read_rooms(const char *path) {
    char line[512];
    float low[3] = {0}, high[3] = {0}, degrees = 0;
    int in_room = 0, has_box = 0, more;
    FILE *f = fopen(path, "r");
    if (!f) return;
    do {
        more = fgets(line, sizeof line, f) != NULL;
        if (!more || line[0] == '[') {
            if (in_room && has_box && g_count < MOST_ROOMS) g_count += make_room(low, high, degrees, &g_rooms[g_count]);
            in_room = more && !strncmp(line, "[Indoor.", 8);
            has_box = 0;
            degrees = 0;
        } else if (in_room && sscanf(line, "Box = %f , %f , %f , %f , %f , %f", &low[0], &low[1], &low[2], &high[0], &high[1], &high[2]) == 6) has_box = 1;
        else if (in_room) sscanf(line, "Rotation = %f", &degrees);
    } while (more);
    fclose(f);
}

/* Take our places at the end of the list. When the game has made its list again, we take new ones. */
static int take_places(void) {
    if (g_first >= 0 && ZONE_COUNT == g_first + SLOTS) return 1;
    if (ZONE_COUNT < 1) return 0; /* the map is not loaded yet */
    if (g_first >= 0 && ZONE_COUNT > g_first + SLOTS) memset(&ZONES[g_first], 0, SLOTS * sizeof(Zone));
    g_first = -1;
    if (ZONE_COUNT + SLOTS > LIMIT) {
        static int told;
        if (!told++) log_line("The map has %d zones, so there is no room for ours: it rains in rooms.", ZONE_COUNT);
        return 0;
    }
    g_first = ZONE_COUNT;
    memset(&ZONES[g_first], 0, SLOTS * sizeof(Zone));
    ZONE_COUNT += SLOTS;
    g_x = 1e9f;
    log_line("Places %d to %d of %d are for the closest of %d rooms.", g_first, g_first + SLOTS - 1, LIMIT, g_count);
    return 1;
}

static void keep_rooms_dry(void) {
    if (!g_count || !take_places()) return;
    float x = CAMERA[0], y = CAMERA[1];
    if (fabsf(x - g_x) < STEP && fabsf(y - g_y) < STEP) return;
    g_x = x;
    g_y = y;
    int closest[SLOTS], count = 0;
    float distance[SLOTS];
    for (int i = 0; i < g_count; i++) {
        float dx = g_rooms[i].x - x, dy = g_rooms[i].y - y, d = dx * dx + dy * dy;
        if (d > NEAR_ROOM * NEAR_ROOM || (count == SLOTS && d >= distance[count - 1])) continue;
        int at = count < SLOTS ? count++ : SLOTS - 1;
        for (; at > 0 && distance[at - 1] > d; at--) {
            distance[at] = distance[at - 1];
            closest[at] = closest[at - 1];
        }
        distance[at] = d;
        closest[at] = i;
    }
    for (int i = 0; i < SLOTS; i++) {
        if (i < count) ZONES[g_first + i] = g_rooms[closest[i]].zone;
        else memset(&ZONES[g_first + i], 0, sizeof(Zone));
    }
}

#ifndef DRY_TEST
static Function g_process;

static void __cdecl process_hook(void) {
    g_process();
    keep_rooms_dry();
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    char path[MAX_PATH * 2], folder[MAX_PATH];
    DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
    char *dot = strrchr(g_log, '.'), *slash;
    if (!n || n >= MAX_PATH || !dot) return TRUE;
    strcpy(folder, g_log);
    strcpy(dot, ".log");
    /* The folder of this add-on is next to those of the mods with rooms. */
    for (int i = 0; i < 2; i++)
        if ((slash = strrchr(folder, '\\'))) *slash = 0;
    static const char *const files[] = {"OSA\\OSAScripts.ini", "App Recipes Walk-in Rooms\\OSAAddon.ini"};
    for (int i = 0; i < 2; i++) {
        snprintf(path, sizeof path, "%s\\%s", folder, files[i]);
        read_rooms(path);
    }
    uint8_t *code = GAME_PROCESS_CALL;
    DWORD protection;
    if (code[0] == 0xE8 && VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) {
        int32_t *offset = (int32_t *)(void *)(code + 1);
        g_process = (Function)(void *)(code + 5 + *offset);
        *offset = (int32_t)((uint8_t *)(void *)process_hook - (code + 5));
        VirtualProtect(code, 5, protection, &protection);
        FlushInstructionCache(GetCurrentProcess(), code, 5);
    }
    log_line("1.0.0 %s, rooms: %d.", g_process ? "on" : "off, because this is not the game version that we expect", g_count);
    return TRUE;
}
#endif
