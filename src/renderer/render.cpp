#include "render.hpp"
#include "assets/content.hpp"
#include <cmath>
#include <map>

#ifdef HOPMON_GLES
#include "gles_renderer.hpp"
#else
// Keep the Windows fixed-function path for image regression tests.
namespace gfx {
void translate(float x, float y, float z) {
    glTranslatef(x, y, z);
}
void scale(float k) {
    glScalef(k, k, k);
}
void rotate(float degrees, float x, float y, float z) {
    glRotatef(degrees, x, y, z);
}
void push() {
    glPushMatrix();
}
void pop() {
    glPopMatrix();
}
void ortho(float l, float r, float b, float t) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(l, r, b, t, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
void perspective(double l, double r, double b, double t, double n, double f) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(l, r, b, t, n, f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
void sceneLight() {
    const GLfloat amb[] = {.537f, .537f, .537f, 1}, key[] = {.77f, .77f, .77f, 1}, dir[] = {-.5f, 1, .5f, 0};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, key);
    glLightfv(GL_LIGHT0, GL_POSITION, dir);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
}
void textured(bool enabled) {
    if (enabled)
        glEnable(GL_TEXTURE_2D);
    else
        glDisable(GL_TEXTURE_2D);
}
void color(float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
}
void beginQuads() {
    glBegin(GL_QUADS);
}
void uv(float u, float v) {
    glTexCoord2f(u, v);
}
void vertex(float x, float y, float z) {
    glVertex3f(x, y, z);
}
void endQuads() {
    glEnd();
}
} // namespace gfx
#endif

struct Texture {
    GLuint id = 0;
    int w = 0, h = 0;
};
struct Mesh {
    GLuint id = 0;
    GLsizei count = 0;
    float bottom = 0, top = 0;
};

// A single cache for the active GL context, shared across all callers.
struct ResourceCache {
    std::map<int, Texture> images;
    std::map<int, Mesh> meshes;
};
static ResourceCache resources;

static Texture texture(int n, bool keyed) {
    auto& tex = resources.images[keyed ? -n : n];
    if (tex.id)
        return tex;
    const auto& bytes = content::game.bitmaps.at(n);
    auto io = SDL_IOFromConstMem(bytes.data(), bytes.size());
    SDL_Surface* raw = io ? SDL_LoadBMP_IO(io, true) : nullptr;
    if (!raw)
        throw std::runtime_error("Bitmap " + std::to_string(n) + ": " + SDL_GetError());
    SDL_Surface* bmp = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    if (!bmp)
        throw std::runtime_error(SDL_GetError());
    tex.w = bmp->w;
    tex.h = bmp->h;
    auto start = (Uint8*)bmp->pixels;
    for (int y = 0; y < tex.h; y++)
        for (int x = 0; x < tex.w; x++) {
            auto p = start + y * bmp->pitch + x * 4;
            p[3] = (keyed && p[0] == start[0] && p[1] == start[1] && p[2] == start[2]) ? 0 : 255;
        }
    glGenTextures(1, &tex.id);
    glBindTexture(GL_TEXTURE_2D, tex.id);
    int filter = (n == 156 || n == 251 || n == 252 || n == 193 || n == 163) ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tex.w, tex.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, bmp->pixels);
    SDL_DestroySurface(bmp);
    return tex;
}
void bind(int n, bool keyed) {
    auto tex = texture(n, keyed);
    gfx::textured(true);
    glBindTexture(GL_TEXTURE_2D, tex.id);
}
void flat() {
    glDisable(GL_DEPTH_TEST);
    gfx::textured(false);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gfx::ortho(-display.padX, 640 + display.padX, 480 + display.padY, -display.padY);
    gfx::color(1, 1, 1, 1);
}
static void rect(float x, float y, float w, float h, float u, float v, float s, float t) {
    gfx::beginQuads();
    gfx::uv(u, v);
    gfx::vertex(x, y);
    gfx::uv(s, v);
    gfx::vertex(x + w, y);
    gfx::uv(s, t);
    gfx::vertex(x + w, y + h);
    gfx::uv(u, t);
    gfx::vertex(x, y + h);
    gfx::endQuads();
}
void sprite(int n, float x, float y, float w, float h, int sx, int sy, int sw, int sh, bool keyed) {
    auto tex = texture(n, keyed);
    bind(n, keyed);
    gfx::color(1, 1, 1, 1);
    rect(x, y, w, h, float(sx) / tex.w, float(sy) / tex.h, float(sx + sw) / tex.w, float(sy + sh) / tex.h);
}
void fade(float alpha) {
    gfx::textured(false);
    gfx::color(0, 0, 0, std::clamp(alpha, 0.f, 1.f));
    rect(-display.padX, -display.padY, 640 + 2 * display.padX, 480 + 2 * display.padY, 0, 0, 1, 1);
    gfx::color(1, 1, 1, 1);
}

