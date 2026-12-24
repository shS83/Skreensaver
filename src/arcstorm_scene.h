#pragma once
#include "arcstorm.h"
#include <QPainter>
#include <QVector>
#include <QKeyEvent>
#include <QPainterPath>
#include <QRadialGradient>

class ArcstormScene {
    arcstorm::Storm storm;
    double display=0;
    struct Canvas {
        QPainter& painter;
        static QColor color(unsigned rgb,double alpha){
            QColor c=QColor::fromRgb(rgb);
            c.setAlphaF(std::clamp(alpha,0.,1.));
            return c;
        }
        void stroke(const arcstorm::Path& line,double width,unsigned rgb,double alpha){
            QPainterPath p;
            p.moveTo(line.front().x,line.front().y);
            for(size_t i=1;i<line.size();++i)p.lineTo(line[i].x,line[i].y);
            painter.strokePath(p,QPen(color(rgb,alpha),width,Qt::SolidLine,Qt::FlatCap,Qt::RoundJoin));
        }
        void glow(arcstorm::Point v,double radius,unsigned rgb,double alpha){
            QRadialGradient g(v.x,v.y,radius);
            g.setColorAt(0,color(rgb,alpha));
            g.setColorAt(.38,color(rgb,alpha*.52));
            g.setColorAt(1,color(rgb,0));
            painter.setBrush(g);
            painter.drawEllipse(QPointF(v.x,v.y),radius,radius);
        }
    };
public:
    void reset(){storm=arcstorm::Storm{};display=0;}
    void spectrum(const QVector<float>& bins,int rate){
        storm.spectrum(std::span<const float>(bins.constData(),bins.size()),rate);
    }
    bool key(int key){
        if(key==Qt::Key_R){reset();return true;}
        if(key>=Qt::Key_1 && key<=Qt::Key_4){storm.test(key-Qt::Key_1);return true;}
        if(key==Qt::Key_Space){storm.trigger();return true;}
        if(key==Qt::Key_Up || key==Qt::Key_Down){
            storm.adjust(key==Qt::Key_Up?20:-20);
            display=1;
            return true;
        }
        return false;
    }
    void paint(QPainter& p,int w,int h,double dt,double bass,double kick){
        storm.advance(dt,bass,kick);
        p.fillRect(0,0,w,h,Qt::black);
        p.save();
        p.translate(w*.5,h*.5);
        p.setCompositionMode(QPainter::CompositionMode_Plus);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        Canvas canvas{p};
        storm.draw(canvas,.374*std::min(w,h));
        p.restore();
        if(display>0){
            p.setPen(Qt::white);
            p.drawText(20,32,QString::number(storm.rpm)+" rpm");
            display-=dt;
        }
    }
};
