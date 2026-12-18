#include "FlightAudio.h"
#include "Cape.h"
#include "CapeField.h"
#include "CloudDragon.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "AudioDevice.h"
#endif
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/MemoryReader.h"

namespace Passage {
constexpr int Hz=48000;
enum ETrack:int {Low,Open,High,Cloud,Cliff,Space,Grass,Forest,Slow,Cruise,Fast,Falls,Current,Dive,Breach,Whale,Count};
constexpr int Beds=Dive;
struct FClip {
    const int16* Samples=nullptr;
    int Frames=0,Channels=0;
    float Scale=0;
};
struct FControl {
    float Gain[Count]{};
    int Trigger[Count]{};
    int Offset[Count]{};
    int Contact[Count]{};
    float Touch[3]{},Pan[3]{},Slip[3]{};
    int Cue=-1;
    int Crest23=0;
    bool Airshow23=false;
    float Music=0.f;
    int Cut=0;
};
// Wind trim is independent of the water, terrain, calls and abilities.
static TAutoConsoleVariable<float> WindTrim(TEXT("Longqi.Wind"),.25f,TEXT("Air, cloud and cliff wind only. 0 mutes, default 0.25, maximum 1."));
static TAutoConsoleVariable<float> SkimTrim(TEXT("Longqi.Skim"),.36f,TEXT("Surface glide sound only. Default 0.36, zero mutes."));
static TAutoConsoleVariable<float> BrushTrim(TEXT("Longqi.Contact"),.86f,TEXT("Scales touching vegetation, rock and ice. 0 mutes."));
static TAutoConsoleVariable<float> Level(TEXT("Longqi.Ambience"),1.f,TEXT("Wind, water and terrain mix, from 0 to 1.5"));
double Blend(double a,double b,double x){
    const double u=FMath::Clamp((x-a)/(b-a),0.,1.);
    return u*u*(3.-2.*u);
}
double Power(double x){return FMath::Sqrt(FMath::Clamp(x,0.,1.));}
#include "BodyContact.inl"
#include "FlightScore.inl"
struct FBank {
    TArray<uint8> Bytes;
    FClip Clips[Count];
    bool Load(){
        const FString file=FPaths::ProjectContentDir()/TEXT("Survey/FlightAudio/Passages.lqa");
        if(!FFileHelper::LoadFileToArray(Bytes,*file)||Bytes.Num()<20)return false;
        FMemoryReader r(Bytes,true);
        uint32 magic=0,version=0,rate=0,count=0,crc=0;
        r<<magic<<version<<rate<<count<<crc;
        if(magic!=0x5846514c||version!=2||rate!=Hz||count!=Count||FCrc::MemCrc32(Bytes.GetData()+20,Bytes.Num()-20)!=crc)return false;
        for(int i=0;i<Count;++i){
            if(r.TotalSize()-r.Tell()<20)return false;
            uint32 id=0,frames=0,channels=0,loop=0;
            float scale=0;
            r<<id<<frames<<channels<<loop<<scale;
            if(r.IsError()||id!=uint32(i)||frames<Hz||frames>Hz*30||(channels!=1&&channels!=2)
                ||loop!=uint32(i<Beds)||(loop&&channels!=1)||!(scale>0.f&&scale<.00008f))return false;
            const int64 n=int64(frames)*channels*2;
            if(n>r.TotalSize()-r.Tell())return false;
            Clips[i]={reinterpret_cast<const int16*>(Bytes.GetData()+r.Tell()),int(frames),int(channels),scale};
            r.Seek(r.Tell()+n);
        }
        return r.AtEnd()&&!r.IsError();
    }
};
}
struct FPassageDSP {
    // Immutable after the first map has loaded. Do not duplicate a bank while
    // a retiring map's audio components still own their last mixer callbacks.
    inline static Passage::FBank Bank;
    inline static Passage::FScoreBank Score;
    inline static bool AmbientReady=false;
    Passage::FScorePlayer Music;
    Passage::FBrushVoice Friction[Passage::Surfaces];
    FCriticalSection Gate;
    Passage::FControl Pending,Live;
    float Gain[Passage::Count]{};
    int At[Passage::Count]{};
    int Seen[Passage::Count]{};
    float WindBody=0.f,WindSoft=0.f;
    int Cut=0;
    // Allocated only when explicitly recording a local diagnostic.
    TArray<int16> Capture;
    TAtomic<int32> Captured{0};
    TAtomic<int32> Blocks{0};
    TAtomic<int32> Peak{0};
    void Publish(const Passage::FControl& next){
        FScopeLock lock(&Gate);
        Pending=next;
    }
    void Render(float* output,int frames){
        using namespace Passage;
        // Keep the last complete control state if the game is updating it.
        if(Gate.TryLock()){Live=Pending;Gate.Unlock();}
        if(Live.Cut!=Cut){
            Cut=Live.Cut;
            for(int i=Beds;i<Count;++i)At[i]=Bank.Clips[i].Frames;
        }
        FMemory::Memzero(output,2*frames*sizeof(float));
        for(int i=0;i<Count;++i){
            // Only the five mono wind beds have been mixed at this point.
            // Roll off the sustained hiss with two 1.45 kHz poles at 48 kHz.
            // A little direct sound keeps gusts audible. State spans buffers.
            if(i==Space){
                for(int j=0;j<frames;++j){
                    const float x=output[2*j];
                    WindBody+=.173f*(x-WindBody);
                    WindSoft+=.173f*(WindBody-WindSoft);
                    output[2*j]=output[2*j+1]=.12f*x+.88f*WindSoft;
                }
            }
            const auto& clip=Bank.Clips[i];
            int pos=At[i];
            const bool loop=i<Beds;
            if(!loop){
                if(Live.Trigger[i]!=Seen[i]){
                    Seen[i]=Live.Trigger[i];
                    pos=Live.Offset[i];Gain[i]=0.f;
                }
                if(pos>=clip.Frames||!Seen[i])continue;
            }
            const int n=loop?frames:FMath::Min(frames,clip.Frames-pos);
            const float aim=Live.Gain[i];
            if(aim<.00001f&&Gain[i]<.00001f){
                Gain[i]=0.f;At[i]=loop?(pos+n)%clip.Frames:clip.Frames;
                continue;
            }
            const float tau=loop?(i==Falls?.082f:i==Current?.112f:i>=Slow?.094f:.148f):(aim>Gain[i]?.009f:.06f);
            const float end=FMath::Lerp(Gain[i],aim,1.f-FMath::Exp(-float(n)/(Hz*tau)));
            float value=clip.Scale*Gain[i];
            const float step=clip.Scale*(end-Gain[i])/FMath::Max(n,1);
            int offset=0;
            // On an abrupt acceleration the head can reach the surface
            // earlier than predicted. Join the pre-roll to the contact
            // with a short equal-power overlap, without changing pitch.
            const int contact=Live.Contact[i];
            if(!loop&&pos+Hz/24<contact&&contact+n<clip.Frames){
                const int join=FMath::Min(n,Hz/60);
                const auto* old=clip.Samples+pos*clip.Channels;
                const auto* live=clip.Samples+contact*clip.Channels;
                for(int j=0;j<join;++j){
                    const float u=float(j+1)/join;
                    const float a=FMath::Sqrt(1.f-u),b=FMath::Sqrt(u);
                    const int k=j*clip.Channels,right=k+clip.Channels-1;
                    value+=step;
                    output[2*j]+=value*(old[k]*a+live[k]*b);
                    output[2*j+1]+=value*(old[right]*a+live[right]*b);
                }
                pos=contact+join;offset=join;
            }
            while(offset<n){
                const int len=FMath::Min(clip.Frames-pos,n-offset);
                const int16* source=clip.Samples+pos*clip.Channels;
                float* dst=output+2*offset;
                if(clip.Channels==1){
                    for(int j=0;j<len;++j){
                        value+=step;
                        const float s=*source++*value;
                        *dst+++=s;*dst+++=s;
                    }
                }else{
                    for(int j=0;j<len;++j){
                        value+=step;
                        *dst+++=*source++*value;*dst+++=*source++*value;
                    }
                }
                pos+=len;offset+=len;
                if(loop&&pos==clip.Frames)pos=0;
            }
            Gain[i]=end;At[i]=pos;
        }
        for(int i=0;i<Surfaces;i++)Friction[i].Render(i,Live,output,frames);
        Music.Render(Score,Live,output,frames);
        float peak=0.f;
        for(int j=0;j<frames*2;++j){
            const float a=FMath::Abs(output[j]);
            // Keep the original dynamics. Only soften an exceptional overlap.
            if(a>.82f)output[j]=FMath::Sign(output[j])*(.82f+.16f*(1.f-FMath::Exp(-6.25f*(a-.82f))));
            peak=FMath::Max(peak,FMath::Abs(output[j]));
        }
        const int mark=FMath::RoundToInt(peak*1000000);
        if(mark>Peak.Load())Peak.Store(mark);
        const int used=Captured.Load();
        const int n=FMath::Min(frames*2,Capture.Num()-used);
        if(n>0){
            for(int j=0;j<n;++j)Capture[used+j]=int16(FMath::RoundToInt(output[j]*32767.f));
            Captured.Store(used+n);
        }
        Blocks.Store(Blocks.Load()+1);
    }
};
int32 UFlightBed::GeneratePCMData(uint8* bytes,int32 samples){
    // Work in 1024-frame periods or smaller. A full 4800-frame decode
    // request would make a sudden change of waterline react up to 100 ms late.
    if(!Mixer||samples<2)return 0;
    samples=FMath::Min(samples&~1,2048);
    Mixer->Render(reinterpret_cast<float*>(bytes),samples/2);
    return samples*int32(sizeof(float));
}

