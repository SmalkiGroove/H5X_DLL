#include <windows.h>
#include <math.h>
#include <string.h>
#include "GameScene.h"
#include "Log.h"

// Read from the objects of H5X.exe (absolute addresses, no ASLR), never written:
//   screen     +0x94 scenes, 0x2C bytes each, +0xB4 current one: on the adventure map, the floor
//   scene      +0x04 -> +0x7C NDb::SAmbientLight: +0x64 light color, +0xA4 pitch (0 = from above), +0xA8 yaw, degrees
//   adventure  +0x5F4 controller, +0x18 world; world vtable +0x28 (floor), floor vtable +0x5C terrain
//   combat     +0x2A0 NWorld::CCombat, +0x34 terrain of the battlefield
//   town       +0x2F0 -> +0x08 town, vtable +0xD4 its type (TOWN_HEAVEN = 3)
//   terrain    +0x08 data, +0x14: width, height, layers [begin, end) of 0x18 bytes in paint order: +0x00 weights,
//              +0x10 link to the NDb::SAdvMapTile, +0x60 its type (AdvMapTileType)
static const DWORD ADVENTURE_SCREEN = 0x00E230E4, COMBAT_SCREEN = 0x00E1DA84, TOWN_SCREEN = 0x00E2A64C;     // vtables
static const DWORD TERRAIN = 0x00E153F4, TOWN = 0x00E95844, AMBIENT_LIGHT = 0x00E90370;
static const DWORD LAYER_WEIGHT = 0x00C0FF70;       // thiscall(float x, float y) on a layer -> byte
static const DWORD LINK_OBJECT = 0x004A4C20;        // thiscall on a link -> the database object

static const DWORD READ_EVERY = 200;                // ms
static const float BLEND_TIME = 0.6f;               // seconds, when the camera moves over another terrain

static BYTE* screen;
static bool failed;
static GameScene shown;

void set_drawn_screen(void* drawn) { screen = (BYTE*)drawn; }

static DWORD vtable(const void* object) { return object ? *(const DWORD*)object : 0; }

template <class Result, class... Arguments> static Result call(void* object, DWORD function, Arguments... arguments) {
    return ((Result(__thiscall*)(void*, Arguments...))function)(object, arguments...);
}
template <class Result, class... Arguments> static Result call_slot(void* object, DWORD slot, Arguments... arguments) {
    return call<Result>(object, *(DWORD*)(vtable(object) + slot), arguments...);
}

bool Camera::ground_at(float x, float y, float height, float point[3], float& distance) const {
    float side = (x - center[0]) / scale[0], above = (y - center[1]) / scale[1], ray[3];
    for (int i = 0; i < 3; i++) ray[i] = forward[i] + right[i] * side + up[i] * above;
    if (ray[2] > -0.02f) return false;
    distance = (height - position[2]) / ray[2];
    for (int i = 0; i < 3; i++) point[i] = position[i] + ray[i] * distance;
    return distance > 0;
}

// The place of a point of the map, PLACE_OTHER for a road, water or outside
static int place_at(BYTE* layers, int x, int y) {
    if (x < 0 || y < 0 || x >= *(int*)layers || y >= *(int*)(layers + 4)) return PLACE_OTHER;
    // from the top layer down: what is left visible under the ones above
    float parts[PLACE_COUNT] = {}, visible = 1;
    BYTE *begin = *(BYTE**)(layers + 8), *end = *(BYTE**)(layers + 0xC);
    for (BYTE* layer = end; layer != begin && visible > 0.05f;) {
        layer -= 0x18;
        BYTE* tile = call<BYTE*>(layer + 0x10, LINK_OBJECT);
        if (!tile) continue;
        float part = call<BYTE>(layer, LAYER_WEIGHT, x + 0.5f, y + 0.5f) / 255.0f * visible;
        visible -= part;
        static const int places[] = { PLACE_DIRT, PLACE_GRASS, PLACE_SAND, PLACE_SNOW, PLACE_LAVA, PLACE_SUBTERRANEAN,
                                      PLACE_OTHER, PLACE_OTHER, PLACE_OTHER, PLACE_OTHER, PLACE_OTHER, PLACE_OTHER,
                                      PLACE_DWARVEN_MINES, PLACE_TAIGA, PLACE_WASTELAND };
        DWORD type = *(DWORD*)(tile + 0x60);
        if (type < ARRAYSIZE(places)) parts[places[type]] += part;
    }
    int best = PLACE_OTHER;
    for (int i = 0; i < PLACE_COUNT; i++) if (parts[i] > parts[best]) best = i;
    return best;
}

