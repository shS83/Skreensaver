#include "kaleido_scene.h"

#include <QImage>
#include <QPainter>
#include <QSize>
#include <QWidget>
#include <QtMath>
#include <QtConcurrent/QtConcurrentMap>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

namespace {

constexpr float kPi = 3.14159265358979f;

struct AudioFeatures {
    float bass = 0.f, mid = 0.f, treble = 0.f, level = 0.f;
    bool kick = false;
    std::array<float, 64> spec{};
};

struct PaletteDef { float a[3], b[3], c[3], d[3]; };

const PaletteDef& paletteDef(int i) {
    static const PaletteDef palettes[4] = {
        {{.5f,.5f,.5f},{.5f,.5f,.5f},{1,1,1},{0.00f,.33f,.67f}},
        {{.5f,.5f,.5f},{.5f,.5f,.5f},{1,1,1},{.55f,.65f,.75f}},
        {{.5f,.5f,.5f},{.5f,.5f,.5f},{1,1,1},{.30f,.20f,.20f}},
        {{.5f,.5f,.5f},{.5f,.5f,.5f},{2,1,0},{.50f,.20f,.25f}},
    };
    return palettes[((i % 4) + 4) % 4];
}

void palette(int idx, float t, float* rgb) {
    const PaletteDef& p = paletteDef(idx);
    for (int k = 0; k < 3; ++k) {
        float v = p.a[k] + p.b[k] * std::cos(2.f * kPi * (p.c[k] * t + p.d[k]));
        rgb[k] = std::min(1.f, std::max(0.f, v));
    }
}

template <class F>
void parallelRows(int rows, F fn) {
    QVector<int> indices;
    indices.reserve(rows);
    for (int row = 0; row < rows; ++row) indices.push_back(row);
    QtConcurrent::blockingMap(indices, [fn = std::move(fn)](int row) { fn(row); });
}

struct Kaleido {
    static constexpr int S = 512;
    static constexpr int NPART = 9000;

    int w = 0, h = 0;
    std::vector<float> src, tmp;
    std::vector<uint8_t> disp;
    std::vector<float> rr, th;
    struct Particle { float x, y, hue, age, life; };
    std::vector<Particle> parts;
    std::vector<uint8_t> lut;
    std::mt19937 rng{std::random_device{}()};

    float t = 0.f, rot = 0.f, rotVel = 0.f, hueShift = 0.f, burst = 0.f, abr = 0.f;
    float bassS = 0.f, segCool = 0.f;
    int nseg = 6, palIdx = 0;

    float u01() { return std::uniform_real_distribution<float>(0.f, 1.f)(rng); }

    void init(int W, int H) {
        w = std::max(16, W);
        h = std::max(16, H);
        src.assign((size_t)S * S * 3, 0.f);
        tmp.assign(src.size(), 0.f);
        disp.assign(src.size(), 0);
        rr.resize((size_t)w * h);
        th.resize((size_t)w * h);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                float dx = x + 0.5f - w * 0.5f, dy = y + 0.5f - h * 0.5f;
                rr[(size_t)y * w + x] = std::sqrt(dx * dx + dy * dy);
                th[(size_t)y * w + x] = std::atan2(dy, dx);
            }
        if (parts.empty()) {
            parts.resize(NPART);
            for (auto& p : parts) {
                float life = 2.f + 4.f * u01();
                p = {u01() * S, u01() * S, u01(), u01() * life, life};
            }
        }
        lut.resize(1024);
        for (int i = 0; i < 1024; ++i)
            lut[i] = (uint8_t)(255.f * (1.f - std::exp(-1.5f * i / 256.f)));
    }

    static void flowVel(float x, float y, float t, float& vx, float& vy) {
        const float a = 0.020f * x + 0.31f * t, b = 0.023f * y - 0.23f * t;
        const float p = 0.012f * x + 0.017f * y + 0.17f * t, q = 0.015f * x - 0.011f * y - 0.13f * t;
        const float sa = std::sin(a), ca = std::cos(a), sb = std::sin(b), cb = std::cos(b);
        const float sp = std::sin(p), cp = std::cos(p), sq = std::sin(q), cq = std::cos(q);
        const float dpx = 0.020f * ca * sb + 0.6f * (0.012f * cp * cq - 0.015f * sp * sq);
        const float dpy = 0.023f * sa * cb + 0.6f * (0.017f * cp * cq + 0.011f * sp * sq);
        vx = dpy * 40.f;
        vy = -dpx * 40.f;
    }

    void splat(float x, float y, const float* c, float g) {
        int ix = ((int)std::floor(x)) & (S - 1), iy = ((int)std::floor(y)) & (S - 1);
        int jx = (ix + 1) & (S - 1), jy = (iy + 1) & (S - 1);
        const int xs[2] = {ix, jx}, ys[2] = {iy, jy};
        for (int a = 0; a < 2; ++a)
            for (int b = 0; b < 2; ++b) {
                float* d = &src[((size_t)ys[b] * S + xs[a]) * 3];
                d[0] += c[0] * g * 0.5f;
                d[1] += c[1] * g * 0.5f;
                d[2] += c[2] * g * 0.5f;
            }
    }

