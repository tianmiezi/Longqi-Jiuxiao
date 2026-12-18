// Included in namespace Passage. The conductor reads the dragon's head,
// not the shoulder boom. A wave or a change of camera cannot change cues.
static TAutoConsoleVariable<float> MusicLevel(TEXT("Longqi.Music"),1.f,
    TEXT("Music volume only. 0 mutes, 1 is the normal mix, maximum 2."));
enum EScoreZone : int { HillsCue=0, OceanCue=1, SummitCue=2, CueCount=3 };
struct FScoreConductor {
    int Zone=-1,Waiting=-1;
    bool Armed23=false;
    double Confirm=0.,Residence=0.;
    void Move(FControl& control,double dt,double z,double surface,bool isSea,float level,bool trace,bool ride=false){
        const double depth=surface-z;
        const bool sea=isSea&&depth>=(Zone==OceanCue?3.:8.);
        const bool fresh=isSea==false&&surface>.01&&z<surface+18.;
        const bool sky=!fresh&&z>=(ride?(Zone==SummitCue?2720.:Cape::RideCloudBase-105.):(Zone==SummitCue?2500.:3100.));
        const int wanted=sea?OceanCue:sky?SummitCue:HillsCue;
        dt=FMath::Clamp(dt,0.,.1);
        Residence+=dt;
        if(Waiting!=wanted){Waiting=wanted;Confirm=0.;}
        Confirm+=dt;
        const double dwell=wanted==SummitCue?(ride?.105:2.8):wanted==OceanCue?2.0:Zone==OceanCue?1.55:2.25;
        if(Zone<0||(wanted!=Zone&&Confirm>=dwell&&Residence>=(ride&&wanted==SummitCue?.58:9.))){
            if(trace)UE_LOG(LogTemp,Display,TEXT("LONGQI_CUE previous=%d next=%d z=%.2f sea=%d depth=%.2f confirmed=%.2f age=%.2f"),
                Zone,wanted,z,int(isSea),depth,Confirm,Residence);
            Residence=Zone<0?9.:0.;Zone=wanted;Confirm=0.;
        }
        control.Cue=Zone;
        control.Airshow23=ride;
        // Arm once per passage. Re-entering at the same cloud edge does
        // not restart Yunmen. Select the recorded swell without repitching.
        if(ride&&z<Cape::RideCloudBase+580.)Armed23=true;
        if(ride&&Armed23&&Zone==SummitCue&&z>=Cape::RideCloudTop-420.){
            ++control.Crest23;Armed23=false;
            if(trace)UE_LOG(LogTemp,Display,TEXT("XR_DOWNBEAT23 z=%.2f cue_age=%.3f phrase=36.62"),z,Residence);
        }
        // Keep the silent exosphere. Freeze the transport once inaudible.
        control.Music=level*(ride?float((1.-Blend(23500.,94600.,z))*(1.+.19*Blend(3100.,7350.,z))):float(1.-Blend(21500.,83000.,z)));
    }
};
// Packet seeds allow arbitrary loop/coda seeks. The mixer owns four fixed
// caches, one per cue and a separate cursor for a simultaneous coda.
constexpr int MusicPacketFrames=512;
constexpr int MusicPacketBytes=8+MusicPacketFrames;
struct FPacketCache {
    int Page=-1;
    int16 Pair[MusicPacketFrames*2];
    const int16* At(const uint8* bytes,int frame){
        const int slot=frame/MusicPacketFrames;
        if(Page!=slot){
            static constexpr int steps[89]={
                7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,
                107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,
                796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,
                4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,
                20350,22385,24623,27086,29794,32767};
            static constexpr int adjust[8]={-1,-1,-1,-1,2,4,6,8};
            const uint8* src=bytes+slot*MusicPacketBytes;
            for(int c=0;c<2;++c){
                const uint8* seed=src+c*4;
                int p=int16(uint16(seed[0])|(uint16(seed[1])<<8)),index=FMath::Min(int(seed[2]),88);
                const uint8* codes=src+8+c*(MusicPacketFrames/2);
                for(int i=0;i<MusicPacketFrames;i++){
                    const int code=(codes[i>>1]>>((i&1)?0:4))&15;
                    const int step=steps[index];
                    int delta=(step>>3)+((code&4)?step:0)+((code&2)?step>>1:0)+((code&1)?step>>2:0);
                    p=FMath::Clamp(p+((code&8)?-delta:delta),-32768,32767);
                    index=FMath::Clamp(index+adjust[code&7],0,88);
                    Pair[i*2+c]=int16(p);
                }
            }
            Page=slot;
        }
        return Pair+2*(frame%MusicPacketFrames);
    }
};
struct FScoreClip {
    const uint8* Samples=nullptr;
    int Frames=0,Start=0,Stop=0;
    float Scale=0.f;
};
struct FScoreBank {
    TArray<uint8> Bytes;
    FScoreClip Cues[CueCount];
    bool Ready=false;
    bool Load(){
        const FString path=FPaths::ProjectContentDir()/TEXT("Survey/FlightAudio/LongqiScore.lqx");
        if(!FFileHelper::LoadFileToArray(Bytes,*path)||Bytes.Num()<80)return false;
        FMemoryReader r(Bytes,true);
        uint32 magic=0,version=0,rate=0,count=0,crc=0;
        r<<magic<<version<<rate<<count<<crc;
        if(magic!=0x3158514c||version!=1||rate!=Hz||count!=CueCount||
           FCrc::MemCrc32(Bytes.GetData()+20,Bytes.Num()-20)!=crc)return false;
        constexpr float target[CueCount]={-39.3f,-40.1f,-40.9f};
        for(int i=0;i<CueCount;i++){
            if(r.TotalSize()-r.Tell()<20)return false;
            uint32 id=0,n=0,a=0,b=0;float lu=0.f;
            r<<id<<n<<a<<b<<lu;
            const int64 packed=((int64(n)+MusicPacketFrames-1)/MusicPacketFrames)*MusicPacketBytes;
            if(r.IsError()||id!=uint32(i)||n<Hz||n>Hz*390||a>=b||b>n||b-a<Hz||
               !(lu> -38.f&&lu< -10.f)||packed>r.TotalSize()-r.Tell())return false;
            if(i!=SummitCue&&(a!=0||b!=n))return false;
            if(i==SummitCue&&(a!=2330400||b!=6284256||n-b<Hz*5))return false;
            Cues[i]={Bytes.GetData()+r.Tell(),int(n),int(a),int(b),
                     FMath::Pow(10.f,(target[i]-lu)/20.f)/32768.f};
            r.Seek(r.Tell()+packed);
        }
        Ready=!r.IsError()&&r.AtEnd();
        return Ready;
    }
};
// Playback owns all cursors on the mixer thread. Handoffs have no disk
// reads, UObject calls, allocations or transport resets at the waterline.
struct FScorePlayer {
    FPacketCache Packets[CueCount+1];
    int ActiveCue=-1,At[CueCount]{},Fade=0,Duration=1;
    float From[CueCount]{},Amp[CueCount]{},Volume=0.f;
    int Outro=-1;
    float Tail=0.f;
    int64 Away=0;
    FPacketCache Bridge23;
    int Seen23=0,Previous23=0,Remaining23=0;
    static constexpr int LinkLength23=Hz*19/10;
    void Change(int next,const FScoreBank& bank){
        const bool first=ActiveCue<0;
        const auto& sky=bank.Cues[SummitCue];
        for(int i=0;i<CueCount;i++)From[i]=Amp[i];
        // On a long flight use Yunmen's recorded coda. Cross into it
        // from the active bar, never jump directly between two samples.
        if(ActiveCue==SummitCue&&At[SummitCue]>=sky.Start){
            Outro=sky.Stop;Tail=0.f;
        }
        if(next==SummitCue&&Away>int64(90)*Hz&&Amp[SummitCue]<.0001f)At[SummitCue]=0;
        if(next==SummitCue)Away=0;
        const bool high=next==SummitCue||ActiveCue==SummitCue;
        Duration=FMath::RoundToInt((first?3.4:high?7.8:5.6)*Hz);
        Fade=0;ActiveCue=next;
    }
    static void Add(FPacketCache& cache,const FScoreClip& track,int& cursor,float* out,int size,float start,float end,bool loop){
        if(start<=0.f&&end<=0.f)return;
        const int limit=loop?track.Stop:track.Frames;
        float volume=start*track.Scale;
        const float step=(end-start)*track.Scale/float(size);
        int offset=0;
        while(offset<size){
            if(cursor>=limit){
                if(!loop)break;
                cursor=track.Start;
            }
            const int n=FMath::Min3(size-offset,limit-cursor,MusicPacketFrames-cursor%MusicPacketFrames);
            const int16* src=cache.At(track.Samples,cursor);
            float* dst=out+2*offset;
            for(int i=0;i<n;i++){
                dst[2*i]+=src[2*i]*volume;
                dst[2*i+1]+=src[2*i+1]*volume;
                volume+=step;
            }
            offset+=n;cursor+=n;
            if(loop&&cursor==limit)cursor=track.Start;
        }
    }
    void Render(const FScoreBank& bank,const FControl& control,float* out,int frames){
        if(!bank.Ready||control.Cue<0||control.Cue>=CueCount||frames<=0)return;
        if(control.Cue!=ActiveCue){
            Change(control.Cue,bank);
            if(control.Airshow23&&ActiveCue==SummitCue&&Amp[SummitCue]<.0001f){
                At[SummitCue]=Hz*16;
                Duration=Hz*14/5;
            }
        }
        if(control.Airshow23&&Seen23!=control.Crest23){
            Seen23=control.Crest23;
            if(ActiveCue==SummitCue&&FMath::Abs(At[SummitCue]-Hz*3662/100)>Hz*3/4){
                Previous23=At[SummitCue];At[SummitCue]=Hz*3662/100;
                Remaining23=LinkLength23;
            }
        }
        if(control.Music<=.00001f&&Volume<.00001f){Volume=0.f;return;}
        const float volume=FMath::Lerp(Volume,control.Music,1.f-FMath::Exp(-float(frames)/(Hz*.31f)));
        if(ActiveCue!=SummitCue)Away+=frames;
        Fade=FMath::Min(Fade+frames,Duration);
        const float progress=float(Blend(0.,double(Duration),double(Fade)));
        for(int i=0;i<CueCount;i++){
            // Interpolate power. Preserve the last audible sample offset
            // during a visit to another biome, including a reversed fade.
            const float gain=FMath::Sqrt(FMath::Lerp(From[i]*From[i],float(i==ActiveCue),progress));
            if(i==SummitCue&&Remaining23>0){
                const float a=float(Remaining23)/LinkLength23;
                Remaining23=FMath::Max(0,Remaining23-frames);
                const float b=float(Remaining23)/LinkLength23;
                Add(Bridge23,bank.Cues[i],Previous23,out,frames,Amp[i]*Volume*FMath::Sqrt(a),gain*volume*FMath::Sqrt(b),true);
                Add(Packets[i],bank.Cues[i],At[i],out,frames,Amp[i]*Volume*FMath::Sqrt(1.f-a),gain*volume*FMath::Sqrt(1.f-b),true);
            }else Add(Packets[i],bank.Cues[i],At[i],out,frames,Amp[i]*Volume,gain*volume,true);
            Amp[i]=gain;
        }
        if(Outro>=0){
            const auto& track=bank.Cues[SummitCue];
            const double time=double(Outro-track.Stop+frames)/Hz;
            const float level=ActiveCue==SummitCue?FMath::Max(0.f,Tail-float(frames)/Hz):
                float(.39*Blend(0.,2.95,time)*(1.-.62*Blend(3.,9.,time))*(1.-Blend(9.,26.,time)));
            Add(Packets[CueCount],track,Outro,out,frames,Tail*Volume,level*volume,false);
            Tail=level;
            if(Outro>=track.Frames||(ActiveCue==SummitCue&&Tail<=0.f)){Outro=-1;Tail=0.f;}
        }
        Volume=volume;
    }
};
#if !UE_BUILD_SHIPPING
// Run only with -ScoreCheck. Uses the real 48 kHz playback code and bank,
// including both sides of a seam, with no change to the live transport.
static void AuditScore(const FScoreBank& bank){
    FControl ctl;
    FScoreConductor map;
    FScorePlayer p;
    int bad=0;
    float out[1920]{};
    auto advance=[&](double altitude,double sheet,bool sea,int ticks,int expect){
        for(int t=0;t<ticks;t++){
            map.Move(ctl,.02,altitude,sheet,sea,1.f,false);
            FMemory::Memzero(out,sizeof(out));
            p.Render(bank,ctl,out,960);
        }
        if(ctl.Cue!=expect)bad++;
        UE_LOG(LogTemp,Display,TEXT("SCORE_PATH z=%.1f water=%.1f ticks=%d zone=%d expected=%d levels=%.3f,%.3f,%.3f gain=%.4f"),
           altitude,sheet,ticks,ctl.Cue,expect,p.Amp[0],p.Amp[1],p.Amp[2],p.Volume);
    };
    advance(115.,148.,false,195,HillsCue); // lake
    advance(0.,0.,true,100,HillsCue);
    advance(-15.,0.,true,55,HillsCue);
    advance(-3.,0.,true,75,HillsCue);
    advance(-11.,0.,true,476,OceanCue);
    advance(-5.,0.,true,141,OceanCue);
    const int landCursor=p.At[HillsCue];
    advance(-1.,0.,true,60,OceanCue);
    advance(.6,0.,true,342,HillsCue);
    if(landCursor<=0||p.At[HillsCue]<=landCursor)bad++;
    advance(3220.,0.,false,100,HillsCue);
    advance(2880.,0.,false,120,HillsCue);
    advance(3500.,0.,false,560,SummitCue);
    advance(2700.,0.,false,174,SummitCue);
    advance(91000.,0.,false,285,SummitCue);
    if(p.Volume>.0001f)bad++;
    advance(4100.,0.,false,240,SummitCue);
    p.At[SummitCue]=bank.Cues[SummitCue].Start+12000;
    advance(2380.,0.,false,213,HillsCue);
    if(p.Outro<0||p.Tail<=0.f)bad++;
    for(int i=0;i<CueCount;i++){
        const auto& clip=bank.Cues[i];
        int n=clip.Stop-161;
        FMemory::Memzero(out,sizeof(out));
        FPacketCache probe,reference;
        FScorePlayer::Add(probe,clip,n,out,960,1.f,1.f,true);
        if(n!=clip.Start+799)bad++;
        for(int k=0;k<960;k++){
            const int source=k<161?clip.Stop-161+k:clip.Start+k-161;
            for(int c=0;c<2;c++)if(FMath::Abs(out[2*k+c]-reference.At(clip.Samples,source)[c]*clip.Scale)>1.e-7f)bad++;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("SCORE_CHECK seams=3 failed=%d"),bad);
}
#endif
