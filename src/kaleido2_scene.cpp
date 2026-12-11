#include "kaleido2_scene.h"

#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QRadialGradient>
#include <QLinearGradient>
#include <QWidget>
#include <QImage>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr int count = 48;
constexpr int trailSteps = 9;
constexpr float trailDuration = .85f;
const QColor orange("#ff7800"), amber("#ffb020"), violet("#9d00ff"),
    blue("#0055ff"), cyan("#00d9ff"), magenta("#ff0088");

float unit(float v) { return std::isfinite(v) ? std::clamp(v,0.f,1.f) : 0.f; }
float smooth(float v) { v=unit(v); return v*v*(3.f-2.f*v); }
float hash(int i) { float x=std::sin(float(i)*127.1f+311.7f)*43758.5453f; return x-std::floor(x); }
QColor mix(const QColor& a,const QColor& b,float t) {
    t=unit(t);
    return QColor::fromRgbF(a.redF()+(b.redF()-a.redF())*t,
        a.greenF()+(b.greenF()-a.greenF())*t,a.blueF()+(b.blueF()-a.blueF())*t);
}
QColor alpha(QColor c,float a) { c.setAlphaF(unit(a)); return c; }

struct Particle { QPointF pos; float radius, opacity, angle, aspect; QColor color; };

Particle sample(int i,float t,float bass,float mid,float treble,float palette,float half,float extent) {
    // Stratified radial lanes reach beyond every corner, rather than forming a central medallion.
    const float lane=(i+.5f)/count;
    const float phase=hash(i+81)*2.f*pi;
    const float wave=std::sin(t*(.37f+.22f*hash(i+11))+phase);
    const float flow=.5f+.5f*std::sin(t*.19f+lane*7.f);
    const float radius=extent*(.035f+1.02f*lane+.035f*wave+.018f*bass);
    const float theta=half*(.08f+.84f*(.5f+.5f*std::sin(phase+t*.31f+radius*3.f+.7f*mid)));
    const float life=6.5f+4.f*hash(i+91);
    const float age=std::fmod(t+life*hash(i+40)+life,life)/life;
    const float fade=.30f+.70f*smooth(age/.16f)*smooth((1.f-age)/.16f);
    const float size=(.014f+.024f*hash(i+30))*(1.f+.42f*bass+.14f*wave);
    QColor color;
    switch(i%5) {
    case 0: case 1: color=mix(orange,amber,.30f+.45f*flow+.20f*bass); break;
    case 2: color=mix(violet,magenta,palette*.75f); break;
    case 3: color=mix(blue,cyan,.32f+.55f*treble); break;
    default: color=mix(violet,blue,.25f+.55f*flow); break;
    }
    return {{radius*std::sin(theta),-radius*std::cos(theta)},size,
            fade*(.65f+.35f*(i%5==3?treble:bass)),
            theta*180.f/pi+22.f*wave,1.3f+.7f*flow,color};
}

void glow(QPainter& p,const Particle& c) {
    const qreal r=c.radius*4.2;
    QRadialGradient halo(c.pos,r);
    halo.setColorAt(0,alpha(c.color,c.opacity*.48f));
    halo.setColorAt(.16,alpha(c.color,c.opacity*.36f));
    halo.setColorAt(.40,alpha(c.color,c.opacity*.15f));
    halo.setColorAt(.72,alpha(c.color,c.opacity*.035f));
    halo.setColorAt(1,alpha(c.color,0));
    p.setPen(Qt::NoPen); p.setBrush(halo);
    p.drawEllipse(c.pos,r,r);
}

void jewel(QPainter& p,const Particle& c) {
    p.save(); p.translate(c.pos); p.rotate(c.angle);
    const qreal w=c.radius*.72,h=c.radius*c.aspect;
    const QPointF top(0,-h),right(w,0),bottom(0,h),left(-w,0);
    QPolygonF shape; shape<<top<<right<<bottom<<left;
    QLinearGradient fill(top,bottom);
    fill.setColorAt(0,alpha(mix(c.color,Qt::white,.88f),c.opacity));
    fill.setColorAt(.35,alpha(mix(c.color,Qt::white,.24f),c.opacity));
    fill.setColorAt(1,alpha(c.color,c.opacity*.38f));
    p.setBrush(fill);
    QPen edge(alpha(mix(c.color,Qt::white,.60f),c.opacity*.85f));
    edge.setWidthF(.0013); p.setPen(edge); p.drawPolygon(shape);
    QPolygonF facet; facet<<top<<right<<bottom;
    p.setPen(Qt::NoPen); p.setBrush(alpha(Qt::white,c.opacity*.20f)); p.drawPolygon(facet);
    p.restore();
}
}

struct Kaleido2Scene::Impl {
    float time=0,rotation=0,bass=0,mid=0,treble=0,kick=0,palettePhase=0;
    int sectors=8;
    QImage frame;
};
Kaleido2Scene::Kaleido2Scene():impl_(std::make_unique<Impl>()) {}
Kaleido2Scene::~Kaleido2Scene()=default;
Kaleido2Scene::Kaleido2Scene(Kaleido2Scene&&) noexcept=default;
Kaleido2Scene& Kaleido2Scene::operator=(Kaleido2Scene&&) noexcept=default;