    void nextSegments() {
        static const int opts[] = {4, 5, 6, 7, 8, 10, 12};
        int cur = nseg;
        while (nseg == cur) nseg = opts[rng() % 7];
    }

    void update(float dt, const AudioFeatures& a) {
        t += dt;
        bassS += (a.bass - bassS) * 0.3f;
        hueShift += dt * (0.02f + 0.10f * a.mid);
        if (hueShift > 1000.f) hueShift -= 1000.f;

        segCool -= dt;
        if (a.kick) {
            rotVel += (u01() < 0.5f ? 0.7f : -0.7f);
            burst = 1.f;
            abr = 1.f;
            if (segCool <= 0.f && rng() % 4 == 0) {
                nextSegments();
                segCool = 8.f;
            }
        }
        rotVel *= std::exp(-2.2f * dt);
        burst *= std::exp(-4.f * dt);
        abr *= std::exp(-5.f * dt);
        rot += dt * (0.07f + 0.25f * a.mid) + rotVel * dt;

        const float speed = 35.f + 110.f * a.mid + 40.f * a.level;
        const float gain = 0.45f + 0.9f * a.treble + 0.5f * a.level;
        const float cx = S * 0.5f, cy = S * 0.5f;
        float col[3];
        for (auto& p : parts) {
            float vx, vy;
            flowVel(p.x, p.y, t, vx, vy);
            p.x += vx * speed * dt;
            p.y += vy * speed * dt;
            if (burst > 0.01f) {
                float dx = p.x - cx, dy = p.y - cy, r = std::sqrt(dx * dx + dy * dy) + 1.f;
                float wgt = std::max(0.f, 1.f - r / 230.f);
                wgt *= wgt;
                p.x += dx / r * burst * 260.f * wgt * dt;
                p.y += dy / r * burst * 260.f * wgt * dt;
            }
            p.hue += dt * 0.03f;
            p.age += dt;
            if (p.age >= p.life) {
                p.x = u01() * S;
                p.y = u01() * S;
                p.hue = u01();
                p.age = 0.f;
                p.life = 2.f + 4.f * u01();
            }
            if (p.x < 0.f) p.x += S; else if (p.x >= S) p.x -= S;
            if (p.y < 0.f) p.y += S; else if (p.y >= S) p.y -= S;
            const float fade = std::min(1.f, p.age / 0.4f) * std::min(1.f, (p.life - p.age) / 0.4f);
            palette(palIdx, p.hue + hueShift, col);
            splat(p.x, p.y, col, gain * fade);
        }

        for (int i = 0; i < 192; ++i) {
            float f = (float)i / 192 * 63.f;
            int i0 = (int)f, i1 = std::min(63, i0 + 1);
            float v = a.spec[i0] + (a.spec[i1] - a.spec[i0]) * (f - i0);
            float ang = 2.f * kPi * i / 192 + t * 0.15f;
            float R = 55.f + 120.f * v;
            palette(palIdx, (float)i / 192 + hueShift, col);
            splat(cx + R * std::cos(ang), cy + R * std::sin(ang), col, 0.6f + 2.4f * v);
        }

        parallelRows(S, [&](int y) {
            const int ym = (y - 1) & (S - 1), yp = (y + 1) & (S - 1);
            for (int x = 0; x < S; ++x) {
                const int xm = (x - 1) & (S - 1), xp = (x + 1) & (S - 1);
                for (int k = 0; k < 3; ++k) {
                    float c = src[((size_t)y * S + x) * 3 + k];
                    float n = src[((size_t)y * S + xm) * 3 + k] + src[((size_t)y * S + xp) * 3 + k] +
                              src[((size_t)ym * S + x) * 3 + k] + src[((size_t)yp * S + x) * 3 + k];
                    tmp[((size_t)y * S + x) * 3 + k] = 0.93f * (0.6f * c + 0.1f * n);
                }
            }
        });
        src.swap(tmp);

        const size_t total = src.size();
        parallelRows(S, [&](int y) {
            size_t base = (size_t)y * S * 3;
            for (size_t i = base; i < base + (size_t)S * 3 && i < total; ++i)
                disp[i] = lut[std::min(1023, (int)(src[i] * 256.f))];
        });
    }

    static inline float sampleCh(const uint8_t* d, float u, float v, int ch) {
        float fu = std::floor(u), fv = std::floor(v);
        int x0 = ((int)fu) & (S - 1), y0 = ((int)fv) & (S - 1);
        int x1 = (x0 + 1) & (S - 1), y1 = (y0 + 1) & (S - 1);
        float tx = u - fu, ty = v - fv;
        float p00 = d[((size_t)y0 * S + x0) * 3 + ch], p10 = d[((size_t)y0 * S + x1) * 3 + ch];
        float p01 = d[((size_t)y1 * S + x0) * 3 + ch], p11 = d[((size_t)y1 * S + x1) * 3 + ch];
        float a = p00 + (p10 - p00) * tx, b = p01 + (p11 - p01) * tx;
        return a + (b - a) * ty;
    }