namespace Passage {
struct FEnvironment {
    FVector Eye=FVector::ZeroVector,Body=FVector::ZeroVector;
    double Water=0.,Floor=0.,Speed=0.,YawRate=0.,Fall=0.,CloudCover=0.,Altitude=0.;
    double Canopy=0.,Ground=0.,Wall=0.,Cascade=0.,WhaleNear=0.;
    bool Wet=false,Ocean=false,Entering=false,Leaving=false;
};
struct FMotion {
    bool Started=false,WasWet=false;
    FVector Previous=FVector::ZeroVector;
    double PrevSpeed=0.,PrevSurface=0.,NextCall=5.5,UnderTime=0.,Clock=0.,NextTrace=0.;
    double SpeedRise=0.,WindAfter=0.,DepthRate=0.,CallGain=0.;
    double LastWall=0.;
    int PassageNumber=0,Anticipate=-1;
    double Mark=0.,LastCross=-90.,LastCue=-90.;
    bool Trace=false;
    FControl Control;
    void One(int i,double x){
        Control.Trigger[i]++;Control.Contact[i]=0;
        Control.Offset[i]=FMath::RoundToInt(Hz*FMath::Max(0.,x));
        if(Trace)UE_LOG(LogTemp,Display,TEXT("PASSAGE_ONESHOT t=%.3f id=%d start=%.3f"),Clock,i,x);
    }
    void Move(const FEnvironment& s,double dt,float master){
        dt=FMath::Clamp(dt,.0001,.1);
        Clock+=dt;
        const double above=s.Eye.Z-s.Water;
        const double speed=FMath::Max(s.Speed,0.);
        const bool cut=!Started||FVector::DistSquared(s.Eye,Previous)>FMath::Square(FMath::Max(74.,(speed+32.)*dt*3.7));
        if(cut){
            PrevSpeed=speed;PrevSurface=above;WasWet=s.Wet;
            UnderTime=SpeedRise=WindAfter=DepthRate=CallGain=0.;
            LastCross=LastCue=-90.;NextCall=5.5;Anticipate=-1;
            Control.Cut++;
        }
        const double vz=(above-PrevSurface)/dt;
        const double response=1.-FMath::Exp(-dt*11.);
        DepthRate=FMath::Lerp(DepthRate,FMath::Clamp(vz,-240.,240.),response);
        SpeedRise=FMath::Lerp(SpeedRise,FMath::Clamp((speed-PrevSpeed)/dt,-120.,120.),response);
        WindAfter=FMath::Max(WindAfter*FMath::Exp(-dt*3.5),Blend(12.,89.,-SpeedRise)*Blend(15.,65.,PrevSpeed));
        Previous=s.Eye;PrevSpeed=speed;PrevSurface=above;Started=true;
        const bool crossing=s.Wet!=WasWet;
        const bool water=s.Water-s.Floor>.09;
        const double deep=FMath::Max(0.,-above);
        if(crossing){
            // The paired recordings peak at +.40 s and +1.25 s. When
            // crossing is sudden, seek into the onset, never play it late.
            const int event=s.Wet?Dive:Breach;
            const double point=s.Wet?.40:1.25;
            const double elapsed=Clock-LastCross;
            if(Anticipate!=event&&elapsed>.28)One(event,point-.030);
            Control.Contact[event]=FMath::RoundToInt(Hz*(point-.012));
            Anticipate=-1;LastCross=Clock;
            if(Trace)UE_LOG(LogTemp,Display,TEXT("PASSAGE_CROSS t=%.3f wet=%d surface=%.3f"),Clock,s.Wet,above);
        }
        // Forecast from the motion of the listener relative to the moving
        // waterline. Never schedule a release on a level surface skim.
        const bool intent=s.Wet?s.Leaving:s.Entering;
        if(!cut&&!crossing&&intent&&Anticipate<0&&water&&Clock-LastCross>.43&&Clock-LastCue>1.35){
            const int i=s.Wet?Breach:Dive;
            const double span=s.Wet?1.25:.40;
            const double dir=s.Wet?1.:-1.;
            const double approach=DepthRate*dir;
            if(approach>2.8&&vz*dir>2.1&&above*dir<-.26&&s.Fall*dir>1.25){
                // On accelerating ascents the smoothed vertical rate lags far
                // behind the head. Predict from the measured closing rate,
                // with a shorter horizon until the ascent has settled.
                const double instant=vz*dir;
                const double closing=s.Wet?.68*instant+.23*approach+.09*s.Fall:approach;
                const double stable=1.-Blend(.06,.24,FMath::Abs(instant-approach)/FMath::Max(instant,1.));
                const double limit=s.Wet?.54+.61*stable:span;
                const double eta=(FMath::Abs(above)+(s.Wet?.23:.0))/closing;
                if(eta<limit&&eta>.035){
                    One(i,span-eta);
                    Anticipate=i;Mark=Clock+eta;LastCue=Clock;
                }
            }
        }
        if(Anticipate>=0&&(Clock>Mark+.16||!water||!intent||DepthRate*(s.Wet?1.:-1.)<.6)){
            Anticipate=-1;LastCue=Clock;
        }
        WasWet=s.Wet;
        const double age=Clock-LastCross;
        // A quiet, irregular distant call in open water only. Crossing
        // events and the sustained current are independent of this voice.
        if(s.Wet&&s.Ocean&&deep>3.){
            UnderTime+=dt;
            NextCall-=dt*(.72+.28*s.WhaleNear);
            if(NextCall<=0.&&UnderTime>3.5&&age>3.){
                ++PassageNumber;
                CallGain=.44+.44*s.WhaleNear;
                One(Whale,0.);
                NextCall=34.+19.*(.5+.5*FMath::Sin(PassageNumber*8.176+2.));
            }
        }else UnderTime=0.;
        const double lead=Anticipate>=0?Mark-Clock:999.;
        const double wash=s.Wet?0.:FMath::Min(Blend(0.,1.46,age),Blend(-.05,.30,lead));
        const double wet=s.Wet?Blend(0.,.52,age):0.;
        const double shelf=water?Blend(25.,3.1,FMath::Max(0.,FMath::Min(above,s.Body.Z-s.Water))):0.;
        const double skim=shelf*wash*Blend(1.8,18.,speed);
        const double mid=Blend(30.,83.,speed),fast=Blend(113.,185.,speed);
        const double carpet=s.Body.Z-s.Floor;
        const double brush=wash*Blend(2.1,24.,speed)*(1.-shelf)*Blend(2550.,1950.,s.Floor);
        const double copse=Blend(.12,.50,s.Canopy);
        const double grass=Blend(12.,2.8,carpet)*(1.-copse)*Blend(.04,.37,s.Ground);
        const double leaves=Blend(53.,12.,carpet)*copse;
        const double bank=FMath::Clamp(s.Wall,0.,1.);
        const double cloud=s.CloudCover*(1.-bank);
        const double altitude=FMath::Max(0.,s.Altitude);
        // Wind thins after the lower stratosphere. A quiet transition
        // at the edge of space fades to near silence by 86 km.
        const double vacuum=Blend(21000.,79000.,altitude);
        const double low=1.-Blend(180.,3300.,altitude);
        const double high=Blend(3880.,9950.,altitude);
        const double motion=.135+.46*Blend(.15,39.,speed)+.38*Blend(27.,108.,speed)+.23*Blend(113.,195.,speed);
        const double rush=.18*Blend(15.,84.,SpeedRise)+.13*WindAfter+.11*Blend(14.,75.,-s.Fall)
                            +.07*Blend(21.,88.,FMath::Abs(s.YawRate))*Blend(12.,65.,speed);
        const double air=wash*FMath::Min(1.38,motion+rush)*(1.-.18*skim)*(1.-.18*FMath::Max(grass,leaves));
        const double trim=FMath::Clamp(WindTrim.GetValueOnGameThread(),0.f,1.f);
        const double pressure=trim*air*(1.-vacuum)*(1.-vacuum*.76);
        const double pure=pressure*Power(1.-bank-cloud);
        auto bed=[&](int i,double v){Control.Gain[i]=float(v*master);};
        // Cloud and cliff takes already contain the open wind. They replace
        // it by equal power, so passing a wall cannot double the base bed.
        bed(Low,pure*Power(low));
        bed(Open,pure*Power(1.-low-high));
        bed(High,pure*Power(high));
        bed(Cloud,pressure*Power(cloud));
        bed(Cliff,pressure*Power(bank));
        bed(Space,wash*Blend(.09,.75,vacuum)*(.013+.39*(1.-Blend(53500.,86000.,altitude))));
        bed(Grass,brush*grass);
        bed(Forest,brush*leaves);
        const double waterGain=skim*FMath::Clamp(SkimTrim.GetValueOnGameThread(),0.f,1.f);
        bed(Slow,waterGain*Power(1.-mid));
        bed(Cruise,waterGain*Power(mid*(1.-fast)));
        bed(Fast,waterGain*Power(fast)*.84);
        bed(Falls,s.Cascade*wash);
        bed(Current,wet*(.28+.68*Blend(.4,52.,speed)+.17*Blend(60.,137.,speed))*(1.-.24*Blend(9.,160.,deep)));
        bed(Dive,Anticipate==Dive||(s.Wet&&age<3.1)?1.:0.);
        bed(Breach,Anticipate==Breach||(!s.Wet&&age<3.32)?1.:0.);
        bed(Whale,wet*CallGain*Blend(.6,5.,deep));
        if(Trace&&(Clock>=NextTrace||crossing||cut)){
            NextTrace=Clock+.25;
            const float* g=Control.Gain;
            UE_LOG(LogTemp,Display,TEXT("PASSAGE_MIX t=%.3f p=%.2f,%.2f,%.2f speed=%.2f surface=%.2f wet=%d cut=%d low=%.4f open=%.4f high=%.4f cloud=%.4f cliff=%.4f space=%.4f grass=%.4f forest=%.4f slow=%.4f cruise=%.4f fast=%.4f falls=%.4f current=%.4f whale=%.4f"),
                Clock,s.Eye.X,s.Eye.Y,s.Eye.Z,speed,above,s.Wet,cut,g[Low],g[Open],g[High],g[Cloud],g[Cliff],g[Space],g[Grass],g[Forest],g[Slow],g[Cruise],g[Fast],g[Falls],g[Current],g[Whale]);
        }
    }
};
}

