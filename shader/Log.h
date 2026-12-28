#pragma once

// Writes a line to H5X_Shader.log, next to the DLL (truncated on each launch)
void shader_log(const char* format, ...);

// Full path of a file next to the DLL
void path_next_to_dll(const char* file_name, char* path, unsigned path_size);