// Called only after context loss. Numeric handles may already have been reused.
void resetGLResources() {
    resources.meshes.clear();
    resources.images.clear();
    display.contextLost();
#ifdef HOPMON_GLES
    gfx::resetES();
#endif
}
void releaseGLResources() {
    for (auto& it : resources.images)
        if (it.second.id)
            glDeleteTextures(1, &it.second.id);
#ifdef HOPMON_GLES
    gfx::releaseES();
    for (auto& it : resources.meshes)
        if (it.second.id)
            glDeleteBuffers(1, &it.second.id);
#else
    for (auto& it : resources.meshes)
        if (it.second.id)
            glDeleteLists(it.second.id, 1);
#endif
    display.release();
    resetGLResources();
}
static Mesh mesh(int n) {
    auto& m = resources.meshes[n];
    if (m.id)
        return m;
    const auto& v = content::game.meshes.at(n);
    for (const auto& a : v) {
        m.bottom = std::min(m.bottom, a.z);
        m.top = std::max(m.top, a.z);
    }
#ifdef HOPMON_GLES
    m.count = GLsizei(v.size());
    glGenBuffers(1, &m.id);
    glBindBuffer(GL_ARRAY_BUFFER, m.id);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(content::Vertex), v.data(), GL_STATIC_DRAW);
#else
    m.id = glGenLists(1);
    glNewList(m.id, GL_COMPILE);
    glBegin(GL_TRIANGLES);
    for (auto& a : v) {
        glColor4f(a.r + a.er, a.g + a.eg, a.b + a.eb, a.a);
        glNormal3f(a.nx, a.nz, a.ny);
        glVertex3f(a.x, a.z, a.y);
    }
    glEnd();
    glEndList();
