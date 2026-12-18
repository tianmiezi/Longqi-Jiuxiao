#include "LongBody.hpp"
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
using namespace longbody;
static int failures=0;
static void check(bool good,const char* why){
    std::cout<<(good?"pass  ":"FAIL  ")<<why<<"\n";
    if(!good)++failures;
}
double angle(V a,V b){return std::acos(std::clamp(a.dot(b),-1.,1.));}
struct Audit {
    bool finite=true;
    double stretch=0,ortho=0,neck=0,bend=0,worstFlip=1;
    std::vector<V> prev;
    void tick(const Controller& c){
        const auto& q=c.joints();
        if(prev.empty())for(const auto& j:q)prev.push_back(j.up);
        for(std::size_t k=0;k<q.size();++k){
            const auto& j=q[k];
            finite=finite&&j.forward.valid()&&j.up.valid()&&j.p.valid()&&j.wet>=0&&j.wet<=1;
            ortho=std::max({ortho,std::abs(j.up.dot(j.forward)),std::abs(j.forward.len()-1),std::abs(j.up.len()-1)});
            worstFlip=std::min(worstFlip,prev[k].dot(j.up));
            prev[k]=j.up;
            if(!k)continue;
            const auto& a=q[k-1];const double ds=j.station-a.station;
            stretch=std::max(stretch,std::abs((j.p-a.p).len()-ds));
            double curvature=angle(j.forward,a.forward)/ds;
            bend=std::max(bend,curvature);
            if(j.station<=c.settings().neck)neck=std::max(neck,curvature);
        }
    }
};
struct Frame {
    V head;
    bool coil=false;
};
Frame flight(int test,double t){
    if(test==0){
        // Horizontal 180-degree turn followed by a straight return.
        const double u=std::clamp(t-.7,0.,pi*14/23);
        const double a=u*23/14,over=t-.7-u;
        return {{14*std::sin(a)+23*over*std::cos(a),14*(1-std::cos(a)),5}};
    }
    if(test==1){
        // Pitch through the zenith; a small lateral offset avoids the outbound line.
        const double u=std::clamp(t-.7,0.,2*pi*12/24);
        const double a=u*2,over=t-.7-u;
        return {{12*std::sin(a)+24*over,7*ease(a/(2*pi)),5+12*(1-std::cos(a))}};
    }
    if(test==2)return {{t<.5?(t-.5)*16:std::max(0.,t-4.2)*23,0,13},t>=.5&&t<=4.2};
    if(test==3)return {{17*t,2.4*std::sin(t*1.7),11*std::cos(t*1.18)}};
    return {{21*t,9*std::sin(1.31*t),6*std::sin(.83*t)}};
}
Controller scenario(int test,int hz,std::ostream* movie=nullptr){
    Controller c;
    c.reset(flight(test,0).head,{1,0,0});
    Audit audit;
    V tail0{},tailHeld{},tailRelease{};
    double yaw=0,releaseStep=0,sweep=0,windPeak=0;
    V lastTail=c.joints().back().p;
    for(int k=1;k<=8*hz;++k){
        double t=double(k)/hz;const auto cmd=flight(test,t);
        auto state=c.update({cmd.head,1./hz,cmd.coil,1},[test](V p){
            return test==3?p.z-.32*std::sin(.2*p.x+.14*p.y):10000.;
        });
        if(state!=Result::ok){++failures;break;}
        audit.tick(c);
        const auto& q=c.joints();
        if(test==0){
            if(k==hz*7/10)tail0=q.back().p;
            if(k==hz*17/10)tailHeld=q.back().p;
            if(k==hz*3)sweep=q.back().forward.x;
        }
        if(test==2){
            if(t>.5 && t<=4.2)windPeak=std::max(windPeak,(q.back().p-lastTail).len()*hz);
            lastTail=q.back().p;
            if(k==hz*4){
                for(std::size_t i=1;i<q.size();++i){
                    V f=q[i-1].forward,g=q[i].forward;
                    yaw+=std::atan2(f.x*g.y-f.y*g.x,f.x*g.x+f.y*g.y);
                }
                tailHeld=q.back().p;
            }
            if(k==hz*42/10)tail0=q.back().p;
            if(k==hz*42/10+1)releaseStep=(tail0-q.back().p).len();
            if(k==hz*45/10)tailRelease=q.back().p;
        }
        if(movie && k%(hz/24)==0){
            const auto frame=k/(hz/24)-1;
            for(std::size_t i=0;i<q.size();++i){
                auto& j=q[i];
                *movie<<test<<','<<frame<<','<<i<<','<<j.p.x<<','<<j.p.y<<','<<j.p.z
                      <<','<<j.up.x<<','<<j.up.y<<','<<j.up.z<<','<<j.wet<<'\n';
            }
        }
    }
    const auto& q=c.joints();
    if(hz==120){
        std::cout<<"\nroute="<<test<<" max_length_error_m="<<audit.stretch<<" max_basis_error="<<audit.ortho
                 <<" max_neck_rad/m="<<audit.neck<<" min_up_dot="<<audit.worstFlip<<"\n";
        check(audit.finite&&audit.stretch<1e-8&&audit.ortho<1e-8&&audit.bend<=.204001&&audit.neck<=.079001,"finite, fixed spacing, orthonormal, bend limits");
        check(audit.worstFlip>.95,"no sudden joint frame flip");
        check(c.historySize()<4*c.joints().size(),"bounded history");
        if(test==0)check((tailHeld-tail0).len()>14 && tailHeld.x>tail0.x && sweep>.5 && q.back().forward.x<-.9,"tail runs onward while head returns");
        if(test==2){
            std::cout<<"turns="<<yaw/(2*pi)<<" tail_delta_at_launch_m="<<releaseStep
                     <<" after_0.3s_m="<<(tailHeld-tailRelease).len()<<"\n";
            std::cout<<"coil_peak_tail_mps="<<windPeak<<"\n";
            check(windPeak<50.,"tail-first winding speed on stock rig");
            check(yaw>2*pi&&yaw<3*pi&&releaseStep<.45&&(tailHeld-tailRelease).len()<5&&q.back().forward.x>.85,"coil holds and pays out without dropping tail");
        }
    }
    return c;
}
int main(int argc,char** argv){
    std::ofstream out;
    if(argc==2){
        out.open(argv[1]);
        if(!out.good())return 2;
        out<<"route,frame,joint,x,y,z,upX,upY,upZ,wet\n"<<std::fixed<<std::setprecision(5);
    }
    Controller a,b;
    Settings s;
    Settings bad=s;bad.step=0;
    check(!a.configure(bad)&&a.update({{},0})==Result::invalid&&
          a.update({{std::numeric_limits<double>::quiet_NaN(),0,0}})==Result::invalid,"reject invalid input");
    s.extraTail=17.25;
    check(b.configure(s)&&b.socket(74).station==91.25,"fractional tail extension");
    double bodyError=0;
    for(int j=1;j<=360;j++){
        Drive d{flight(4,j/60.).head,1./60};
        a.update(d);b.update(d);
        for(double anchor:{9.,46.75,49.})
            bodyError=std::max(bodyError,(a.socket(anchor).p-b.socket(anchor).p).len());
    }
    check(bodyError<1e-9,"front and hind sockets invariant after tail extension");
    check(a.update({{500,0,0}})==Result::resetAfterJump,"teleport recovery");
    a.reset({0,0,10},{1,0,-.5});
    double times[3]={};int counts[3]={};
    for(int j=0;j<=660;j++){
        double t=j/120.;
        a.update({{18*t,0,10-9*t},1./120,false,0},[](V p){return p.z;});
        int i=0;
        for(double r:{0.,37.,74.}){
            auto body=a.socket(r);
            if(!counts[i]&&body.wet>=.5){times[i]=t;counts[i]++;}
            ++i;
        }
    }
    std::cout<<"water_crossings_s="<<times[0]<<","<<times[1]<<","<<times[2]<<"\n";
    check(times[0]>0&&times[1]-times[0]>1.5&&times[2]-times[1]>1.5,"head, middle, tail enter separately");
    a.reset({0,0,0},{1,0,0});
    a.update({{-1,0,0}});
    for(int k=0;k<500;k++)a.update({{-1,0,0}});
    check(a.joints().back().p.valid()&&a.historySize()<155,"stationary and reverse");
    for(int test=0;test<5;test++){
        auto fine=scenario(test,120,argc==2&&test<4?&out:nullptr);
        auto coarse=scenario(test,30);
        double error=0;
        for(int i=0;i<=74;i++)error=std::max(error,(fine.socket(i).p-coarse.socket(i).p).len());
        std::cout<<"30_vs_120Hz_end_pose_max_delta_m="<<error<<"\n";
        check(error<1.5,"sample-rate drift below 1.5 m on final pose");
    }
    if(argc==2){out.flush();if(!out.good())return 2;}
    std::cout<<"\nfailures="<<failures<<"\n";
    return failures?1:0;
}