// Shares the look between the terrains of the visible ground
static void read_terrain(void* terrain, const Camera& camera, GameScene& scene) {
    if (vtable(terrain) != TERRAIN) return;
    BYTE* data = *(BYTE**)((BYTE*)terrain + 0x08);
    if (!data) return;
    scene.has_ground = true;
    int counts[PLACE_COUNT] = {}, total = 0;
    for (int row = 0; row < 6; row++) for (int column = 0; column < 7; column++) {
        float point[3], distance;
        if (!camera.ground_at((column - 3) * 0.3f, (row - 2.5f) * 0.36f, GROUND_HEIGHT, point, distance)) continue;
        int place = place_at(data + 0x14, (int)floorf(point[0] / TILE_SIZE), (int)floorf(point[1] / TILE_SIZE));
        if (place != PLACE_OTHER) counts[place]++, total++;
    }
    if (!total) return;
    for (int i = 0; i < PLACE_COUNT; i++) scene.places[i] = (float)counts[i] / total;
}

static void read_light(BYTE* scenes, int current, GameScene& scene) {
    BYTE* view = scenes ? *(BYTE**)(scenes + current * 0x2C + 4) : nullptr;
    BYTE* light = view ? *(BYTE**)(view + 0x7C) : nullptr;
    if (vtable(light) != AMBIENT_LIGHT) return;
    const float DEGREE = 3.14159265f / 180;
    float pitch = *(float*)(light + 0xA4) * DEGREE, yaw = *(float*)(light + 0xA8) * DEGREE;
    scene.sunlight[0] = cosf(yaw) * sinf(pitch);            // as the game does (0x00B72270)
    scene.sunlight[1] = sinf(yaw) * sinf(pitch);
    scene.sunlight[2] = -cosf(pitch);
    memcpy(scene.sun_color, light + 0x64, sizeof scene.sun_color);
    scene.has_sun = true;
}

static void read_screen(const Camera& camera, GameScene& scene) {
    int current = *(int*)(screen + 0xB4);
    read_light(*(BYTE**)(screen + 0x94), current, scene);
    if (vtable(screen) == ADVENTURE_SCREEN) {
        BYTE* controller = *(BYTE**)(screen + 0x5F4);
        void* world = controller ? *(void**)(controller + 0x18) : nullptr;
        void* floor = world ? call_slot<void*>(world, 0x28, current) : nullptr;
        if (floor) read_terrain(call_slot<void*>(floor, 0x5C), camera, scene);
        scene.weather = floor && current == 0;
        if (scene.weather) scene.clouds = 1 - scene.places[PLACE_SUBTERRANEAN] - scene.places[PLACE_DWARVEN_MINES];
    }
    else if (vtable(screen) == COMBAT_SCREEN) {
        BYTE* combat = *(BYTE**)(screen + 0x2A0);
        if (combat) read_terrain(*(void**)(combat + 0x34), camera, scene);
        scene.weather = combat != nullptr;
    }
    else if (vtable(screen) == TOWN_SCREEN) {
        BYTE* holder = *(BYTE**)(screen + 0x2F0);
        void* town = holder ? *(void**)(holder + 8) : nullptr;
        int type = vtable(town) == TOWN ? call_slot<int>(town, 0xD4) - 3 : -1;
        if (type >= 0 && PLACE_HAVEN + type < PLACE_COUNT) {
            scene.is_town = true;
            scene.places[PLACE_OTHER] = 0;
            scene.places[PLACE_HAVEN + type] = 1;
        }
    }
}

static bool try_read(const Camera& camera, GameScene& scene) {
    __try {
        read_screen(camera, scene);
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

const GameScene& read_game_scene(const Camera& camera) {
    static GameScene target;
    static BYTE* last_screen;
    static DWORD last_read, last_frame;
    if (failed || !screen) return shown;

    DWORD now = GetTickCount();
    bool changed = screen != last_screen;
    if (changed || now - last_read >= READ_EVERY) {
        GameScene scene;
        if (!try_read(camera, scene)) {
            failed = true;                                  // the same look everywhere, as without this file
            shader_log("could not read the place shown: one look for all");
            return shown = GameScene();
        }
        last_read = now;
        target = scene;
    }
    float part = changed ? 1.0f : 1.0f - expf(-(float)(now - last_frame) / 1000.0f / BLEND_TIME);
    GameScene blended = target;
    for (int i = 0; i < PLACE_COUNT; i++) blended.places[i] = shown.places[i] + (target.places[i] - shown.places[i]) * part;
    last_screen = screen;
    last_frame = now;
    return shown = blended;
}

const GameScene& shown_game_scene() { return shown; }

void set_test_place(int place) {
    shown.places[PLACE_OTHER] = 0;
    shown.places[place] = 1;
    shown.has_sun = shown.has_ground = true;
    shown.clouds = 1;
    shown.weather = true;
    const float direction[3] = { 0.45f, 0.35f, -0.82f }, color[3] = { 0.58f, 0.46f, 0.29f };
    memcpy(shown.sunlight, direction, sizeof direction);
    memcpy(shown.sun_color, color, sizeof color);
}
