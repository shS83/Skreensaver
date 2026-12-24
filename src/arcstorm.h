#pragma once
#include <algorithm>
#include <cmath>
#include <array>
#include <iterator>
#include <span>
#include <utility>
#include <random>
#include <vector>

namespace arcstorm {
struct Point {
    double x,y;
    Point operator+(Point b) const {return {x+b.x,y+b.y};}
    Point operator*(double k) const {return {x*k,y*k};}
};
using Path=std::vector<Point>;
constexpr double tau=6.283185307179586;
inline Point polar(double a,double r=1){return {r*std::cos(a),r*std::sin(a)};}

class Storm {
    struct Bolt {Path line; double weight;};
    enum class Spread { Both, Inward, Outward };
    struct Flash {
        Spread spread=Spread::Both;
        std::vector<Bolt> lines;
        Point anchor{};
        unsigned color=0;
        double age=1, extent=1;
    };
    Flash center,side[3];
    struct Band { double level=0,prev=0,mean=0,cool=0,queue=0,peak=0; };
    std::array<Band,4> bands{};
    static constexpr unsigned colors[]={0x90ff00,0xffe600,0xff1010,0xff00ff};
    double elapsed=0,lockout=0;
    bool automatic=true;
    int forced=-1;
    static double curve(double t){
        t=std::clamp(t/4.,0.,1.);
        return 5+995*t*t*(3-2*t);
    }
    // Integral of the smoothstep speed ramp, in RPM seconds.
    static double distance(double t){
        double u=std::min(t/4.,1.);
        return 5*t+3980*u*u*u*(1-.5*u)+995*std::max(0.,t-4.);
    }
    std::mt19937 gen{std::random_device{}()};
    double noise(){return std::uniform_real_distribution<double>(-1,1)(gen);}
    double phase=0,previous=0,average=0,contact=0,sparkAge=1;
    double bassWait=0,bassPeak=0;
    // Keep quiet strikes visible without letting them fill the ring.
    static double extent(double strength){
        return .24+.76*std::clamp(strength,0.,1.);
    }
    bool pending=false;
    void fork(Flash& flash,Point start,double angle,double length,int depth,bool reachRing=false){
        Path line{start};
        const Point target=reachRing?polar(angle):Point{};
        double direction=angle;
        int n=depth==2?38:depth==1?15:7;
        for(int i=1;i<=n;++i){
            direction+=.22*noise()+.14*(angle-direction);
            start=start+polar(direction+.78*noise(),length/n*(1+.44*noise()));
            // Distribute the correction along the path before growing forks.
            if(reachRing)
                start=start+(target+start*(-1.))*(1./(n-i+1));
            // The plane tangent to the central exclusion disc also
            // keeps the entire segment out, not just its endpoints.
            if(flash.color){
                const auto n=flash.anchor;
                double projection=start.x*n.x+start.y*n.y;
                if(flash.spread==Spread::Outward){
                    // An exterior tangent half-plane keeps even chords outside.
                    if(projection<1.)start=start+n*(2*(1.-projection));
                }else{
                    if(flash.spread==Spread::Inward){
                        const double r=std::hypot(start.x,start.y);
                        if(r>1.)start=start*((2.-r)/r);
                    }
                    if(start.x*n.x+start.y*n.y<.48){
                        start=start+n*(.48-(start.x*n.x+start.y*n.y));
                        if(flash.spread==Spread::Inward){
                            const Point tangent{-n.y,n.x};
                            const double y=start.x*tangent.x+start.y*tangent.y;
                            start=n*.48+tangent*std::clamp(y,-.877,.877);
                        }
                    }
                }
            }
            line.push_back(start);
            if(depth && (i==n/3 || i==2*n/3))
                fork(flash,start,direction+(noise()>0?1:-1)*(.73+.34*noise()),length*.38,depth-1);
        }
        flash.lines.push_back({std::move(line),depth==2?1.:depth==1?.51:.24});
    }
    void strike(double strength,double crossing){
        center.extent=extent(strength);
        center.age=0;
        center.lines.clear();
        // Anchor the main discharge at the collision and the opposite rim.
        for(int i=0;i<2;++i)
            fork(center,{0,0},crossing+i*tau/2,1.09,2,true);
        for(int i=1;i<10;++i){
            if(i==5)continue;
            fork(center,{0,0},crossing+i*tau/10+.19*noise(),
                 1.09*center.extent*(.99+.19*noise()),2);
        }
    }
    void impact(int index,double strength){
        // Reuse the oldest flash, independently of the physical crossing.
        Flash& f=*std::max_element(std::begin(side),std::end(side),
            [](const Flash& a,const Flash& b){return a.age<b.age;});
        const double azimuth=noise()*tau*.5;
        f.extent=extent(strength);
        f.age=0;
        f.lines.clear();
        f.anchor=polar(azimuth);
        f.color=colors[index];
        // Roll once per discharge so every descendant inherits the same side.
        const int roll=std::uniform_int_distribution<int>(0,3)(gen);
        f.spread=roll<2?Spread::Both:roll==2?Spread::Inward:Spread::Outward;
        for(int i=0;i<7;++i){
            double angle;
            if(f.spread==Spread::Both)angle=tau*i/7+.18*noise();
            else{
                const double axis=f.spread==Spread::Inward?tau/2:0.;
                angle=axis+(i-3)*.43+.095*noise();
            }
            double len=(.43+.46*std::abs(std::sin(angle)))*(1+.12*noise());
            fork(f,f.anchor,azimuth+angle,len*f.extent,2);
        }
    }
public:
    double rpm=5;
    void adjust(int delta){automatic=false;rpm=std::clamp(std::round(rpm)+delta,5.,1000.);}
    void trigger(){pending=true;}
    void test(int i){forced=i;}
    void spectrum(std::span<const float> bins,int rate){
        constexpr int edges[]={150,500,2000,6000,16000};
        for(auto& b:bands)b.level=0;
        for(size_t i=1;i<bins.size();++i){
            double hz=double(i)*rate/(2*bins.size());
            if(hz<=150 || hz>16000)continue;
            int k=0;
            while(k<3 && hz>edges[k+1])++k;
            bands[k].level=std::max(bands[k].level,double(bins[i]));
        }
    }
    void advance(double dt,double bass,double kick){
        double travel=rpm*dt;
        if(automatic){
            travel=distance(elapsed+dt)-distance(elapsed);
            elapsed+=dt;
            rpm=curve(elapsed);
        }
        double next=phase+tau*travel/60;
        center.age+=dt;
        for(auto& f:side)f.age+=dt;
        sparkAge+=dt;
        lockout-=dt;
        for(auto& b:bands){
            b.cool-=dt;
            b.queue=std::max(0.,b.queue-dt*1.6);
            const double rise=b.level-b.prev;
            if(b.cool<=0 && b.level>.12 && rise>.045 && b.level>b.mean+.045){
                b.queue=std::min(1.,.35+rise);
                b.peak=b.level;
                b.cool=.16;
            }
            if(b.queue>0)b.peak=std::max(b.peak,b.level);
            b.prev=b.level;
            b.mean+=(b.level-b.mean)*(1-std::exp(-dt/.22));
        }
        // Only a recent onset may fire at the next physical crossing.
        bassWait=std::max(0.,bassWait-dt);
        double level=std::clamp(.72*bass+.28*kick,0.,1.);
        if(center.age>.164 && bass>.085 && level>average+.055 &&
           (level-previous>.023 || (level>.19 && previous<=.19))){
            if(bassWait<=0)bassPeak=0;
            bassWait=.15;
        }
        if(bassWait>0)bassPeak=std::max(bassPeak,bass);
        int cross=int(std::floor(next*2/tau));
        if(cross>int(std::floor(phase*2/tau))){
            bool bassHit=pending || bassWait>0;
            if(bassHit){
                strike(pending?1.:bassPeak,cross*tau/2);
                pending=false;
                bassWait=0;
            }
            if(sparkAge>.24 || bassHit){contact=cross*tau/2;sparkAge=0;}
            int winner=-1;
            for(int i=0;i<4;++i)
                if(bands[i].queue>0 && (winner<0 || bands[i].queue>bands[winner].queue))winner=i;
            if(forced>=0 || (winner>=0 && lockout<=0)){
                if(forced>=0)impact(forced,1.);
                else impact(winner,bands[winner].peak);
                for(auto& b:bands)b.queue=0;
                forced=-1;
                lockout=.095;
            }
        }
        phase=std::fmod(next,tau);
        previous=level;
        average+=(level-average)*(1-std::exp(-dt/.18));
    }
    template<class Canvas> void draw(Canvas& c,double radius) const {
        double scale=std::clamp(radius/410.,.35,1.24);
        for(const auto& f:side){
            if(f.age>=.21)continue;
            double power=std::exp(-f.age*15)+.25*std::exp(-std::pow((f.age-.054)/.011,2));
            c.glow(f.anchor*radius,.38*radius*f.extent,f.color,power*.46);
            for(const auto& b:f.lines){
                Path p;
                for(auto v:b.line)p.push_back(v*radius);
                double w=scale*b.weight*(.6+.4*f.extent);
                c.stroke(p,23*w,f.color,.105*power);
                c.stroke(p,9*w,f.color,.36*power);
                c.stroke(p,4*w+1.5*b.weight,f.color,.98*power);
                c.stroke(p,1.8*w+1.35*b.weight,0xffffff,.84*power);
            }
        }
        double age=center.age;
        if(age<.275){
            double light=std::exp(-age*12)+.42*std::exp(-std::pow((age-.074)/.014,2));
            c.glow({0,0},radius*.87*center.extent,0x073aff,light*.39);
            for(auto& b:center.lines){
                Path p;
                for(auto v:b.line)p.push_back(v*radius);
                const double w=scale*b.weight*1.09;
                const double core=1.85*w+1.6*b.weight;
                const double extra=5*b.weight*(.7+.3*center.extent);
                // Layer blue, cyan and white from the halo inward.
                c.stroke(p,28*w+extra,0x042aff,.12*light);
                c.stroke(p,12*w+extra,0x063cff,.31*light);
                c.stroke(p,core+2.1*w+extra,0x105fff,.68*light);
                c.stroke(p,core+1.3*w+.68*extra,0x429cff,.67*light);
                c.stroke(p,core+.43*extra,0xb0deff,.62*light);
                c.stroke(p,core,0xffffff,std::min(1.,1.45*light));
            }
            c.glow({0,0},radius*.21*center.extent,0x73caff,light);
        }
        if(sparkAge<.085)
            c.glow(polar(contact,radius),radius*.135,0xffffff,std::exp(-sparkAge*35)*.8);
        for(int sign:{-1,1}){
            double a=phase*sign;
            // Limit the angular extent independently of frame time.
            const double span=std::min(.78+.00102*rpm,tau*rpm*.045/60);
            const double size=(sign==1?12:9)*scale;
            for(int i=2;i>=0;--i){
                const double head=a-sign*(i==2?.34:i*.139);
                const double orbit=radius+size*(i==2?1.12:i*(-.78));
                Point v=polar(head,orbit);
                double r=i?scale*(i==1?7:5):size;
                const int steps=i?12:36;
                const double step=sign*span*(i?.27:1.)/steps;
                for(int j=0;j<steps;++j){
                    const double k=1-(j+.5)/steps;
                    const double opacity=k*k*(i?.39:.88);
                    const double start=head-step*j;
                    Path arc{polar(start,orbit),polar(start-step*.5,orbit),
                             polar(start-step,orbit)};
                    c.stroke(arc,3.8*r,0xdbeaff,.08*opacity);
                    c.stroke(arc,2*r,0xffffff,.48*opacity);
                    c.stroke(arc,1.52*r,0xffffff,.31*opacity);
                    c.stroke(arc,.95*r,0xffffff,.21*opacity);
                }
                c.glow(v,5*r,0xecf5ff,.32);
                c.glow(v,1.55*r,0xffffff,1);
                c.glow(v,r,0xffffff,1);
            }
        }
    }
};
}
