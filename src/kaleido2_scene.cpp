#include "kaleido2_scene.h"

#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QRadialGradient>
#include <QLinearGradient>
#include <QWidget>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr int count = 12;
constexpr float life = 6.5f;
constexpr float trailDuration = 0.35f;
constexpr float rotationSpeed = 0.045f;
constexpr float bloomStrength = 0.65f;
const QColor orange("#ff7800"), amber("#ffb020"), violet("#9d00ff"),
    blue("#0055ff"), cyan("#00d9ff"), magenta("#ff0088");

float unit(float v) { return std::isfinite(v) ? std::clamp(v, 0.f, 1.f) : 0.f; }
float smooth(float v) { v = unit(v); return v*v*(3.f-2.f*v); }
QColor mix(const QColor& a, const QColor& b, float t) {
    t = unit(t);
    return QColor::fromRgbF(a.redF()+(b.redF()-a.redF())*t,
                           a.greenF()+(b.greenF()-a.greenF())*t,
                           a.blueF()+(b.blueF()-a.blueF())*t);
}
QColor alpha(QColor c, float a) { c.setAlphaF(unit(a)); return c; }

struct Crystal {
    QPointF pos;
    float angle, size, aspect, opacity;
    QColor color;
};

// Analytic trajectories make the short trails independent of frame rate.
Crystal sample(int i, float t, float bass, float mid, float treble, float palette) {
    const float phase = i*2.39996323f;
    const float age = std::fmod(t + life*(i+0.5f)/count + life, life)/life;
    const int ring = i%3;
    const float morph = .5f+.5f*std::sin(t*2.f*pi/32.f);
    const float radius = 0.23f + ring*.27f + .055f*std::sin(t*.26f+phase)
                         + .05f*bass + .035f*std::sin(t*.44f+phase)*mid;
    const float lane = (i/3 - 1.5f)*.075f;
    const float theta = lane + .035f*std::sin(t*.34f+phase)
                        + .022f*mid*std::cos(t*.42f+phase);
    const float fade = smooth(age/.17f)*smooth((1.f-age)/.17f);
    QColor col;
    if (ring == 1) col = mix(orange, amber, .45f*morph+.35f*bass);
    else if (ring == 0) col = mix(violet, magenta, palette);
    else col = mix(blue, cyan, .35f+.5f*treble);
    const float size = (ring == 1 ? .048f : ring == 0 ? .032f : .019f)
                       *(1.f+.25f*bass+.13f*std::sin(t*.8f+phase));
    return {{radius*std::sin(theta), -radius*std::cos(theta)},
            theta*180.f/pi, size, 1.6f+.85f*morph+.25f*mid,
            fade*(.62f+.25f*(ring==2?treble:bass)), col};
}

void crystal(QPainter& p, const Crystal& c, float strength, bool glow) {
    if (c.opacity < .005f) return;
    p.save();
    p.translate(c.pos);
    p.rotate(c.angle);
    const qreal w = c.size*.53, h = c.size*c.aspect;
    const float a = c.opacity*strength;
    if (glow) {
        QRadialGradient halo(QPointF(0,0), h*1.7);
        halo.setColorAt(0, alpha(c.color, a*.32f*bloomStrength));
        halo.setColorAt(.38, alpha(c.color, a*.16f*bloomStrength));
        halo.setColorAt(1, alpha(c.color, 0));
        p.setPen(Qt::NoPen); p.setBrush(halo);
        p.drawEllipse(QPointF(0,0), h*1.7, h*1.7);
    }
    const QPointF top(0,-h), right(w,0), bottom(0,h), left(-w,0);
    QPolygonF shape; shape << top << right << bottom << left;
    QLinearGradient fill(top,bottom);
    fill.setColorAt(0, alpha(mix(c.color,Qt::white,.68f),a));
    fill.setColorAt(.4, alpha(c.color,a));
    fill.setColorAt(1, alpha(mix(c.color,QColor("#100522"),.65f),a));
    p.setBrush(fill);
    QPen edge(alpha(mix(c.color,Qt::white,.45f),a*.82f));
    edge.setWidthF(.0016); p.setPen(edge); p.drawPolygon(shape);
    p.setPen(Qt::NoPen);
    QPolygonF facet; facet << top << right << bottom;
    p.setBrush(alpha(Qt::white,a*.13f)); p.drawPolygon(facet);
    p.restore();
}
}

