#pragma once

// What the game shows, for the look of each place (LOOKS in H5X_Shader.fx, same order) and the direction of the sun.
enum Place {
    PLACE_OTHER,                                                // menus, other screens
    PLACE_GRASS, PLACE_DIRT, PLACE_SAND, PLACE_SNOW, PLACE_LAVA, PLACE_SUBTERRANEAN, PLACE_DWARVEN_MINES, PLACE_TAIGA,
    PLACE_WASTELAND,
    PLACE_HAVEN, PLACE_PRESERVE, PLACE_ACADEMY, PLACE_DUNGEON, PLACE_NECROPOLIS, PLACE_INFERNO, PLACE_FORTRESS,
    PLACE_STRONGHOLD,
    PLACE_COUNT
};

struct Camera {
    float position[3], right[3], up[3], forward[3];             // of the world, z up
    float scale[2], center[2];                                  // on the screen, as in SceneEffect
    // Point of the ground seen at a place of the screen (-1 to 1, y up), false above the horizon
    bool ground_at(float x, float y, float height, float point[3], float& distance) const;
};

struct GameScene {
    float places[PLACE_COUNT] = { 1 };                          // part of each one, sum 1
    float sunlight[3] = { 0, 0, -1 };                           // direction the light goes
    float sun_color[3] = {};
    bool has_sun = false;
    bool is_town = false;
    float clouds = 0;                                           // of their shadows: 1 on the surface of a map, 0 underground and elsewhere
    bool weather = false;                                       // rain, snow... can fall: battlefields, surface of a map
    bool has_ground = false;                                    // a map or a battlefield, with the terrain under it
};

const float TILE_SIZE = 2.0f;                                   // of a map tile, in the world
const float GROUND_HEIGHT = 2.0f;                               // of the maps, outside water and plateaus

void set_drawn_screen(void* screen);                            // the NUI::CBaseScreen whose 3D scene was just drawn
const GameScene& read_game_scene(const Camera& camera);         // once per frame, after the scene is drawn
const GameScene& shown_game_scene();                            // the last one read
void set_test_place(int place);                                 // test program: a place without the game