#endif
    return m;
}
void scene(float x, float z, float pitch, float yaw, float distance, float target, float offset) {
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    gfx::textured(false);
    glDisable(GL_BLEND);
    double h = 10 * std::tan(21 * pi / 180);
    // Keep the original focal length, extending only the long axis of the view.
    double halfX = h * 4 / 3 + h * display.padX / 240, extraY = h * display.padY / 240;
    gfx::perspective(-halfX, halfX, -h * (1 - offset) - extraY, h * (1 + offset) + extraY, 10, 2000);
    gfx::translate(0, 0, -distance);
    gfx::rotate(pitch, 1, 0, 0);
    gfx::rotate(yaw, 0, 1, 0);
    gfx::translate(-x, -target, -z);
    gfx::sceneLight();
}
void positionPreview(float scale, float x, float z) {
    gfx::scale(scale);
    gfx::translate(-x, 0, -z);
}
void model(int id, float x, float y, float z, float size, float yaw, float roll, bool ground) {
    auto m = mesh(id);
    gfx::textured(false);
    gfx::push();
    gfx::translate(x, y - (ground ? m.bottom * size : 0), z);
    gfx::rotate(yaw, 0, 1, 0);
    gfx::rotate(roll, 1, 0, 0);
    gfx::scale(size);
#ifdef HOPMON_GLES
    gfx::drawModel(m.id, m.count);
#else
    glEnable(GL_LIGHTING);
    glCallList(m.id);
    glDisable(GL_LIGHTING);
#endif
    gfx::pop();
    gfx::color(1, 1, 1, 1);
}
static void groundQuad(float x, float z, float h, float half, float u, float v, float s, float t) {
    gfx::uv(u, v);
    gfx::vertex(x - half, h, z - half);
    gfx::uv(s, v);
    gfx::vertex(x + half, h, z - half);
    gfx::uv(s, t);
    gfx::vertex(x + half, h, z + half);
    gfx::uv(u, t);
    gfx::vertex(x - half, h, z + half);
}
void shadow(float x, float z, float width) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_DST_COLOR, GL_ZERO);
    bind(163);
    gfx::color(1, 1, 1);
    gfx::beginQuads();
    groundQuad(x, z, .35f, width / 2, 0, 0, 1, 1);
    gfx::endQuads();
    glDisable(GL_BLEND);
    gfx::textured(false);
}
void billboard(int id, float x, float y, float z, float size, float pitch, float yaw, float opacity,
               int tile) {
    gfx::push();
    gfx::translate(x, y, z);
    gfx::rotate(-yaw, 0, 1, 0);
    gfx::rotate(-pitch, 1, 0, 0);
    bind(id);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    gfx::color(1, 1, 1, opacity);
    float u = 0, v = 0, w = 1;
    if (tile >= 0) {
        u = (tile % 3) / 3.f;
        v = (tile / 3) / 3.f;
        w = 1 / 3.f;
    }
    rect(-size / 2, -size / 2, size, size, u, v + w, u + w, v);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    gfx::textured(false);
    gfx::color(1, 1, 1, 1);
    gfx::pop();
}
static char cell(const Rows& map, int x, int z) {
    if (z < 0 || z >= int(map.size()) || x < 0 || x >= int(map[z].size()))
        return '.';
    return map[z][x];
}
static int wall(char c) {
    return c >= '1' && c <= '3' ? c - '0' : 0;
}
// Fit every angle of the selection preview between the level strip and START.
// Bound each tile by its swept radius at both the ground and the wall top.
float previewScale(const Rows& rows, float cx, float cz) {
    if (display.mode == Display::Original)
        return .25f;
    constexpr float cosine = .8660254f, sine = .5f, distance = 500, center = 240 * (1 - .06f);
    const float focal = 240 / std::tan(21 * pi / 180);
    const float above = center - 122 + display.padY, below = 326 - center + display.padY;
    const float side = 308 + display.padX;
    float scale = .25f;
    for (int z = 0; z < int(rows.size()); z++)
        for (int x = 0; x < int(rows[z].size()); x++) {
            char c = rows[z][x];
            if (c == '.')
                continue;
            float r = std::hypot(std::abs(x * 40 - cx) + 20, std::abs(z * 40 - cz) + 20);
            float h = 40.f * wall(c);
            scale = std::min(scale, distance * below / ((focal * sine + below * cosine) * r));
            float top = focal * (cosine * h + sine * r) - above * (cosine * r - sine * h);
            if (top > 0)
                scale = std::min(scale, distance * above / top);
            scale = std::min(scale, distance * side / (focal * r + side * (cosine * r + sine * h)));
        }
    return scale;
}
void terrain(const Rows& rows, int level, bool preview) {
    int W = int(rows.front().size()), H = int(rows.size());
    gfx::color(1, 1, 1);
    if (!preview) {
        bind(193);
        gfx::beginQuads();
        int n = std::max(W, H) + 6;
        // Add whole pairs of tiles so the grid phase is unchanged at the centre.
        if (display.padX > 0 || display.padY > 0)
            n += 100;
        groundQuad((W - 1) * 20.f, (H - 1) * 20.f, -100, n * 20.f, 0, 0, float(n), float(n));
        gfx::endQuads();
    }
    bind(level <= 15 ? 156 : (level <= 30 ? 251 : 252));
    gfx::beginQuads();
    for (int z = 0; z < H; ++z)
        for (int x = 0; x < int(rows[z].size()); ++x) {
            char c = rows[z][x];
            if (c == '.')
                continue;
            int h = wall(c);
            static const std::string types = "#=*! [>]<";
            auto pos = types.find(c);
            int tile = h ? 1 : pos == std::string::npos ? 0 : int(pos) + 4 - (pos >= 5);
            float u = (tile % 4) * .25f, v = (tile / 4) * .25f;
            constexpr float pad = .002f;
            groundQuad(x * 40.f, z * 40.f, h * 40.f, 20, u + pad, v + pad, u + .25f - pad, v + .25f - pad);
            for (int side = 0; side < 4 && h; ++side) {
                const int dx[] = {0, 1, 0, -1}, dz[] = {-1, 0, 1, 0};
                int a = dx[side], b = dz[side];
                float X = x * 40.f + 20 * a, Z = z * 40.f + 20 * b;
                float l = side < 2 ? .75f : .5f;
                for (int k = wall(cell(rows, x + a, z + b)); k < h; k++) {
                    float y = 40.f * k;
                    gfx::uv(l + pad, pad);
                    gfx::vertex(X + 20 * b, y + 40, Z - 20 * a);
                    gfx::uv(l + .25f - pad, pad);
                    gfx::vertex(X - 20 * b, y + 40, Z + 20 * a);
                    gfx::uv(l + .25f - pad, .25f - pad);
                    gfx::vertex(X - 20 * b, y, Z + 20 * a);
                    gfx::uv(l + pad, .25f - pad);
                    gfx::vertex(X + 20 * b, y, Z - 20 * a);
                }
            }
        }
    gfx::endQuads();
    gfx::textured(false);
}
