#pragma once
// Fallback profiler for OpenXR runtimes that do not report GPU timestamps.
// Actual presentation intervals, independent of simulation speed or CSV capture.
// No allocation, no eye buffer changes, no movement of the horizon.
struct FRideBudget22 {
 // Compare each band at the same fraction of its refresh budget. The
 // original policy operated at 60 Hz even with a 90 Hz display.
 int Hz=60;
 void SetDisplay(int report){
    Hz=report>=68&&report<=75?72:report>=77&&report<=82?80:report>=85&&report<=125?90:60;
 }
 struct FBand {
    int Grade=0,Fast=0,Slow=0,Samples=0,Missed=0,Stable=0;
    double Window=0.;
    void Reset(){Samples=Missed=0;Window=0.;}
    bool Sample(double ms){
       if(ms<=0.||ms>175.){Reset();Fast=Stable=Slow=0;return false;}
       Window+=ms<62.?ms:62.;
       if(ms>21.)++Missed;
       if(++Samples<36)return false;
       const double mean=Window/double(Samples);
       const bool late=mean>17.42||Missed>=8;
       // A stable v-synced display cannot fall below 14.89 ms at 60 Hz.
       // Permit recovery after 360 frames without any dropped intervals.
       const bool cheap=mean<14.89&&Missed<=1;
       const bool steady=mean<16.84&&Missed==0;
       if(!steady)Stable=0;else Stable=FMath::Min(Stable+1,10);
       Slow=late?Slow+1:0; Fast=cheap?Fast+1:0;
       const int before=Grade;
       if(Grade<2&&(Slow>=2||mean>28.5)){++Grade;Slow=Fast=Stable=0;}
       else if(Grade>0&&(Fast>=5||Stable>=10)){--Grade;Slow=Fast=Stable=0;}
       Reset();return before!=Grade;
    }
 } Bands[4];
 int Last=-1;
 void Pause(){if(Last>=0){auto& old=Bands[Last];old.Reset();old.Fast=old.Slow=old.Stable=0;}Last=-1;}
 int Push(int band,double ms){
    if(Last!=band){Pause();Last=band;}
    else Bands[band].Sample(ms*(Hz/60.));
    return Bands[band].Grade;
 }
};