void Kaleido2Scene::paint(QWidget* widget,float dt,float energy,float mid,float treble,float pulse) {
    if(!widget || widget->width()<1 || widget->height()<1)return;
    auto& s=*impl_;
    dt=std::isfinite(dt)?std::clamp(dt,0.f,.1f):0.f;
    const float blend=1.f-std::pow(.88f,dt*60.f);
    s.bass+=(unit(energy)-s.bass)*blend;
    s.mid+=(unit(mid)-s.mid)*blend;
    s.treble+=(unit(treble)-s.treble)*blend;
    s.kick=std::max(unit(pulse),s.kick*std::exp(-dt*5.f));
    s.time+=dt;
    s.rotation=std::fmod(s.rotation+dt*(.045f+.055f*s.mid),2.f*pi);
    const float bass=unit(s.bass+.28f*s.kick);
    const float palette=.5f+.5f*std::sin(s.time*2.f*pi/36.f+s.palettePhase);
    // Render glow at a bounded resolution and upscale smoothly, as in the original scene.
    const qreal ratio=std::min({1.0,1600.0/widget->width(),1000.0/widget->height()});
    const QSize size(std::max(1,qRound(widget->width()*ratio)),std::max(1,qRound(widget->height()*ratio)));
    if(s.frame.size()!=size)s.frame=QImage(size,QImage::Format_RGB32);
    s.frame.fill(QColor("#080310"));
    QPainter p(&s.frame);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal scale=.5*std::min(size.width(),size.height());
    const float extent=float(std::hypot(size.width()*.5,size.height()*.5)/scale)+.12f;
    p.translate(size.width()*.5,size.height()*.5); p.scale(scale,scale);
    p.rotate(s.rotation*180.f/pi);
    const float half=pi/s.sectors;
    // Each half-wedge is mirrored into its neighbour. Clip every copy to its
    // own wedge so additive trails and glows meet symmetrically at the seams.
    QPainterPath wedge;
    wedge.moveTo(0,0); wedge.lineTo(0,-extent*2.f);
    wedge.lineTo(extent*2.f*std::sin(half),-extent*2.f*std::cos(half)); wedge.closeSubpath();
    std::array<Particle,count> current;
    std::array<std::array<Particle,trailSteps>,count> trail;
    for(int i=0;i<count;++i) {
        current[i]=sample(i,s.time,bass,s.mid,s.treble,palette,half,extent);
        for(int j=0;j<trailSteps;++j)
            trail[i][j]=sample(i,std::max(0.f,s.time-trailDuration*float(j+1)/trailSteps),
                               bass,s.mid,s.treble,palette,half,extent);
    }
    for(int k=0;k<s.sectors;++k)for(int mirror=0;mirror<2;++mirror) {
        p.save(); p.rotate(360.0*k/s.sectors); if(mirror)p.scale(-1,1);
        p.setClipPath(wedge);
        p.setCompositionMode(QPainter::CompositionMode_Plus);
        // Faint curved filaments, not opaque spokes or a static mandala outline.
        for(int lane=0;lane<5;++lane) {
            QPainterPath filament;
            const float phase=lane*1.7f;
            for(int j=0;j<=48;++j) {
                const float r=extent*j/48.f;
                const float a=half*(.5f+.39f*std::sin(r*5.f+s.time*.22f+phase));
                QPointF q(r*std::sin(a),-r*std::cos(a));
                if(j==0)filament.moveTo(q);else filament.lineTo(q);
            }
            QPen pen(alpha(lane%2?orange:violet,.035f+.025f*s.mid));
            pen.setWidthF(.007);p.setPen(pen);p.setBrush(Qt::NoBrush);p.drawPath(filament);
        }
        // Continuous curved trails with soft outer and brighter inner cores.
        for(int i=0;i<count;++i) {
            QPointF previous=current[i].pos;
            for(int j=0;j<trailSteps;++j) {
                const auto& q=trail[i][j];
                const float f=1.f-float(j)/trailSteps;
                QPen outer(alpha(q.color,.07f*f*f*current[i].opacity));
                outer.setWidthF(current[i].radius*2.8f*f);outer.setCapStyle(Qt::RoundCap);
                p.setPen(outer);p.drawLine(previous,q.pos);
                QPen inner(alpha(q.color,.22f*f*f*current[i].opacity));
                inner.setWidthF(current[i].radius*.58f*f);inner.setCapStyle(Qt::RoundCap);
                p.setPen(inner);p.drawLine(previous,q.pos);
                previous=q.pos;
            }
        }
        for(const auto& c:current)glow(p,c);
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        for(const auto& c:current)jewel(p,c);
        p.restore();
    }
    p.setCompositionMode(QPainter::CompositionMode_Plus);
    QRadialGradient core(QPointF(0,0),.14+.035*bass);
    core.setColorAt(0,alpha(QColor("#fff2b0"),.8f));
    core.setColorAt(.23,alpha(amber,.55f));
    core.setColorAt(.52,alpha(orange,.12f+.16f*s.kick));
    core.setColorAt(1,alpha(orange,0));
    p.setPen(Qt::NoPen);p.setBrush(core);p.drawEllipse(QPointF(0,0),.14+.035*bass,.14+.035*bass);
    p.end();
    QPainter output(widget);
    output.setRenderHint(QPainter::SmoothPixmapTransform);
    output.drawImage(widget->rect(),s.frame);
}

bool Kaleido2Scene::key(int key) {
    if(key==Qt::Key_C){impl_->palettePhase+=pi*.5f;return true;}
    if(key==Qt::Key_S||key==Qt::Key_Space){
        impl_->sectors=impl_->sectors==8?6:impl_->sectors==6?10:8;return true;
    }
    return false;
}
void Kaleido2Scene::reset(){*impl_=Impl{};}
