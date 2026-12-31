#include "mindfields_scene.h"
#include <QFile>
#include <QImage>
#include <QOpenGLFunctions_3_3_Core>
#include <QtCore/Qt>
#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using namespace std;
using U = GLuint;
constexpr U TEX = GL_TEXTURE_2D, VOL = GL_TEXTURE_3D, FBO = GL_FRAMEBUFFER, BLEND = GL_BLEND,
            TRI = GL_TRIANGLES;
struct Vec {
    float x = 0, y = 0, z = 0;
    Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec operator*(float s) const { return {x * s, y * s, z * s}; }
};
constexpr float tau = 6.28318530718f;
float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float len(Vec a) { return sqrt(dot(a, a)); }
Vec sub(Vec a, Vec b) { return a + b * (-1); }
Vec unit(Vec a) { return a * (1 / max(.0001f, len(a))); }
Vec cross(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float smooth(float x) {
    x = clamp(x, 0.f, 1.f);
    return x * x * (3 - 2 * x);
}
float ground(float x, float z) {
    float hills = 1.05f * sin(.19f * x + .12f * z) + .71f * cos(.26f * z - .08f * x) +
                  .28f * sin(.63f * x) * cos(.44f * z);
    float ridge = smooth((hypot(x, z) - 26) / 35);
    return hills + .09f * sin(1.37f * z + x) * cos(1.07f * x) +
           ridge * (5 + 3 * sin(.27f * x) + 3 * sin(.18f * z) + 2 * cos(x * .5f + z * .27f));
}
// Continuous orbit followed by a low run, climb, roll, retreat and re-entry.
struct Camera {
    Vec eye, front, right, up;
};
Camera route(float time, bool rolls) {
    float t = fmod(time, 48.f), a = tau * smooth(t / 16.f);
    Vec eye{22 * sin(a), 7 + 3 * sin(a * 2), 22 * cos(a)};
    float yaw = -a, pitch = -.235f + .115f * cos(a * 2), bank = .12f * sin(a);
    if (t >= 16) {
        struct Key {
            Vec eye;
            float yaw, pitch, bank;
        };
        static const Key k[] = {{{0, 7, 22}, 0, -.12, 0},         {{0, 7, 22}, 0, -.12, 0},
                                {{1, 4.6, 13}, -.17, -.16, -.16}, {{-1, 3.8, 2}, .08, -.09, .12},
                                {{2, 4.4, -10}, .68, -.18, .34},  {{10, 11, -17}, 2.63, -.68, .22},
                                {{15, 21, -8}, 3.18, -1.23, 0},   {{7, 25, 2}, 2.02, -1.52, -.12},
                                {{-6, 19, 3}, .68, -1.06, -.3},   {{-14, 10, -4}, .84, -.45, -.12},
                                {{-10, 5.4, -11}, 1.45, -.17, 0}, {{0, 4.7, -9}, 2.08, -.12, .08},
                                {{10, 4.8, -3}, 2.9, -.09, .19},  {{10, 5.7, 6}, 3.68, -.23, -.14},
                                {{15, 7, 12}, 4.75, -.3, .14},    {{21, 8, 7}, 4.18, -.21, .2},
                                {{15, 7, 16}, 5.47, -.21, -.18},  {{0, 7, 22}, tau, -.12, 0},
                                {{15, 7, 16}, 5.47, -.21, -.18}};
        float v = (t - 16) * .5f;
        int i = int(v);
        float f = v - i;
        float weights[] = {-.5f * f * (1 - f) * (1 - f), 1 - 2.5f * f * f + 1.5f * f * f * f,
                           .5f * f + 2 * f * f - 1.5f * f * f * f, -.5f * f * f * (1 - f)};
        eye = {};
        yaw = pitch = bank = 0;
        for (int j = 0; j < 4; j++) {
            auto key = k[i + j];
            float w = weights[j];
            eye = eye + key.eye * w;
            yaw += key.yaw * w;
            pitch += key.pitch * w;
            bank += key.bank * w;
        }
        if (rolls)
            bank += tau * smooth((t - 33.5f) / 4.3f);
    }
    Vec front{sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch)};
    Vec right{cos(yaw), 0, sin(yaw)}, up = cross(right, front);
    return {eye, front, right * cos(bank) + up * sin(bank), up * cos(bank) + right * (-sin(bank))};
}
struct Burst {
    Vec pos, color;
    float age, seed, scale;
    int shape;
};
constexpr Vec palette[] = {{1, .16, .008}, {.035, 1, .12}, {.018, .17, 1}, {.67, .008, 1}};
constexpr int N = 24;
float randAt(int i) {
    uint32_t x = uint32_t(i) * 2654435761U;
    x ^= x >> 16;
    x *= 0x85ebca6bU;
    x ^= x >> 13;
    return (x >> 8) / 16777216.f;
}
Burst eventAt(int id, float age) {
    float a = randAt(id * 7 + 1) * tau, r = 5 + 17 * randAt(id * 7 + 2);
    float x = r * sin(a), z = r * cos(a);
    if (id % 4 == 0) {
        auto c = route(id * .375f + 48, true);
        Vec ahead =
            c.eye + c.front * (c.eye.y > 10 ? c.eye.y : 14.f) + c.right * (9 * randAt(id + 131) - 4.5f);
        x = ahead.x;
        z = ahead.z;
    }
    if (id % 4 == 1) {
        x = 14 * sin(id * 1.6);
        z = -8 + 3 * cos(id * 2.3);
    }
    int shape = (int(randAt(id * 7 + 6) * 4));
    return {{x, ground(x, z) + .02f, z},      palette[shape], age, randAt(id * 7 + 4) * 115,
            .57f + .52f * randAt(id * 7 + 5), shape};
}

} // namespace

