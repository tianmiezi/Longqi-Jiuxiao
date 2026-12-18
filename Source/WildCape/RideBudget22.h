#pragma once
// Fallback profiler for OpenXR runtimes that do not report GPU timestamps.
// Actual presentation intervals, independent of simulation speed or CSV capture.
// No allocation, no eye buffer changes, no movement of the horizon.
struct FRideBudget22 {
 struct FBand {
    int Grade=0,Fast=0,Slow=0,Samples=0,Missed=0;
    double Window=0.;
    void Reset(){Samples=Missed=0;Window=0.;}
    bool Sample(double ms){
       if(ms<=0.||ms>175.){Reset();return false;}
       Window+=ms<62.?ms:62.;
       if(ms>21.)++Missed;
       if(++Samples<36)return false;
       const double mean=Window/double(Samples);
       const bool late=mean>17.42||Missed>=8;
       const bool cheap=mean<14.89&&Missed<=1;
       Slow=late?Slow+1:0; Fast=cheap?Fast+1:0;
       const int before=Grade;
       if(Grade<2&&(Slow>=2||mean>28.5)){++Grade;Slow=Fast=0;}
       else if(Grade>0&&Fast>=5){--Grade;Slow=Fast=0;}
       Reset();return before!=Grade;
    }
 } Bands[4];
 int Last=-1;
 void Pause(){if(Last>=0)Bands[Last].Reset();Last=-1;}
 int Push(int band,double ms){
    if(Last!=band){Pause();Last=band;}
    else Bands[band].Sample(ms);
    return Bands[band].Grade;
 }
};
