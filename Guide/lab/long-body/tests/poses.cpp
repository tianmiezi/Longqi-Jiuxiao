#include "../examples/Director.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace longbody;

int main(int argc,char**argv){
    std::ofstream stream;
    if(argc==2){
        stream.open(argv[1],std::ios::binary);
        if(!stream.good())return 2;
    }
    using namespace demo;
    int errors=0;
    auto test=[&](bool b,const char* label){
        if(!b)++errors;
        std::cout<<(b?"pass  ":"FAIL  ")<<label<<"\n";
    };
    Controller c;
    for(int m=0;m<count;m++){
        c.reset(input(m,-3.).head,{1,0,0});
        double maxStep=0, turns=0,wet=0,neck=0,stretch=0,roll=0,range=0;
        V previous{};
        bool finite=true;
        for(int j=-3*hz+1;j<int(durations[m]*hz);++j){
            if(advance(c,m,j)!=Result::ok)return 3;
            const auto& chain=c.joints();
            const auto& last=chain.back();
            if(j>=0){
                maxStep=std::max(maxStep,(last.p-previous).len());
                for(std::size_t k=0;k<chain.size();++k){
                    const auto& q=chain[k];
                    if(k){
                        const auto& p=chain[k-1];
                        stretch=std::max(stretch,std::abs((q.p-p.p).len()-(q.station-p.station)));
                        auto a=std::acos(std::clamp(p.forward.dot(q.forward),-1.,1.));
                        if(q.station<=9.)neck=std::max(neck,a/.5);
                        turns=std::max(turns,a/.5);
                    }
                    finite=finite&&q.p.valid()&&q.forward.valid()&&q.up.valid()&&
                        std::abs(q.forward.dot(q.up))<1e-7&&std::isfinite(c.rollAt(k));
                    roll=std::max(roll,std::abs(c.rollAt(k)));
                    if(j%5==0&&argc==2){
                        float row[]={float(q.p.x),float(q.p.y),float(q.p.z),
                           float(q.up.x),float(q.up.y),float(q.up.z),
                           float(q.wet),float(c.rollAt(k))};
                        stream.write(reinterpret_cast<const char*>(row),sizeof(row));
                    }
                }
                wet=std::max(wet,std::abs(chain[0].wet-last.wet));
                range=std::max(range,std::abs(chain[90].p.z-chain[0].p.z));
            }
            previous=last.p;
        }
        std::cout<<"clip="<<m<<" max_tail_step_m="<<maxStep<<" neck_rad/m="<<neck<<" bend_rad/m="<<turns<<"\n";
        test(finite&&neck<=.079001&&turns<=.204001&&stretch<1.e-7,"basis, spacing and curvature");
        if(m==2)test(range>.4,"lift is present during sidewinding");
        if(m==5)test(roll>.7,"bank propagation");
        if(m==9)test(wet>.9,"breach and dive span different media");
    }
    Controller ctrl,twin;
    double headError=0,tipEffect=0,peak=0;
    for(int i=0;i<5*hz;++i){
        auto in=input(4,double(i)/hz);
        if(i==hz)ctrl.flick(-1.);
        ctrl.update(in);twin.update(in);
        headError=std::max(headError,(ctrl.socket(9).p-twin.socket(9).p).len());
        tipEffect=std::max(tipEffect,(ctrl.joints().back().p-twin.joints().back().p).len());
    }
    test(headError<1.e-8&&tipEffect>5,"flick has distal action only");
    std::cout<<"flick_peak_tip_deviation_m="<<tipEffect<<"\n";
    for(int i=0;i<6*hz;++i){
        auto q=ctrl.joints().back();
        auto in=input(4,5.+double(i)/hz);
        in.gait=static_cast<Gait>(i/hz);
        ctrl.update(in);
        peak=std::max(peak,(q.p-ctrl.joints().back().p).len());
    }
    std::cout<<"blend_tail_step_m="<<peak<<"\n";
    test(peak<2.2,"consecutive gait blending");
    if(argc==2){stream.flush();if(!stream.good())return 2;}
    std::cout<<"failures="<<errors<<"\n";
    return errors?1:0;
}
