#pragma once

#include <GL/gl.h>

GLuint load_shaders(const char * vertex_file_path, const char * fragment_file_path);
GLuint load_compute_shader(const char * compute_file_path);