class FFlightAudio {
public:
    TSharedPtr<FPassageDSP,ESPMode::ThreadSafe> Mixer;
    TWeakObjectPtr<UAudioComponent> Output;
#if WITH_EDITOR
    bool PrintPreview=false;
    double PrintPhase=0.;
#endif
    Passage::FMotion Run;
    Passage::FTouchField Contact;
    Passage::FScoreConductor Map;
    Passage::FEnvironment Field;
    FVector Local=FVector(0.,0.,1.e9);
    double Refresh=0.,NextDebug=0.;
    void Terrain(double dt,int route,float trees,float cover,double nearest){
        using namespace Passage;
        auto& s=Field;
        const FVector& p=s.Body;
        const double z=p.Z;
        const bool shortMap=route==1,compact=route!=0;
        s.Altitude=JadeField::SoundAltitude(z);
        const double cloudBase=route==2?Cape::RideCloudBase:Cape::CloudBase;
        const double cloudTop=route==2?Cape::RideCloudTop:Cape::CloudTop;
        const double height=(z-cloudBase)/(cloudTop-cloudBase);
        s.CloudCover=Blend(0.,.17,height)*Blend(1.,.67,height)
          *(.84+.12*FMath::Sin(p.X*.0017+p.Y*.0025+Run.Clock*.09));
        s.Ocean=shortMap?p.X>1120.:FMath::Abs(s.Water)<1.7;
        s.WhaleNear=Blend(4260.,445.,nearest);
        if(compact)s.WhaleNear=shortMap?0.:Blend(4280.,905.,FVector2D(p.X-14362.,p.Y-13755.).Size());
        Refresh-=dt;
        if(Refresh>0.&&FVector::DistSquared(p,Local)<64.)return;
        Refresh=.072;Local=p;
        s.Wall=s.Canopy=s.Ground=s.Cascade=0.;s.Floor=0.;
        if(z>(shortMap?2100.:5150.))return;
        s.Floor=Cape::LQ::LocalBed(p);
        if(z-s.Floor<105.&&!s.Wet){
            if(compact){s.Ground=cover;s.Canopy=trees;}
            else if(Cape::LQ::Active()){
                const FVector env=Cape::LQ::Habitat(p.X,p.Y);
                s.Canopy=env.Y;s.Ground=env.X;
            }
            // Sample the banks, including rock beside a watercourse. Never
            // trace the world separately for the two eyes or for each clip.
            for(int i=0;i<8;++i){
                const double t=i*(UE_DOUBLE_PI/8.);
                const double dx=FMath::Cos(t),dy=FMath::Sin(t);
                const auto side=[&](double r){return double(Cape::Height(p.X+r*dx,p.Y+r*dy));};
                const double lip=side(24.);
                const double ridge=side(55.);
                const double wall=FMath::Max(Blend(-3.,14.,lip-z)*Blend(7.,24.,lip-s.Floor),
                    .77*Blend(1.,34.,ridge-z)*Blend(18.,48.,ridge-s.Floor));
                s.Wall=FMath::Max(s.Wall,wall);
            }
            const double crag=Blend(73.,8.,z-s.Floor)*Blend(2200.,3240.,s.Floor);
            s.Wall=FMath::Max(crag*.71,s.Wall);
            s.Ground*=1.-s.Wall;
        }
        if(shortMap||z>1990.)return;
        // Four sinkhole spillways and the surveyed feet of the secondary
        // channels. The main Luoyu roar remains a separate world emitter.
        static const FVector drops[]={
            {-11625,9879,1038},{-10271,9310,1066},{-8954,9981,1024},{-10968,11431,984},
            {6623.8,615.4,429.3},{6805.4,816.7,292.4},{6905.4,986.1,195.3},
            {6961.9,1142.,154.2},{6618.1,872.6,322.9},{6725.8,959.3,210.},
            {6843.7,1111.1,154.9},{6602.1,1447.5,301.3},{6738.1,1420.8,205.2},
            {6867.2,1291.1,154.8},{6665.1,1752.1,487.},{6853.7,1577.5,227.6},{7027.8,1365.8,153.8}};
        double d=1000.*1000.;
        for(const auto& foot:drops)d=FMath::Min(d,FVector::DistSquared(s.Eye,foot));
        s.Cascade=Blend(495.,133.,FMath::Sqrt(d))/FMath::Sqrt(1.+d/(54.*54.));
    }
};
void AExplorer::StartPassages(){
    if(FlightSound||IsRunningDedicatedServer()||FParse::Param(FCommandLine::Get(),TEXT("NoSound"))
       ||FParse::Param(FCommandLine::Get(),TEXT("NoFlightAudio")))return;
    using namespace Passage;
    auto track=MakeShared<FFlightAudio>();
    auto mix=MakeShared<FPassageDSP,ESPMode::ThreadSafe>();
    if(!mix->AmbientReady&&!mix->Bank.Load()){
        UE_LOG(LogTemp,Error,TEXT("PASSAGE_MISSING Survey/FlightAudio/Passages.lqa"));
        return;
    }
    mix->AmbientReady=true;
    if(Cape::LQ::Active()||JadeField::Active()){
        if(mix->Score.Ready||mix->Score.Load()){
            UE_LOG(LogTemp,Display,TEXT("LONGQI_SCORE_READY clips=3 bytes=%d"),mix->Score.Bytes.Num());
#if !UE_BUILD_SHIPPING
            if(FParse::Param(FCommandLine::Get(),TEXT("ScoreCheck")))AuditScore(mix->Score);
#endif
        }else UE_LOG(LogTemp,Warning,TEXT("LONGQI_SCORE_MISSING LongqiScore.lqx"));
    }
    track->Run.Trace=FParse::Param(FCommandLine::Get(),TEXT("FlightAudioLog"));
    if(FParse::Param(FCommandLine::Get(),TEXT("FlightAudioRecord"))){
        int maxSeconds=150;
#if WITH_EDITOR
        if(FParse::Param(FCommandLine::Get(),TEXT("XRFilm")))maxSeconds=260;
#endif
        mix->Capture.SetNumUninitialized(Hz*2*maxSeconds);
    }
#if WITH_EDITOR
    // Advance the real game mixer in simulation time when the editor is
    // exporting non-realtime video. There is no physical audio device clock.
    if(mix->Capture.Num()&&FParse::Param(FCommandLine::Get(),TEXT("XRFilm"))&&
       FParse::Param(FCommandLine::Get(),TEXT("XRCheck"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))){
       track->Mixer=mix;track->PrintPreview=true;FlightSound=track;
       UE_LOG(LogTemp,Display,TEXT("PASSAGE_OFFLINE hz=%d channels=2"),Hz);
       return;
    }
#endif
    auto* out=NewObject<UAudioComponent>(this);
    out->SetupAttachment(RootComponent);
    out->SetAutoActivate(false);
    out->bAutoDestroy=false;
    out->bAllowSpatialization=false;
    out->bStopWhenOwnerDestroyed=true;
    out->bIsUISound=false;
    auto* source=NewObject<UFlightBed>(out);
    source->Mixer=mix;
    source->SetSampleRate(Hz);
    source->NumChannels=2;
    source->Duration=INDEFINITELY_LOOPING_DURATION;
    source->bLooping=false;
    source->bCanProcessAsync=true;
    source->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    out->SetSound(source);
    out->RegisterComponent();
    track->Mixer=mix;track->Output=out;FlightSound=track;
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
    if(mix->Capture.Num()&&FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"))){
        if(auto* device=GetWorld()->GetAudioDeviceRaw())device->StartRecording(nullptr,15.f);
    }
#endif
    out->Play();
    UE_LOG(LogTemp,Display,TEXT("PASSAGE_READY bytes=%d clips=%d hz=%d channels=2 map=%s"),mix->Bank.Bytes.Num(),Count,Hz,*GetWorld()->GetMapName());
}
void AExplorer::HearPassages(const FVector& eye,double surface,bool submerged,double nearest,int route,float trees,float cover){
    if(!FlightSound||!Spirit||!GetWorld())return;
    const double dt=GetWorld()->GetDeltaSeconds();
    if(dt<=0.)return;
    auto& player=*FlightSound;
    auto& data=player.Field;
    const auto& d=*Spirit;
    data.Eye=eye;data.Water=surface;data.Wet=submerged;
    const bool riding=Riding||route!=0;
    data.Body=riding?d.Head:eye;
    data.Speed=riding?d.Speed:Velocity.Size();
    data.Fall=riding?d.VelocityZ:Velocity.Z;
    data.YawRate=riding?d.TurnRate:0.;
    // Surface swimming follows the waves. Never arm a dive solely on
    // the relative eye velocity as the next crest passes under the rider.
    using Mode=Eastern::ETravel;
    data.Entering=!riding||d.Glide<0||d.Mode==Mode::Dive||(d.Mode==Mode::Air&&d.Tilt< -14.);
    data.Leaving=!riding||d.Glide>0||d.Mode==Mode::Air||d.Mode==Mode::Swim||(d.Mode==Mode::Dive&&d.Tilt>8.);
    player.Terrain(dt,route,trees,cover,nearest);
    const float master=FMath::Clamp(Passage::Level.GetValueOnGameThread(),0.f,1.5f);
    player.Run.Move(data,dt,master);
    if(player.Mixer->Score.Ready){
        // Sea level is the zero datum. A positive pool, a graded stream
        // or a cave reservoir can be deep but can never be open ocean.
        const double sheet=data.Body.Z<4300.?Cape::LQ::Datum(data.Body):0.;
        const bool ocean=data.Body.Z<0.&&FMath::Abs(sheet)<.01&&Cape::LQ::LocalBed(data.Body)<-2.&&
            (route==1?data.Body.X>1120.:route==2?JadeField::Site(data.Body.X,data.Body.Y).Brook==0:
             Cape::LQ::Water(data.Body.X,data.Body.Y)<.01f);
        player.Map.Move(player.Run.Control,dt,data.Altitude,sheet,ocean,
            FMath::Clamp(Passage::MusicLevel.GetValueOnGameThread(),0.f,2.f),player.Run.Trace,route==2);
    }
    const float brushes=master*FMath::Clamp(Passage::BrushTrim.GetValueOnGameThread(),0.f,1.5f);
    player.Contact.Probe(d,eye,Lens->GetRightVector(),dt,riding&&brushes>0.f,player.Run.Trace,
                         player.Run.Clock,player.Run.Control,brushes*(submerged?.28f:1.f));
    player.Mixer->Publish(player.Run.Control);
#if WITH_EDITOR
    if(player.PrintPreview){
       player.PrintPhase+=dt*Passage::Hz;
       float bus[2048];
       while(player.PrintPhase>=.5){
          const int take=FMath::Min(1024,FMath::RoundToInt(player.PrintPhase));
          player.Mixer->Render(bus,take);player.PrintPhase-=take;
       }
    }
#endif
    if(player.Run.Trace){
        const double now=FPlatformTime::Seconds();
        if(player.Run.LastWall>0.&&FMath::Abs(eye.Z-surface)<7.&&FMath::Abs(player.Run.DepthRate)>1.)
            UE_LOG(LogTemp,Display,TEXT("PASSAGE_FRAME t=%.3f elapsed_ms=%.3f z=%.3f vz=%.2f wet=%d"),player.Run.Clock,(now-player.Run.LastWall)*1000.,eye.Z-surface,d.VelocityZ,int(submerged));
        player.Run.LastWall=now;
    }
    if(player.Run.Trace&&player.Run.Clock>=player.NextDebug){
        player.NextDebug=player.Run.Clock+2.;
        UE_LOG(LogTemp,Display,TEXT("PASSAGE_RENDER t=%.2f blocks=%d peak=%.6f frames=%d"),player.Run.Clock,player.Mixer->Blocks.Load(),player.Mixer->Peak.Load()*.000001,player.Mixer->Captured.Load()/2);
    }
}
void AExplorer::StopPassages(){
    if(!FlightSound)return;
    auto& track=*FlightSound;
    if(track.Output.IsValid())track.Output->Stop();
    const auto& mix=*track.Mixer;
    const int n=mix.Captured.Load();
    if(n>0){
        const FString path=FPaths::ProjectSavedDir()/TEXT("FlightAudio");
        IFileManager::Get().MakeDirectory(*path,true);
        const FString name=FString::Printf(TEXT("%s-%s.pcm"),*GetWorld()->GetMapName(),*FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S-%s")));
#if PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"))){
            if(auto* device=GetWorld()->GetAudioDeviceRaw()){
                float channels=0,rate=0;
                const auto& buffer=device->StopRecording(nullptr,channels,rate);
                if(buffer.Num()&&channels>0.f&&rate>0.f){
                    auto tap=TArrayView<const uint8>(reinterpret_cast<const uint8*>(buffer.GetData()),buffer.Num()*int32(sizeof(float)));
                    if(FFileHelper::SaveArrayToFile(tap,*(path/(name+TEXT(".mix")))))
                        UE_LOG(LogTemp,Display,TEXT("PASSAGE_MASTER channels=%.0f hz=%.0f frames=%d"),channels,rate,int32(buffer.Num()/channels));
                }
            }
        }
#endif
        const TArrayView<const uint8> span(reinterpret_cast<const uint8*>(mix.Capture.GetData()),n*2);
        if(FFileHelper::SaveArrayToFile(span,*(path/name)))
            UE_LOG(LogTemp,Display,TEXT("PASSAGE_FILE name=%s frames=%d"),*name,n/2);
    }
    UE_LOG(LogTemp,Display,TEXT("PASSAGE_STOP blocks=%d peak=%.6f"),mix.Blocks.Load(),mix.Peak.Load()*.000001);
    FlightSound.Reset();
}