struct MindfieldsScene::Renderer : QOpenGLFunctions_3_3_Core {
    using GL = QOpenGLFunctions_3_3_Core;
    struct Program {
        GL &gl;
        GLuint id = 0;
        explicit Program(GL &g) : gl(g) {}
        void use() { gl.glUseProgram(id); }
        int location(const char *n) { return gl.glGetUniformLocation(id, n); }
        void set(const char *n, int v) { gl.glUniform1i(location(n), v); }
        void set(const char *n, float v) { gl.glUniform1f(location(n), v); }
        void set(const char *n, Vec v) { gl.glUniform3f(location(n), v.x, v.y, v.z); }
    };
    Program nova{*this}, novaSpark{*this}, arc{*this}, fire{*this}, spark{*this}, blur{*this}, finish{*this},
        landscape{*this}, sky{*this};
    void compile(Program &p, const char *fragment, const char *vertex = "screen.vert") {
        p.id = glCreateProgram();
        auto attach = [&](GLenum type, const char *file) {
            QFile f(QStringLiteral(":/shaders/mindfields/") + QString::fromLatin1(file));
            if (!f.open(QIODevice::ReadOnly))
                throw runtime_error(string("Missing shader ") + file);
            auto text = f.readAll();
            const char *data = text.constData();
            GLuint shader = glCreateShader(type);
            glShaderSource(shader, 1, &data, nullptr);
            glCompileShader(shader);
            int ok = 0;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
            if (!ok) {
                char log[4096] = {};
                glGetShaderInfoLog(shader, sizeof log, nullptr, log);
                glDeleteShader(shader);
                throw runtime_error(string(file) + " " + log);
            }
            glAttachShader(p.id, shader);
            glDeleteShader(shader);
        };
        attach(GL_VERTEX_SHADER, vertex);
        attach(GL_FRAGMENT_SHADER, fragment);
        glLinkProgram(p.id);
        int ok = 0;
        glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[4096] = {};
            glGetProgramInfoLog(p.id, sizeof log, nullptr, log);
            throw runtime_error(string(fragment) + " " + log);
        }
    }
    void filter(U target) {
        for (U p : {GL_TEXTURE_MAG_FILTER, GL_TEXTURE_MIN_FILTER})
            glTexParameteri(target, p, GL_LINEAR);
        if (target == TEX)
            for (U p : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T})
                glTexParameteri(target, p, GL_CLAMP_TO_EDGE);
    }

    struct Buffer {
        Renderer &gl;
        U tex = 0, fbo = 0;
        int w = 0, h = 0;
        void init() {
            gl.glGenTextures(1, &tex);
            gl.glGenFramebuffers(1, &fbo);
        }
        void bind(int unit) {
            gl.glActiveTexture(GL_TEXTURE0 + unit);
            gl.glBindTexture(TEX, tex);
        }
        void target(int x, int y) {
            gl.glBindFramebuffer(FBO, fbo);
            gl.glViewport(0, 0, x, y);
            if (w == x && h == y)
                return;
            w = x;
            h = y;
            bind(5);
            gl.filter(TEX);
            gl.glTexImage2D(TEX, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
            gl.glFramebufferTexture2D(FBO, GL_COLOR_ATTACHMENT0, TEX, tex, 0);
            if (gl.glCheckFramebufferStatus(FBO) != GL_FRAMEBUFFER_COMPLETE)
                throw runtime_error("HDR framebuffer");
        }
    };
    Buffer volume{*this}, scene{*this}, horiz{*this}, bloom{*this};
    U vao = 0, vbo = 0, depth = 0, noise = 0, space = 0;
    int count = 0, serial = 0;
    float t = 0, lastBeat = -1;
    vector<Burst> extra;
    void skyTexture() {
        QImage data(QStringLiteral(":/shaders/mindfields/space.png"));
        if (data.isNull())
            throw runtime_error("Could not load planet texture");
        data = data.convertToFormat(QImage::Format_RGB888);
        glGenTextures(1, &space);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(TEX, space);
        filter(TEX);
        glTexImage2D(TEX, 0, GL_RGB8, data.width(), data.height(), 0, GL_RGB, GL_UNSIGNED_BYTE,
                     data.constBits());
    }
    struct Vertex {
        Vec p, n;
        float kind;
    };
    int buildWorld() {
        vector<Vertex> verts;
        auto triangle = [&](Vec a, Vec b, Vec c, float kind) {
            Vec n = unit(cross(sub(b, a), sub(c, a)));
            if (n.y < 0)
                n = n * (-1);
            for (Vec p : {a, b, c})
                verts.push_back({p, n, kind});
        };
        auto pt = [](float x, float z) { return Vec{x, ground(x, z), z}; };
        for (int i = -140; i < 140; i++)
            for (int j = -140; j < 140; j++) {
                float x = i * .6f, z = j * .6f;
                Vec a = pt(x, z), b = pt(x + .6f, z), c = pt(x + .6f, z + .6f), d = pt(x, z + .6f);
                triangle(a, b, c, 0);
                triangle(a, c, d, 0);
            }
        mt19937 gen(33);
        auto rand01 = [&]() { return float(gen() >> 8) / 16777216; };
        for (int k = 0; k < 2200; k++) {
            float x = 108 * rand01() - 54, z = 108 * rand01() - 54;
            if (hypot(x, z) < 29 && (sin(.45 * x) + sin(.31 * z) < -.1 || abs(x) < 2.6))
                continue;
            float h = (1.1f + rand01() * 3.2f) * (hypot(x, z) < 28 ? .69f : 1.f);
            Vec root = pt(x, z) + Vec{0, -.12, 0};
            for (int layer = -1; layer < 5; layer++) {
                float y = layer < 0 ? 0 : .19f + layer * .141f;
                float radius = layer < 0 ? .035f : .225f - .029f * layer;
                Vec apex = root + Vec{0, h * (layer < 0 ? .77f : y + .31f), 0};
                int count = layer < 0 ? 5 : 12;
                Vec ring[12];
                for (int j = 0; j < count; j++) {
                    float a = tau * j / count + layer * .67f;
                    float r = h * radius * (j % 2 ? .63f : 1.f) * (.83f + .34f * rand01());
                    ring[j] = root + Vec{r * cos(a),
                                         h * (y + (layer < 0 ? 0 : (j % 2 ? .052f : -.043f) * rand01())),
                                         r * sin(a)};
                }
                for (int j = 0; j < count; j++)
                    triangle(apex, ring[j], ring[(j + 1) % count], layer < 0 ? 1 : 2 + layer * .1f);
            }
        }
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_STATIC_DRAW);
        for (int i = 0; i < 3; i++) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i, i == 2 ? 1 : 3, GL_FLOAT, 0, sizeof(Vertex),
                                  reinterpret_cast<void *>(sizeof(Vec) * i));
        }
        return verts.size();
    }
    void initNoise() {
        vector<unsigned char> data(128 * 128 * 128);
        mt19937 gen(1907);
        for (auto &x : data)
            x = gen() >> 24;
        glGenTextures(1, &noise);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(VOL, noise);
        filter(VOL);
        glTexImage3D(VOL, 0, GL_R8, 128, 128, 128, 0, GL_RED, GL_UNSIGNED_BYTE, data.data());
    }

    void init() {
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        for (Buffer *b : {&volume, &scene, &horiz, &bloom})
            b->init();
        glGenRenderbuffers(1, &depth);
        compile(nova, "nova.frag");
        compile(novaSpark, "nova-spark.frag", "nova-spark.vert");
        compile(arc, "spark.frag", "arc.vert");
        compile(fire, "fire.frag");
        compile(spark, "spark.frag", "spark.vert");
        compile(blur, "blur.frag");
        compile(finish, "final.frag");
        compile(landscape, "world.frag", "world.vert");
        compile(sky, "sky.frag");
        initNoise();
        skyTexture();
        count = buildWorld();
    }
    void destroy() {
        for (Program *p : {&nova, &novaSpark, &arc, &fire, &spark, &blur, &finish, &landscape, &sky})
            if (p->id)
                glDeleteProgram(p->id);
        for (Buffer *b : {&volume, &scene, &horiz, &bloom}) {
            glDeleteTextures(1, &b->tex);
            glDeleteFramebuffers(1, &b->fbo);
        }
        glDeleteTextures(1, &space);
        glDeleteTextures(1, &noise);
        glDeleteRenderbuffers(1, &depth);
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }
    void restore(U target, int w, int h) {
        glBindFramebuffer(FBO, target);
        glViewport(0, 0, w, h);
        glUseProgram(0);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        for (int i = 5; i >= 0; --i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(i == 3 ? VOL : TEX, 0);
        }
        glClearColor(0, 0, 0, 1);
    }
    void draw(float dt, int w, int h, U target, float bass, float kick, bool beat, bool flashes, bool rolls,
              int quality) {
        glBindVertexArray(vao);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_STENCIL_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        glClearDepth(1.);
        glBlendEquation(GL_FUNC_ADD);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glClearColor(0, 0, 0, 0);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(VOL, noise);
        glActiveTexture(GL_TEXTURE4);
        glBindTexture(TEX, space);
        float aspect = float(w) / h;
        t += dt;
        auto [eye, front, right, up] = route(t, rolls);
        for (auto &b : extra)
            b.age += dt;
        erase_if(extra, [](auto b) { return b.age >= 4.15f; });
        if (beat && t - lastBeat > .27f) {
            lastBeat = t;
            Burst b = eventAt(1000 + serial, .04f);
            Vec dir = unit(front + right * ((randAt(serial) - .5f) * aspect));
            Vec p = eye + dir * (eye.y > 10 ? eye.y : 14.f);
            p.y = ground(p.x, p.z);
            b.pos = p;
            b.shape = serial++ % 4;
            b.color = palette[b.shape];
            b.scale *= 1.f + .42f * clamp(bass, 0.f, 1.f);
            extra.push_back(b);
            if (extra.size() > 8)
                extra.erase(extra.begin());
        }
        vector<Burst> bursts = extra;
        int tick = int(floor(t / .375f));
        for (int i = tick; i > tick - 16; --i) {
            auto b = eventAt(i, t - i * .375f);
            // Substitute a regular event, preserving the 24-light budget.
            if (i >= 0 && i % 48 == 12) {
                Camera c = route(i * .375f, true);
                Vec forward = unit(Vec{c.front.x, 0, c.front.z});
                Vec p = c.eye + forward * (c.eye.y > 14 ? 8.f : 25.f);
                p.y = ground(p.x, p.z);
                b = {p, palette[0], b.age, b.seed, 3.f, 4};
            }
            bursts.push_back(b);
        }
        erase_if(bursts, [](auto b) { return b.age >= (b.shape == 4 ? 6.f : b.shape == 2 ? 2.75f : 4.15f); });
        float white = 0, novaAge = 10;
        Vec flash{}, novaPos{};
        for (const auto &b : bursts) {
            if (b.shape == 4) {
                novaAge = b.age;
                novaPos = b.pos;
                if (flashes)
                    white = .965f * exp(-10.f * max(0.f, b.age - .045f));
            } else if (flashes && b.age < .42f) {
                flash = flash + (b.color + Vec{.27f, .27f, .27f}) * (.087f * exp(-15.f * b.age));
            }
        }
        sort(bursts.begin(), bursts.end(),
             [&](auto a, auto b) { return len(sub(a.pos, eye)) > len(sub(b.pos, eye)); });
        auto camera = [&](Program &p) {
            p.use();
            p.set("eye", eye);
            p.set("front", front);
            p.set("upV", up);
            p.set("rightV", right);
            p.set("aspect", aspect);
            p.set("time", t);
        };
        bool resize = w != scene.w || h != scene.h;
        scene.target(w, h);
        if (resize) {
            glBindRenderbuffer(GL_RENDERBUFFER, depth);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
            glFramebufferRenderbuffer(FBO, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
            if (glCheckFramebufferStatus(FBO) != GL_FRAMEBUFFER_COMPLETE)
                throw runtime_error("Depth framebuffer");
        }
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        camera(sky);
        sky.set("sky", 4);
        glDrawArrays(TRI, 0, 3);
        camera(landscape);
        landscape.set("field", 3);
        array<Vec, N> lights{}, colors{};
        int index = 0;
        for (auto b : bursts) {
            lights[index] = b.pos + Vec{0, 1.1f + .34f * b.age, 0};
            colors[index++] = b.color * (b.scale * (7.f + 3.f * clamp(kick, 0.f, 1.f)) * exp(-1.33f * b.age) *
                                         (1 - smooth((b.age - .57f) / .78f)));
        }
        static_assert(sizeof(Vec) == 3 * sizeof(float));
        glUniform3fv(glGetUniformLocation(landscape.id, "lights[0]"), N, &lights[0].x);
        glUniform3fv(glGetUniformLocation(landscape.id, "colors[0]"), N, &colors[0].x);
        glEnable(GL_DEPTH_TEST);
        glDrawArrays(TRI, 0, count);
        glDisable(GL_DEPTH_TEST);
        int div = quality == 0 ? 3 : quality == 1 ? 2 : 1;
        int W = w / div, H = h / div;
        volume.target(W, H);
        glClear(GL_COLOR_BUFFER_BIT);
        scene.bind(0);
        camera(nova);
        nova.set("field", 3);
        nova.set("scene", 0);
        camera(novaSpark);
        novaSpark.set("fire", 0);
        novaSpark.set("sizeFactor", 3.f);
        novaSpark.set("height", float(H));
        novaSpark.set("viewport", Vec{float(W), float(H), 0});
        camera(fire);
        fire.set("field", 3);
        fire.set("scene", 0);
        camera(arc);
        arc.set("fire", 0);
        arc.set("height", float(H));
        arc.set("viewport", Vec{float(W), float(H), 0});
        camera(spark);
        spark.set("fire", 0);
        spark.set("height", float(H));
        spark.set("viewport", Vec{float(W), float(H), 0});
        glEnable(BLEND);
        for (auto b : bursts) {
            Vec center = sub(b.pos + Vec{0, 2.7f * b.scale, 0}, eye);
            float z = dot(center, front), R = 8.f * b.scale;
            if (z < -R)
                continue;
            auto setBurst = [&](Program &p) {
                p.use();
                p.set("origin", b.pos);
                p.set("time", b.age);
                p.set("seed", b.seed);
                p.set("scale", b.scale);
                p.set("hue", b.color);
            };
            if (z > R + .05f) {
                float x = dot(center, right), y = dot(center, up);
                if (abs(x) > z * .56f * aspect + R * 1.6f || abs(y) > z * .56f + R * 1.2f)
                    continue;
                int left = W, bottom = H, r = 0, top = 0;
                for (int s : {-1, 1}) {
                    float f = H / (1.12f * (z + s * R));
                    left = min(left, int(W * .5f + (x - R) * f) - 2);
                    r = max(r, int(W * .5f + (x + R) * f) + 2);
                    bottom = min(bottom, int(H * .5f + (y - R) * f) - 2);
                    top = max(top, int(H * .5f + (y + R) * f) + 2);
                }
                left = max(0, left);
                bottom = max(0, bottom);
                r = min(W, r);
                top = min(H, top);
                if (r <= left || top <= bottom)
                    continue;
                glEnable(GL_SCISSOR_TEST);
                glScissor(left, bottom, r - left, top - bottom);
            }
            if (b.shape == 4) {
                setBurst(nova);
                nova.set("steps", array{40, 64, 100}[quality]);
                glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
                glDrawArrays(TRI, 0, 3);
                glDisable(GL_SCISSOR_TEST);
                if (b.age < 3.6f) {
                    setBurst(novaSpark);
                    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
                    glDrawArraysInstanced(TRI, 0, 6, array{14000, 32000, 50000}[quality]);
                }
                continue;
            }
            setBurst(fire);
            fire.set("shape", b.shape);
            fire.set("steps", array{28, 48, 72}[quality]);
            glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            glDrawArrays(TRI, 0, 3);
            glDisable(GL_SCISSOR_TEST);
            if (b.shape == 2 && b.age > .16f && b.age < 1.52f) {
                setBurst(arc);
                glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
                glDrawArraysInstanced(TRI, 0, 6, 64 * 19);
            }
            if (b.age < 1.35f) {
                setBurst(spark);
                glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
                glDrawArraysInstanced(TRI, 0, 6, array{650, 2200, 5000}[quality]);
            }
        }
        glDisable(BLEND);
        volume.bind(0);
        scene.bind(1);
        blur.use();
        blur.set("source", 0);
        blur.set("sparks", 1);
        horiz.target(w / 4, h / 4);
        blur.set("axis", Vec{6.f / w, 0, 1});
        glDrawArrays(TRI, 0, 3);
        horiz.bind(0);
        bloom.target(w / 4, h / 4);
        blur.set("axis", Vec{0, 6.f / h, 0});
        glDrawArrays(TRI, 0, 3);
        glBindFramebuffer(FBO, target);
        glViewport(0, 0, w, h);
        volume.bind(0);
        bloom.bind(2);
        camera(finish);
        finish.set("flashEnabled", int(flashes));
        finish.set("flash", flash);
        finish.set("white", white);
        finish.set("novaAge", novaAge);
        finish.set("novaPos", novaPos);
        finish.set("fire", 0);
        finish.set("scene", 1);
        finish.set("glow", 2);
        glDrawArrays(TRI, 0, 3);
    }
};