    void render(uint32_t* px) {
        const float sector = 2.f * kPi / nseg, half = sector * 0.5f;
        const float zoom = (1.f + 0.10f * bassS) * (1.f + 0.12f * std::sin(t * 0.17f));
        const float k = (S * 0.42f) / (0.5f * (float)std::min(w, h)) / zoom;
        const float bright = 1.f + 0.35f * bassS;
        const float ab = abr * 0.03f;
        const float c0 = S * 0.5f;

        parallelRows(h, [&](int y) {
            for (int x = 0; x < w; ++x) {
                size_t i = (size_t)y * w + x;
                float a = std::fmod(th[i] + rot, sector);
                if (a < 0.f) a += sector;
                if (a > half) a = sector - a;
                float ca = std::cos(a), sa = std::sin(a);
                float r = rr[i] * k;
                float rgb[3];
                for (int ch = 0; ch < 3; ++ch) {
                    float rad = r * (1.f + (1 - ch) * ab);
                    rgb[ch] = sampleCh(disp.data(), c0 + rad * ca, c0 + rad * sa, ch) * bright;
                }
                uint32_t R = (uint32_t)std::min(255.f, rgb[0]);
                uint32_t G = (uint32_t)std::min(255.f, rgb[1]);
                uint32_t B = (uint32_t)std::min(255.f, rgb[2]);
                px[i] = 0xFF000000u | (R << 16) | (G << 8) | B;
            }
        });
    }
};

} // namespace

struct KaleidoScene::Impl {
    Kaleido kaleido;
    QImage frame;
    QSize outputSize;
    QVector<float> spectrum;
    float lastPulse = 0.f;
    bool initialized = false;

    void resizeFor(QWidget* widget) {
        const int targetW = std::max(16, widget->width());
        const int targetH = std::max(16, widget->height());
        const float scale = std::min({1.f, 1280.f / targetW, 720.f / targetH});
        const QSize next(std::max(16, qRound(targetW * scale)),
                         std::max(16, qRound(targetH * scale)));
        if (initialized && next == outputSize) return;
        outputSize = next;
        kaleido.init(next.width(), next.height());
        frame = QImage(next, QImage::Format_RGB32);
        frame.fill(Qt::black);
        initialized = true;
    }
};

KaleidoScene::KaleidoScene() : impl_(std::make_unique<Impl>()) {}
KaleidoScene::~KaleidoScene() = default;
KaleidoScene::KaleidoScene(KaleidoScene&&) noexcept = default;
KaleidoScene& KaleidoScene::operator=(KaleidoScene&&) noexcept = default;

void KaleidoScene::setSpectrum(const QVector<float>& bins) {
    impl_->spectrum = bins;
}

void KaleidoScene::paint(QWidget* widget, float dt, float energy, float mid,
                         float treble, float pulse) {
    if (!widget) return;
    impl_->resizeFor(widget);

    AudioFeatures audio;
    audio.bass = std::clamp(energy, 0.f, 1.f);
    audio.mid = std::clamp(mid, 0.f, 1.f);
    audio.treble = std::clamp(treble, 0.f, 1.f);
    audio.level = std::clamp(energy, 0.f, 1.f);
    audio.kick = pulse > 0.65f && impl_->lastPulse <= 0.65f;
    impl_->lastPulse = pulse;

    if (impl_->spectrum.size() > 0) {
        const int count = (int)impl_->spectrum.size();
        for (int i = 0; i < 64; ++i) {
            const float pos = (float)i * (count - 1) / 63.f;
            const int lo = (int)pos, hi = std::min(lo + 1, count - 1);
            const float frac = pos - lo;
            audio.spec[(size_t)i] = std::clamp(
                impl_->spectrum[lo] + (impl_->spectrum[hi] - impl_->spectrum[lo]) * frac, 0.f, 1.f);
        }
    } else {
        for (int i = 0; i < 64; ++i) {
            const float f = (float)i / 63.f;
            audio.spec[(size_t)i] = std::clamp(
                0.30f * audio.bass * std::exp(-f * 7.f) +
                0.45f * audio.mid * std::exp(-f * 1.8f) +
                0.85f * audio.treble * f + pulse * 0.25f * std::exp(-f * 2.f), 0.f, 1.f);
        }
    }

    impl_->kaleido.update(std::clamp(dt, 0.f, 0.1f), audio);
    impl_->kaleido.render(reinterpret_cast<uint32_t*>(impl_->frame.bits()));
    QPainter painter(widget);
    painter.fillRect(widget->rect(), Qt::black);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawImage(widget->rect(), impl_->frame);
}

bool KaleidoScene::key(int key) {
    if (key == Qt::Key_S || key == Qt::Key_Space) {
        impl_->kaleido.nextSegments();
        return true;
    }
    if (key == Qt::Key_C) {
        impl_->kaleido.palIdx = (impl_->kaleido.palIdx + 1) % 4;
        return true;
    }
    return false;
}

void KaleidoScene::reset() {
    impl_->kaleido = Kaleido{};
    impl_->outputSize = {};
    impl_->lastPulse = 0.f;
    impl_->initialized = false;
}
