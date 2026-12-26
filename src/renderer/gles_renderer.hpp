#pragma once
#include "display.hpp"

#ifdef HOPMON_GLES
namespace gfx {
void drawModel(GLuint buffer, GLsizei count);
void releaseES();
void resetES();
} // namespace gfx
#endif
