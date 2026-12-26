#pragma once
#include "display.hpp"
#include <string>
#include <vector>

inline constexpr float pi = 3.141592654f;
using Rows = std::vector<std::string>;

namespace gfx {
void translate(float x, float y, float z);
void scale(float k);
void rotate(float degrees, float x, float y, float z);
void push();
void pop();
void ortho(float l, float r, float b, float t);
void perspective(double l, double r, double b, double t, double n, double f);
void sceneLight();
void textured(bool enabled);
void color(float r, float g, float b, float a = 1);
void beginQuads();
void uv(float u, float v);
void vertex(float x, float y, float z = 0);
void endQuads();
} // namespace gfx

// Release with a live context. After loss, invalidate handles without deleting them.
void releaseGLResources();
void resetGLResources();

void bind(int n, bool keyed = false);
void flat();
void sprite(int n, float x, float y, float w, float h, int sx, int sy, int sw, int sh, bool keyed = true);
void fade(float alpha);
void scene(float x, float z, float pitch, float yaw, float distance, float target = 0, float offset = 0);
void positionPreview(float scale, float x, float z);
float previewScale(const Rows& rows, float cx, float cz);
void model(int id, float x, float y, float z, float size, float yaw, float roll = 0, bool ground = true);
void shadow(float x, float z, float width);
void billboard(int id, float x, float y, float z, float size, float pitch, float yaw, float opacity = 1,
               int tile = -1);
void terrain(const Rows& rows, int level, bool preview);
