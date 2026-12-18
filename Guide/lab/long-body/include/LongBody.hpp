// Header-only C++17. Units: metres, seconds, radians. X forward, Y right, Z up.
// No engine headers, per-frame file I/O or calls to the renderer.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <deque>
#include <vector>

namespace longbody {
constexpr double pi=3.14159265358979323846;
struct V {
    double x=0,y=0,z=0;
    V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
    V operator*(double b)const{return{x*b,y*b,z*b};}
    V operator/(double b)const{return *this*(1/b);}
    double dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b)const{return{y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double len()const{return std::sqrt(dot(*this));}
    V unit(V fallback)const{const auto n=len();return n>1e-10?*this/n:fallback;}
    bool valid()const{return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
};
inline double sat(double t){return std::clamp(t,0.,1.);}
inline double ease(double x){x=sat(x);return x*x*(3-2*x);}
inline V lerp(V a,V b,double u){return a+(b-a)*u;}
inline V perpendicular(V v,V expected){
    const V other=std::abs(v.z)<.88?V{0,0,1}:V{0,1,0};
    return (expected-v*expected.dot(v)).unit((other-v*other.dot(v)).unit({1,0,0}));
}
// Rotate via the shorter arc, with a known bend plane even at exactly 180 degrees.
inline V steer(V a,V b,double limit,V side){
    const double c=std::clamp(a.dot(b),-1.,1.);
    if(limit>=pi||c>=std::cos(limit))return b;
    V normal=(b-a*c).unit(perpendicular(a,side));
    return (a*std::cos(limit)+normal*std::sin(limit)).unit(a);
}
inline V transport(V from,V to,V up){
    // Bishop frame: no cross(worldUp,forward) singularity above the pole.
    const V k=from.cross(to);
    const double denom=1.+from.dot(to);
    if(denom>1e-6)up=up+k.cross(up)+k.cross(k.cross(up))/denom;
    return perpendicular(to,up);
}
// Biological input is fitted to angular envelopes; silhouette, speed and strength
// are artistic controls. See fit/README.md for units, source trials and errors.
enum class Gait { Auto, Glide, Swim, Crawl, Sidewind, Watch, Legacy, Count };
namespace profile {
constexpr double verticalRatio=2.037216196286062, spatialRatio=1.9075591243080807;
constexpr double cyclesPerSVL=1.35183561430375;
constexpr double yaw[]={.429125,1.366796,1.523979,1.355270,1.129444,1.042302,.963342,.803408,.750044};
constexpr double pitch[]={.089836,.247318,.353136,.245854,.141972,.144268,.146578,.112148,.121870};
inline double envelope(const double (&v)[9], double station){
    double x=sat(station)*8;
    int i=(std::min)(7,static_cast<int>(x));
    return v[i]+(v[i+1]-v[i])*(x-i);
}
}
struct Settings {
    double length=74, tailStart=49, extraTail=0, step=.5, neck=9;
    double neckBend=.079, bodyBend=.204; // radians per metre
    double airSwing=.92, waterSwing=1.42, wavelength=23, frequency=.57;
    double surfaceBand=1.05, response=15, headTurn=3.8;
    double coilRadius=7.4, coilRise=4.8, windingSpeed=22.; // metres wound per second
    double gainAir=.255, gainSwim=.47, gainGround=.52;
    double span()const{return length+extraTail;}
    double at(double bindStation)const{
        double x=std::clamp(bindStation,0.,length);
        return x+extraTail*sat((x-tailStart)/(length-tailStart));
    }
    bool valid()const{
        for(double x:{length,tailStart,extraTail,step,neck,neckBend,bodyBend,airSwing,
            waterSwing,wavelength,frequency,surfaceBand,response,headTurn,coilRadius,coilRise,windingSpeed,gainAir,gainSwim,gainGround})
            if(!std::isfinite(x)||x<0)return false;
        return neck>0&&neck<=tailStart&&tailStart<length&&step>=.001&&step<=neck
          &&span()/step<=4096&&neckBend>0&&bodyBend>=neckBend&&bodyBend*step<pi/2
          &&wavelength>2*step&&response>0&&headTurn>0&&surfaceBand>0&&coilRadius>=1./bodyBend&&windingSpeed>.01;
    }
};
struct Joint {
    V p, forward, up;
    double station=0, wet=0;
    V right()const{return up.cross(forward);}
};
enum class Result { ok, resetAfterJump, invalid };
struct Drive {
    // Supply the simulated head position, independently of the camera.
    V head;
    double seconds=1./60;
    bool coil=false;
    double stroke=1;
    Gait gait=Gait::Auto;
    double bank=0; // radians; cosmetic twist, never fed back to the trajectory
};

class Controller {
    struct Waypoint{double s;V p;};
    Settings cfg;
    std::deque<Waypoint> track; // newest first
    std::vector<Joint> pose;
    std::vector<V> path,entry;
    double distance=0, phase=0, curl=0, energy=1, released=10;
    bool holding=false;
    double phaseV=0, flickClock=10, flickStrength=0, bank=0;
    std::array<double,static_cast<int>(Gait::Count)> mix{};
    std::vector<double> roll;
    bool newDrive=true;
    static double wetness(double signedHeight,double band){
        return ease(.5-.5*signedHeight/band);
    }
    void seed(){
        distance=0;track.clear();
        for(auto const& j:pose)track.push_back({-j.station,j.p});
    }
    void record(V origin,V end,double ds){
        if(ds<=1e-10)return;
        const double pitch=cfg.step*.42;
        const double target=distance+ds;
        while(track.front().s+pitch<=target){
            const double s=track.front().s+pitch;
            track.push_front({s,lerp(origin,end,sat((s-distance)/ds))});
        }
        distance=target;
        while(track.size()>2&&track[track.size()-2].s<distance-cfg.span()-cfg.step)track.pop_back();
    }
    void sample(V head){
        std::size_t k=0;
        path[0]=head;
        for(std::size_t i=1;i<path.size();++i){
            const double s=distance-pose[i].station;
            while(k+1<track.size() && track[k].s>s)++k;
            const auto a=k?track[k-1]:Waypoint{distance,head};
            const auto b=track[k];
            path[i]=lerp(a.p,b.p,sat((a.s-s)/(std::max)(a.s-b.s,1e-12)));
        }
    }
public:
    Controller(){reset({},{1,0,0});}
    // A short pulse travels from the waist to the tail. Call once per event.
    void flick(double side=1){
        if(std::isfinite(side)){flickClock=0;flickStrength=std::clamp(side,-1.,1.);}
    }
    // Roll is separate from the transported basis. This keeps VR cameras level.
    double rollAt(std::size_t i)const{return i<roll.size()?roll[i]:0.;}
    const Settings& settings()const{return cfg;}
    const std::vector<Joint>& joints()const{return pose;}
    std::size_t historySize()const{return track.size();}
    bool configure(Settings s,V head={},V forward={1,0,0},V up={0,0,1}){
        if(!s.valid()||!head.valid()||!forward.valid()||!up.valid()||forward.len()<1e-8)return false;
        cfg=s;
        return reset(head,forward,up);
    }
    bool reset(V head,V forward,V up={0,0,1}){
        if(!head.valid()||!forward.valid()||!up.valid()||forward.len()<1e-8)return false;
        const V f=forward.unit({1,0,0});up=perpendicular(f,up);
        pose.resize(1+static_cast<std::size_t>(std::ceil(cfg.span()/cfg.step)));
        path.resize(pose.size());entry.resize(pose.size());
        for(std::size_t i=0;i<pose.size();++i){
            const double s=(std::min)(cfg.step*double(i),cfg.span());
            pose[i]={head-f*s,f,up,s,0.};
        }
        phase=phaseV=bank=curl=0;flickClock=10;newDrive=true;mix.fill(0.);roll.assign(pose.size(),0.);energy=1;released=10;holding=false;seed();
        return true;
    }
    // Resample at a bind-pose station. Extra length is inserted behind tailStart.
    Joint socket(double bindStation)const{
        const double s=cfg.at(bindStation);
        const auto i=(std::min)(pose.size()-2,static_cast<std::size_t>(s/cfg.step));
        const auto& a=pose[i];const auto& b=pose[i+1];
        double q=sat((s-a.station)/(b.station-a.station));
        V f=lerp(a.forward,b.forward,q).unit(a.forward);
        return{lerp(a.p,b.p,q),f,perpendicular(f,lerp(a.up,b.up,q)),s,a.wet+(b.wet-a.wet)*q};
    }
    // signedHeight(worldPoint) is positive in air, negative underwater.
    // It may sample a wave field or use the local up of a curved world.
    template<class Surface> Result update(Drive d,Surface signedHeight){
        const double dt=d.seconds;
        if(static_cast<unsigned>(d.gait)>=mix.size()||!std::isfinite(d.bank)||!d.head.valid()||!std::isfinite(dt)||dt<=0||dt>1||!std::isfinite(d.stroke))
            return Result::invalid;
        const Joint prev=pose.front();
        const V travel=d.head-prev.p;
        const double ds=travel.len();
        if(ds>cfg.span()*1.25){
            reset(d.head,prev.forward,prev.up);
            for(auto& j:pose)j.wet=wetness(signedHeight(j.p),cfg.surfaceBand);
            return Result::resetAfterJump;
        }
        const bool requested=d.coil&&ds<1e-7;
        if(holding&&!requested){
            // Snapshot the actual coiled spine. Each link exits only after the head has
            // travelled its own distance, instead of replacing the whole shape at once.
            seed();curl=0;released=0;
        }
        if(!holding&&requested)for(std::size_t i=0;i<pose.size();++i)entry[i]=pose[i].forward;
        holding=requested;
        record(prev.p,d.head,ds);sample(d.head);
        const double speed=ds/dt;
        const V desired=travel.unit(prev.forward);
        V headF=steer(prev.forward,desired,dt*cfg.headTurn,prev.right());
        V headU=transport(prev.forward,headF,prev.up);
        auto& head=pose[0];
        head={d.head,headF,headU,0,wetness(signedHeight(d.head),cfg.surfaceBand)};
        const double gain=-std::expm1(-dt*cfg.response);
        const double swim=.27+.73*ease(speed/8);
        energy+=(sat(d.stroke)*swim-energy)*(-std::expm1(-dt*5));
        const double delta=dt*2*pi*cfg.frequency*(.48+.52*swim);
        phase=std::fmod(phase+delta,2*pi);phaseV=std::fmod(phaseV+delta*profile::verticalRatio,2*pi);
        const double ramp=newDrive?1.:-std::expm1(-dt*6.);
        newDrive=false;flickClock+=dt;
        for(std::size_t k=0;k<mix.size();++k)
            mix[k]+=ramp*((k==static_cast<std::size_t>(d.gait)?1.:0.)-mix[k]);
        auto amount=[&](Gait g){return mix[static_cast<int>(g)];};
        bank+=(std::clamp(d.bank,-pi,pi)-bank)*(-std::expm1(-dt*7.));
        roll[0]=bank;
        if(holding)curl=(std::min)(cfg.span()-cfg.neck,curl+dt*cfg.windingSpeed);
        else released+=dt;
        const double pitch=cfg.coilRise/(2*pi*cfg.coilRadius);
        V lastTarget=d.head, guideF=headF, guideU=headU;
        for(std::size_t i=1;i<pose.size();++i){
            auto& j=pose[i]; const auto& parent=pose[i-1];
            const double s=j.station,h=s-parent.station;
            roll[i]+=(roll[i-1]-roll[i])*(-std::expm1(-dt*48./h));
            V aim;
            if(holding){
                // Take in the distal length first. No whole-body angular sweep.
                const double arc=(std::max)(0.,s-(cfg.span()-curl));
                const double theta=arc/cfg.coilRadius;
                const double angle=std::acos(std::clamp(entry[i].dot(headF),-1.,1.));
                const V base=steer(entry[i],headF,angle*ease(curl/(cfg.span()-cfg.neck)),head.right());
                aim=(base*std::cos(theta)+headU.cross(base)*std::sin(theta)
                    +headU*(headU.dot(base)*(1.-std::cos(theta))+pitch*ease(arc/3.))).unit(parent.forward);
            }else{
                const auto after=(std::min)(i+1,path.size()-1);
                V f=(path[i-1]-path[after]).unit(guideF);
                guideU=transport(guideF,f,guideU); guideF=f;
                const double water=wetness(signedHeight(path[i]),cfg.surfaceBand);
                const double a=(cfg.airSwing+(cfg.waterSwing-cfg.airSwing)*water)
                    *energy*ease((released-s*.014)/.47)*ease((s-.4*cfg.neck)/(1.5*cfg.neck))
                    *(.64+.57*ease((s-cfg.tailStart)/(cfg.span()-cfg.tailStart)));
                const double phi=2*pi*s/cfg.wavelength-phase;
                V offset=guideU.cross(f)*(a*std::sin(phi))+guideU*(a*(.36-.22*water)*std::sin(phi+.9));
                V target=path[i]+offset;
                const V classic=(lastTarget-target).unit(parent.forward);
                lastTarget=target;
                // Fit in angle space to keep track steering separate from visible flexion.
                // Use the old bind stations up to the tail insert, not normalized spine indices.
                const V right=guideU.cross(f);
                const double u=s/cfg.length;
                const double svl=cfg.length*.75;
                const double autoWet=amount(Gait::Auto)*water;
                const double dry=amount(Gait::Glide)+amount(Gait::Auto)-autoWet;
                const double wet=amount(Gait::Swim)+autoWet;
                const double x=2*pi*s/svl*profile::cyclesPerSVL;
                const double lead=ease((s-.33*cfg.neck)/(1.27*cfg.neck));
                const double resume=ease((released-s*.014)/.47);
                const double power=energy*lead*resume;
                const double hAir=profile::envelope(profile::yaw,u)*std::sin(x-phase);
                const double vAir=profile::envelope(profile::pitch,u)
                    *std::sin(profile::spatialRatio*x-phaseV+.5*pi);
                const double swimPhi=2*pi*s/(.69*svl)-phase;
                // N. helvetica, N. tessellata, L. saintgironsi and A. laevis:
                // positional amplitude medians at head, centre and tail in SVL units.
                const double env=(u<.5?.0445+.038*u:.083+.082*sat((u-.5)*2))/.124;
                const double crawlPhi=2*pi*s/(.50*cfg.length)-phase;
                const double sidePhi=2*pi*s/(.56*cfg.length)-phase;
                const double glideGain=cfg.gainAir*(cfg.airSwing/.92);
                double yaw=power*(dry*glideGain*hAir
                      +wet*cfg.gainSwim*(cfg.waterSwing/1.42)*env*std::sin(swimPhi)
                      +amount(Gait::Crawl)*cfg.gainGround*std::sin(crawlPhi)
                      +amount(Gait::Sidewind)*(.57+.76*std::sin(sidePhi)));
                double pitchWave=power*(dry*glideGain*vAir
                      +amount(Gait::Sidewind)*.19*std::cos(sidePhi));
                const double alert=resume*amount(Gait::Watch)*(.15+.85*sat(d.stroke));
                yaw+=alert*(.07*std::sin(phase+.9)*std::exp(-s/cfg.neck)+.10*std::sin(2*pi*s/(2.2*cfg.wavelength)-phase));
                pitchWave+=alert*(.63*ease(s/(cfg.neck*1.4))*(1-ease((s-cfg.neck*1.8)/(cfg.neck*1.7))));
                const double posterior=sat((s-.37*cfg.length)/(cfg.span()-.37*cfg.length));
                const double eventTime=(flickClock-.67*posterior)/.158;
                const double snap=flickStrength*resume*ease(posterior*1.8)*(.2+.8*posterior);
                if(eventTime<7.){
                    yaw+=snap*(1.15*std::exp(-eventTime*eventTime)-.82*std::exp(-.85*(eventTime-1.95)*(eventTime-1.95)));
                    pitchWave+=snap*.26*std::exp(-eventTime*eventTime);
                }
                const V bent=(f*std::cos(yaw)+right*std::sin(yaw))*std::cos(pitchWave)+guideU*std::sin(pitchWave);
                aim=lerp(bent,classic,amount(Gait::Legacy)).unit(parent.forward);
            }
            const double bend=cfg.neckBend+(cfg.bodyBend-cfg.neckBend)*ease((s-cfg.neck)/(cfg.neck*.5));
            const double error=std::acos(std::clamp(j.forward.dot(aim),-1.,1.));
            const V filtered=steer(j.forward,aim,error*gain,parent.right());
            const V f=steer(parent.forward,filtered,h*bend,parent.right());
            j.p=parent.p-f*h;
            j.forward=f;j.up=transport(parent.forward,f,parent.up);
            j.wet=wetness(signedHeight(j.p),cfg.surfaceBand);
        }
        return Result::ok;
    }
    Result update(Drive d){return update(d,[](V){return 1e15;});}
};
} // namespace longbody
