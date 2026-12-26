#include "gles_renderer.hpp"
#ifdef HOPMON_GLES
#include "render.hpp"
#include "assets/content_decode.hpp"
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <stdexcept>
#include <vector>
#include <GLES3/gl3.h>

// The ES backend consumes the same quad stream and decoded meshes as the PC
// renderer. Matrices are column-major and transforms postmultiply the current
// model-view, matching the order used by the desktop renderer.
namespace gfx {
namespace {
using Matrix = std::array<float, 16>;
constexpr Matrix identity = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

Matrix multiply(const Matrix& a, const Matrix& b) {
    Matrix result{};
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++)
            for (int k = 0; k < 4; k++)
                result[4 * col + row] += a[4 * k + row] * b[4 * col + k];
    return result;
}

struct QuadVertex {
    float x, y, z, u, v, r, g, b, a;
};

struct Renderer {
    Matrix projection = identity, modelView = identity;
    std::vector<Matrix> stack;
    QuadVertex current{0, 0, 0, 0, 0, 1, 1, 1, 1};
    std::vector<QuadVertex> triangles;
    float light[3]{};
    bool textured = false;
    GLuint program = 0, stream = 0, vao = 0;
    GLint uTransform = -1, uModelView = -1, uLight = -1, uKind = -1;

    static GLuint compile(GLenum type, const char* source) {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char msg[1024]{};
            glGetShaderInfoLog(shader, sizeof(msg), nullptr, msg);
            glDeleteShader(shader);
            throw std::runtime_error(std::string("Hopmon ES shader: ") + msg);
        }
        return shader;
    }

    void init() {
        constexpr const char* vertex = R"(#version 300 es
precision highp float;
layout(location=0) in vec3 position;
layout(location=1) in vec2 uv;
layout(location=2) in vec4 color;
layout(location=3) in vec3 normal;
layout(location=4) in vec3 emission;
uniform mat4 transform;
uniform mat4 modelView;
uniform vec3 light;
uniform highp int kind;
out highp vec2 texcoord;
out highp vec4 tint;
void main(){
    texcoord=uv;
    if(kind==2){
        // DirectX mesh coordinates use Z as up. Model scales are uniform.
        gl_Position=transform*vec4(position.xzy,1.0);
        vec3 n=normalize(mat3(modelView)*normal.xzy);
        float diffuse=max(0.0,dot(n,normalize(light)));
        tint=clamp(vec4((color.rgb+emission)*(.537+.77*diffuse),color.a),0.0,1.0);
    }else{
        gl_Position=transform*vec4(position,1.0);
        tint=color;
    }
})";
        constexpr const char* fragment = R"(#version 300 es
precision highp float;
in highp vec2 texcoord;
in highp vec4 tint;
uniform highp int kind;
uniform sampler2D imageTexture;
out vec4 result;
void main(){
    result=kind==1 ? tint*texture(imageTexture,texcoord) : tint;
})";
        GLuint vs = compile(GL_VERTEX_SHADER, vertex);
        GLuint fs = 0;
        try {
            fs = compile(GL_FRAGMENT_SHADER, fragment);
        } catch (...) {
            glDeleteShader(vs);
            throw;
        }
        program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);
        glDeleteShader(vs);
        glDeleteShader(fs);
        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) {
            char msg[1024]{};
            glGetProgramInfoLog(program, sizeof(msg), nullptr, msg);
            glDeleteProgram(program);
            program = 0;
            throw std::runtime_error(std::string("Hopmon ES link: ") + msg);
        }
        uTransform = glGetUniformLocation(program, "transform");
        uModelView = glGetUniformLocation(program, "modelView");
        uLight = glGetUniformLocation(program, "light");
        uKind = glGetUniformLocation(program, "kind");
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "imageTexture"), 0);
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &stream);
    }

    void drawSetup(int kind) {
        if (!program)
            init();
        glUseProgram(program);
        glBindVertexArray(vao);
        glUniformMatrix4fv(uTransform, 1, GL_FALSE, multiply(projection, modelView).data());
        glUniform1i(uKind, kind);
    }

    static void attribute(GLuint id, int size, GLsizei stride, size_t offset) {
        glEnableVertexAttribArray(id);
        glVertexAttribPointer(id, size, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offset));
    }

    void drawQuads() {
        if (triangles.empty())
            return;
        drawSetup(textured ? 1 : 0);
        glBindBuffer(GL_ARRAY_BUFFER, stream);
        glBufferData(GL_ARRAY_BUFFER, triangles.size() * sizeof(QuadVertex), triangles.data(),
                     GL_STREAM_DRAW);
        attribute(0, 3, sizeof(QuadVertex), offsetof(QuadVertex, x));
        attribute(1, 2, sizeof(QuadVertex), offsetof(QuadVertex, u));
        attribute(2, 4, sizeof(QuadVertex), offsetof(QuadVertex, r));
        glDisableVertexAttribArray(3);
        glDisableVertexAttribArray(4);
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(triangles.size()));
    }

    void drawModel(GLuint buffer, GLsizei count) {
        drawSetup(2);
        glUniformMatrix4fv(uModelView, 1, GL_FALSE, modelView.data());
        glUniform3fv(uLight, 1, light);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        using V = content::Vertex;
        attribute(0, 3, sizeof(V), offsetof(V, x));
        glDisableVertexAttribArray(1);
        attribute(2, 4, sizeof(V), offsetof(V, r));
        attribute(3, 3, sizeof(V), offsetof(V, nx));
        attribute(4, 3, sizeof(V), offsetof(V, er));
        glDrawArrays(GL_TRIANGLES, 0, count);
    }

    void release() {
        if (program) {
            glUseProgram(0);
            glDeleteProgram(program);
        }
        if (vao)
            glDeleteVertexArrays(1, &vao);
        if (stream)
            glDeleteBuffers(1, &stream);
    }
};
Renderer renderer;
} // namespace

