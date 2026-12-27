/* Tests dry_rooms.c with the real settings: test_dry_rooms <OSAScripts.ini> <OSAAddon.ini> */
#define DRY_TEST
#include <stdint.h>
static int32_t test_count;
static float test_camera[3];
#define ZONES test_zones
#define ZONE_COUNT test_count
#define CAMERA test_camera
static struct { int16_t v[9]; } test_storage[1310];
#define test_zones ((Zone *)(void *)test_storage)
#include "dry_rooms.c"

static int failed;
static void check(int ok, const char *what) { printf("%-6s %s\n", ok ? "ok" : "FAILED", what); failed += !ok; }
static int is_dry(float x, float y, float z) {
    for (int i = 0; i < test_count; i++) {
        const Zone *a = &ZONES[i];
        if (a->flags & NO_RAIN && z >= a->bottom && z <= a->top && is_in(a, x, y)) return 1;
    }
    return 0;
}
static void go(float x, float y) { test_camera[0] = x; test_camera[1] = y; keep_rooms_dry(); }

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    strcpy(g_log, "test_dry_rooms.log");
    read_rooms(argv[1]);
    int osa = g_count;
    read_rooms(argv[2]);
    printf("       %d rooms of Open San Andreas, %d of ours\n", osa, g_count - osa);
    check(osa > 50 && g_count - osa > 140, "read both files");
    float most = 0;
    for (int i = 0; i < g_count; i++) {
        const Zone *z = &g_rooms[i].zone;
        float a = hypotf(z->first_x, z->first_y), b = hypotf(z->second_x, z->second_y);
        if (a < 1 || b < 1) failed++;
        most = fmaxf(most, fmaxf(a, b));
    }
    printf("       longest side %.0f m\n", most);
    go(797, -502);
    check(test_count == 0, "nothing before the map is loaded");
    test_count = 1202;
    go(797, -502);
    check(test_count == 1210, "eight places at the end");
    check(is_dry(797, -502, 18) && is_dry(800, -492, 18), "the house in Dillimore, both wings");
    go(650, -530); /* only the eight closest rooms are in the list, so the player goes there */
    check(is_dry(667, -499, 16.4f) && is_dry(625, -571, 18), "the barber and the police nearby at the same time");
    check(!is_dry(780, -520, 18) && !is_dry(720, -540, 17), "the garden and the street stay wet");
    for (int i = 0; i < 500; i++) go(797 + (float)i, -502);
    check(test_count == 1210, "the list does not grow");
    go(-2074, -2316);
    check(is_dry(-2074, -2316, 31), "the turned house in Angel Pine");
    go(-1441, -1549);
    check(is_dry(-1441, -1549, 102) && !is_dry(-1441, -1535, 102), "the farmhouse, not its yard");
    int wet = 0;
    for (int i = 0; i < g_count; i++) {
        go(g_rooms[i].x, g_rooms[i].y);
        wet += !is_dry(g_rooms[i].x, g_rooms[i].y, (float)(g_rooms[i].zone.bottom + g_rooms[i].zone.top) / 2);
    }
    check(!wet, "every room is dry when the camera is in it");
    test_count = 1202;
    go(797, -502);
    check(test_count == 1210 && is_dry(797, -502, 18), "after loading the map again");
    test_count = 1295;
    go(700, -502);
    check(test_count == 1295, "a full list stays as it is");
    LARGE_INTEGER from, to, per;
    test_count = 1202;
    QueryPerformanceFrequency(&per);
    QueryPerformanceCounter(&from);
    for (int i = 0; i < 100000; i++) go((float)(i % 2 * 10), 0);
    QueryPerformanceCounter(&to);
    printf("       %.4f ms each time the camera has moved 4 m\n", (double)(to.QuadPart - from.QuadPart) * 1000 / (double)per.QuadPart / 100000);
    printf("%d failed\n", failed);
    return failed;
}
