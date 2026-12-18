#pragma once
#include "LongBody.hpp"

namespace longbody::demo {
// Reference root paths, not input locks. Games can feed the same Drive fields
// from their own navigation/physics or replace the water height callback.
constexpr int count=10,hz=120;
constexpr double durations[count]={3,3,3,3,3,4,4,6,4,4};
inline Drive input(int m,double t){
    Drive d{};
    d.seconds=1./hz;
    switch(m){
    case 0: // Watch: raise the muzzle and look, keep the shoulders behind it.
        d.gait=Gait::Watch; d.head={0,0,11};break;
    case 1:
        d.gait=Gait::Crawl;d.head={15*t,1.4*std::sin(t*3.55),1.4};break;
    case 2:
        d.gait=Gait::Sidewind;d.head={10*t,.38*std::sin(t*3.55),1.9};break;
    case 3:
        d.gait=Gait::Swim; d.head={21*t,1.2*std::sin(3.55*t),-5};break;
    case 4:
        d.gait=Gait::Glide; d.head={26*t,.9*std::sin(2*t),12+1.1*std::sin(1.8*t)};
        d.bank=.38*std::sin(2.55*t);break;
    case 5: { // Turn back and pass the tail.
        double u=std::clamp(t-.4,0.,pi*12/25),a=u*25/12;
        d.head={12*std::sin(a)+25*(t-.4-u)*std::cos(a),12*(1-std::cos(a)),15+4*ease(u)};
        d.bank=-.91*std::sin(a);break;}
    case 6: {
        const double u=std::clamp(t-.15,0.,pi),a=u*2;
        d.head={12*std::sin(a)+24*(t-.15-u),8*ease(a/(2*pi)),5+12*(1-std::cos(a))};
        d.stroke=.64;break;}
    case 7:
        d.head={std::max(0.,t-3.75)*26,0,13};d.coil=t>=0&&t<=3.75;
        d.stroke=.6;break;
    case 8:
        d.head={13*t,0,12+4*ease((t-.4)/.92)-4*ease((t-2.5)/.8)};
        d.bank=.68*std::sin(3*t); d.stroke=.68; break;
    default:
        d.head={19*t,0,11*std::cos(1.64*t)};break;
    }
    return d;
}
inline double water(V p){return p.z-.27*std::sin(.2*p.x+.14*p.y);}
inline Result advance(Controller& c,int clip,int tick){
    double t=double(tick)/hz;
    if(clip==8&&(tick==hz/2||tick==hz*2+hz/4))c.flick(tick==hz/2?1.:-1.);
    return c.update(input(clip,t),water);
}
} // namespace longbody::demo