void drawModel(GLuint buffer, GLsizei count) {
    renderer.drawModel(buffer, count);
}
void releaseES() {
    renderer.release();
}
void resetES() {
    renderer = Renderer{};
}

void translate(float x, float y, float z) {
    Matrix& m = renderer.modelView;
    for (int row = 0; row < 4; row++)
        m[12 + row] += m[row] * x + m[4 + row] * y + m[8 + row] * z;
}
void scale(float k) {
    for (int i = 0; i < 12; i++)
        renderer.modelView[i] *= k;
}
void rotate(float degrees, float x, float y, float z) {
    // All callers supply a unit axis.
    float radians = degrees * .01745329251994329577f;
    float c = std::cos(radians), s = std::sin(radians), t = 1 - c;
    Matrix m = {x * x * t + c,
                y * x * t + z * s,
                z * x * t - y * s,
                0,
                x * y * t - z * s,
                y * y * t + c,
                z * y * t + x * s,
                0,
                x * z * t + y * s,
                y * z * t - x * s,
                z * z * t + c,
                0,
                0,
                0,
                0,
                1};
    renderer.modelView = multiply(renderer.modelView, m);
}
void push() {
    renderer.stack.push_back(renderer.modelView);
}
void pop() {
    renderer.modelView = renderer.stack.back();
    renderer.stack.pop_back();
}

void ortho(float l, float r, float b, float t) {
    renderer.projection = {2 / (r - l),        0, 0, 0, 0, 2 / (t - b), 0, 0, 0, 0, -1, 0, -(r + l) / (r - l),
                           -(t + b) / (t - b), 0, 1};
    renderer.modelView = identity;
}
void perspective(double l, double r, double b, double t, double n, double f) {
    renderer.projection = {float(2 * n / (r - l)),
                           0,
                           0,
                           0,
                           0,
                           float(2 * n / (t - b)),
                           0,
                           0,
                           float((r + l) / (r - l)),
                           float((t + b) / (t - b)),
                           float(-(f + n) / (f - n)),
                           -1,
                           0,
                           0,
                           float(-2 * f * n / (f - n)),
                           0};
    renderer.modelView = identity;
}
void sceneLight() {
    const Matrix& m = renderer.modelView;
    for (int i = 0; i < 3; i++)
        renderer.light[i] = -.5f * m[i] + m[4 + i] + .5f * m[8 + i];
}

void textured(bool enabled) {
    renderer.textured = enabled;
}
void color(float r, float g, float b, float a) {
    auto& v = renderer.current;
    v.r = r;
    v.g = g;
    v.b = b;
    v.a = a;
}
void beginQuads() {
    renderer.triangles.clear();
}
void uv(float u, float v) {
    renderer.current.u = u;
    renderer.current.v = v;
}
void vertex(float x, float y, float z) {
    auto& v = renderer.current;
    v.x = x;
    v.y = y;
    v.z = z;
    auto& vertices = renderer.triangles;
    size_t i = vertices.size();
    if (i % 6 == 3) {
        // A B C D -> A B C, A C D
        QuadVertex a = vertices[i - 3], c = vertices[i - 1];
        vertices.push_back(a);
        vertices.push_back(c);
    }
    vertices.push_back(v);
}
void endQuads() {
    renderer.drawQuads();
}
} // namespace gfx

#endif