MindfieldsScene::MindfieldsScene() : flashes_(!qEnvironmentVariableIsSet("MINDFIELDS_NO_FLASH")) {}
MindfieldsScene::~MindfieldsScene() = default;
void MindfieldsScene::reset() {
    pendingBeat_ = false;
    error_.clear();
}
void MindfieldsScene::release() {
    if (renderer_)
        renderer_->destroy();
    renderer_.reset();
    pendingBeat_ = false;
}
bool MindfieldsScene::key(int k) {
    if (k == Qt::Key_L)
        flashes_ = !flashes_;
    else if (k == Qt::Key_R)
        rolls_ = !rolls_;
    else if (k == Qt::Key_Space)
        beat();
    else if (k >= Qt::Key_1 && k <= Qt::Key_3)
        quality_ = k - Qt::Key_1;
    else if (k == Qt::Key_N && renderer_) {
        renderer_->t = fmod((floor(renderer_->t / 8) + 1) * 8, 48.f);
        renderer_->extra.clear();
        renderer_->lastBeat = -1;
    } else
        return false;
    return true;
}
bool MindfieldsScene::paint(float dt, int w, int h, unsigned target, float bass, float kick) {
    if (w < 4 || h < 4)
        return true;
    try {
        if (!renderer_) {
            renderer_ = make_unique<Renderer>();
            if (!renderer_->initializeOpenGLFunctions()) {
                renderer_.reset();
                error_ = QStringLiteral("Mindfields requires OpenGL 3.3 Core");
                return false;
            }
            renderer_->init();
        }
        renderer_->draw(dt, w, h, target, bass, kick, pendingBeat_, flashes_, rolls_, quality_);
        pendingBeat_ = false;
        renderer_->restore(target, w, h);
        return true;
    } catch (const std::exception &e) {
        error_ = QStringLiteral("Mindfields: ") + QString::fromUtf8(e.what());
        if (renderer_)
            renderer_->restore(target, w, h);
        release();
        return false;
    }
}