struct Kaleido2Scene::Impl {
    float time = 0, rotation = 0, bass = 0, mid = 0, treble = 0;
    float palettePhase = 0, kick = 0;
    int sectors = 8;
};

Kaleido2Scene::Kaleido2Scene() : impl_(std::make_unique<Impl>()) {}
Kaleido2Scene::~Kaleido2Scene() = default;
Kaleido2Scene::Kaleido2Scene(Kaleido2Scene&&) noexcept = default;
Kaleido2Scene& Kaleido2Scene::operator=(Kaleido2Scene&&) noexcept = default;

void Kaleido2Scene::paint(QWidget* widget, float dt, float energy, float mid,
                          float treble, float pulse) {
    if (!widget) return;
    auto& s = *impl_;
    dt = std::isfinite(dt) ? std::clamp(dt, 0.f, .1f) : 0.f;
    const float blend = 1.f-std::pow(.88f,dt*60.f);
    s.bass += (unit(energy)-s.bass)*blend;
    s.mid += (unit(mid)-s.mid)*blend;
    s.treble += (unit(treble)-s.treble)*blend;
    s.kick = std::max(unit(pulse), s.kick*std::exp(-dt*5.f));
    s.time += dt;
    s.rotation = std::fmod(s.rotation+dt*(rotationSpeed+.035f*s.mid),2.f*pi);
    const float palette = .5f+.5f*std::sin(s.time*2.f*pi/36.f+s.palettePhase);
    const float bass = unit(s.bass+.28f*s.kick);
    QPainter p(widget);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(widget->rect(), QColor("#080310"));
    const qreal scale = .43*std::min(widget->width(),widget->height());
    if (scale <= 0) return;
    p.translate(widget->width()*.5,widget->height()*.5);
    p.scale(scale,scale);
    QRadialGradient bg(QPointF(0,0),1.2);
    bg.setColorAt(0,QColor("#1a0b2b"));
    bg.setColorAt(.55,QColor("#0d041a"));
    bg.setColorAt(1,alpha(QColor("#080310"),0));
    p.setPen(Qt::NoPen); p.setBrush(bg); p.drawEllipse(QPointF(0,0),1.2,1.2);
    p.rotate(s.rotation*180.f/pi);
    std::array<Crystal,count> current, trail;
    for(int i=0;i<count;++i) {
        current[i]=sample(i,s.time,bass,s.mid,s.treble,palette);
        trail[i]=sample(i,std::max(0.f,s.time-trailDuration),bass,s.mid,s.treble,palette);
    }
    const float morph=.5f+.5f*std::sin(s.time*2.f*pi/32.f);
    for(int k=0;k<s.sectors;++k) {
        p.save();
        p.rotate(360.0*k/s.sectors);
        // Alternate reflected wedges preserve bilateral symmetry.
        if(k%2) p.scale(-1,1);
        QPainterPath petal;
        petal.moveTo(0,-.12);
        petal.quadTo(-.12-.07*morph,-.43,0,-.91);
        petal.quadTo(.12+.07*morph,-.43,0,-.12);
        QPen outline(alpha(mix(violet,blue,palette),.26f+.18f*s.mid));
        outline.setWidthF(.0025);
        p.setPen(outline); p.setBrush(alpha(violet,.025f)); p.drawPath(petal);
        for(int i=0;i<count;++i) {
            crystal(p,trail[i],.14f,false);
            crystal(p,current[i],1.f,true);
        }
        p.restore();
    }
    const qreal r=.045+.025*bass;
    QRadialGradient core(QPointF(0,0),r*3.4);
    core.setColorAt(0,alpha(QColor("#fff2b0"),.85f));
    core.setColorAt(.19,alpha(amber,.55f));
    core.setColorAt(.45,alpha(orange,.14f+.13f*s.kick));
    core.setColorAt(1,alpha(orange,0));
    p.setPen(Qt::NoPen); p.setBrush(core); p.drawEllipse(QPointF(0,0),r*3.4,r*3.4);
}

bool Kaleido2Scene::key(int key) {
    if(key==Qt::Key_C) { impl_->palettePhase+=pi*.5f; return true; }
    if(key==Qt::Key_S || key==Qt::Key_Space) {
        impl_->sectors=impl_->sectors==8?6:impl_->sectors==6?10:8;
        return true;
    }
    return false;
}
void Kaleido2Scene::reset() { *impl_=Impl{}; }
