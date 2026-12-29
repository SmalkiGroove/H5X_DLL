#pragma once

// Patches the game so that `on_scene_begin` runs before the 3D scene of each frame, and `on_scene_done` between it and the
// interface.
// Returns false, and changes nothing, in any other program (the map editor also loads this DLL).
bool install_game_hooks(void (*on_scene_begin)(), void (*on_scene_done)());

// End of the frame: a scene drawn without an interface after it is forgotten
void game_frame_end();
