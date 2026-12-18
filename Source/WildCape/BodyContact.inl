// Included in namespace Passage. The game thread traces the animated
// spine. Only three small envelopes and their pan reach the sound thread.
enum ETouch { Leaves=0, Stone, Frost, Surfaces };
struct FTouchField {
    static constexpr int Sites=38;
    static constexpr int Points=Sites+4;
    FVector Previous[Points]{};
    float Radius[Points]{};
    float PowerAt[Surfaces]{},Pan[Surfaces]{},Slip[Surfaces]{};
    double Elapsed=0.,LastTrace=-1.;
    bool Valid=false;
    FTouchField(){
        for(int i=0;i<Sites;++i)Radius[i]=float(Eastern::FCloudDragon::SectionRadius(2.*i));
    }
    void Probe(const Eastern::FCloudDragon& d,const FVector& ear,const FVector& right,double dt,
               bool enable,bool trace,double time,FControl& control,float master){
        using namespace Cape::LQ;
        Elapsed+=dt;
        if(!enable||d.Head.Z>4310.||d.Head.Z< -76.||d.Joints.Num()<=d.Links||(!Active()&&!d.Portable)){
            Valid=false;Elapsed=0.;
            for(int i=0;i<Surfaces;i++)control.Touch[i]=0.f;
            return;
        }
        // Travel, not a fixed number of frames, sets the sampling density.
        if(Valid&&(d.Portable?Elapsed<.055:(Elapsed<.029&&Elapsed*d.Speed<1.35)))return;
        const double span=FMath::Max(Elapsed,.0001);
        Elapsed=0.;
        const double maxStep=FMath::Max(22.,(d.Speed+50.)*span*2.7);
        if(d.Clock<span*.75||FVector::DistSquared(d.Head,Previous[0])>maxStep*maxStep)Valid=false;
        for(int i=0;i<Surfaces;i++)PowerAt[i]=Pan[i]=Slip[i]=0.f;
        for(int k=0;k<Points;++k){
            const bool paw=k>=Sites;
            if(d.Portable&&!paw&&k%3!=0&&k!=Sites-1)continue;
            const FVector pos=paw?d.Feet[k-Sites].Wrist:d.Head+d.Joints[k*16].P;
            const FVector start=Previous[k];
            Previous[k]=pos;
            if(!Valid||pos.ContainsNaN()||pos.IsNearlyZero())continue;
            const FVector motion=pos-start;
            const double length=motion.Size(),speed=length/span;
            if(speed<1.8||length>maxStep)continue;
            const double rad=paw?.71:Radius[k]*d.BodyScale+(k<2?.50:.24);
            const double proximity=1./FMath::Sqrt(1.+FVector::DistSquared(pos,ear)/1640.);
            const double moving=Blend(1.8,11.,speed)*(.40+.60*Blend(5.,95.,speed));
            const auto note=[&](int id,double pressure,const FVector& point){
                const double gain=pressure*proximity*moving;
                if(gain<=PowerAt[id])return;
                PowerAt[id]=float(gain);
                const FVector delta=point-ear;
                Pan[id]=FMath::Clamp(float((delta|right)/FMath::Max(9.,delta.Size())),-.84f,.84f);
                Slip[id]=float(Blend(2.,99.,speed));
            };
            if(d.Portable){
                const auto local=JadeField::Site(pos.X,pos.Y);
                const double clearance=pos.Z-local.Floor;
                if(clearance< -2.||clearance>25.)continue;
                if(local.Snow>119&&clearance<rad+.71)note(Frost,Blend(rad+.71,rad*.4,clearance),pos);
                else if(clearance<rad+.59){
                    const double slope=FMath::Abs(JadeField::Bed(pos.X+2.,pos.Y)-local.Floor)+
                                       FMath::Abs(JadeField::Bed(pos.X,pos.Y+2.)-local.Floor);
                    note(Stone,Blend(rad+.59,.25*rad,clearance)*Blend(1.1,3.1,slope),pos);
                }else if(local.Floor>local.Pool+4.2&&local.Tree>96&&local.Snow<90&&local.Blossom<24)
                    note(Leaves,Blend(19.,5.,clearance)*Blend(96.,224.,local.Tree)*.52,pos);
                continue;
            }
            // Sweep over missed intervals during a fast pass. All queries
            // read existing local tiles, never physics traces or disk data.
            const int steps=FMath::Clamp(FMath::CeilToInt(length/1.42),1,4);
            for(int j=1;j<=steps;j++){
                const FVector p=start+motion*(double(j)/steps);
                if(p.Z>4260.||p.X< -32000.||p.X>=32000.||p.Y< -24000.||p.Y>=24000.)continue;
                if(p.Z<2820.&&p.Z>-.5&&!d.Trunks.IsEmpty()){
                    const int x0=FMath::FloorToInt(p.X/16.),y0=FMath::FloorToInt(p.Y/16.);
                    for(int x=x0-1;x<=x0+1;x++)for(int y=y0-1;y<=y0+1;y++){
                        const int ax=FMath::FloorToInt(x/40.),ay=FMath::FloorToInt(y/40.);
                        const auto* cell=d.Trunks.Find(FIntPoint(ax,ay));
                        if(!cell)continue;
                        for(auto t=cell->CreateConstKeyIterator(x-40*ax+40*(y-40*ay));t;++t){
                            const auto& tree=t.Value();
                            const FVector base(tree.Foot);
                            const double z=p.Z-base.Z;
                            if(z< -rad||z>tree.Height+rad||tree.Height<=0.)continue;
                            const double f=z/tree.Height;
                            const double trunk=tree.Radius*(1.-.65*FMath::Clamp(f,0.,1.));
                            const double crown=FMath::Min(13.,.155*tree.Height)*
                                FMath::Sqrt(FMath::Max(0.,1.-FMath::Square((f-.70)/.323)));
                            const double gap=(p-base).Size2D()-FMath::Max(trunk,crown);
                            note(Leaves,Blend(rad+.31,-.45,gap),FVector(base.X,base.Y,p.Z));
                        }
                    }
                }
                // Test the real top AND underside of hanging solids. Keep
                // separated rock/ice layers distinct even in the same cell.
                const double reach=rad+.48;
                double CentreFloor=0.;
                for(int a=0;a<5;a++){
                    const double dx=a==1?reach:a==2?-reach:0.;
                    const double dy=a==3?reach:a==4?-reach:0.;
                    const double x=p.X+dx,y=p.Y+dy;
                    if(x< -32000.||x>=32000.||y< -24000.||y>=24000.)continue;
                    if(!Hollows::Index.IsEmpty()){
                        const auto& tiles=Hollows::Index[int((x+32000.)*.001)+64*int((y+24000.)*.001)];
                        for(int tile:tiles){
                            const auto& q=Hollows::Shapes[tile];
                            const int ix=FMath::FloorToInt((x-q.x)*q.inv+.5),iy=FMath::FloorToInt((y-q.y)*q.inv+.5);
                            if(ix<0||iy<0||ix>=q.w||iy>=q.h)continue;
                            const auto* b=q.surface.GetData()+2*(ix+iy*q.w);
                            if(b[1]<b[0])continue;
                            const double gap=FMath::Max(b[0]*.125-p.Z,p.Z-b[1]*.125);
                            const int id=q.Skin==Hollows::ESkin::Ice?Frost:q.Skin==Hollows::ESkin::Bark?Leaves:Stone;
                            note(id,Blend(reach+.36,rad*.21,gap)*(a?.76:1.),FVector(x,y,p.Z));
                        }
                    }
                    if(a&&p.Z-CentreFloor>14.)continue;
                    const double floor=Bed(x,y);
                    if(!a)CentreFloor=floor;
                    const double gap=p.Z-floor;
                    if(gap>reach+.63||gap< -3.4)continue;
                    const bool frozen=Icefield::Has(x,y)&&Habitat(x,y).Z>.33;
                    // On a soft valley floor the belly has no mineral rasp.
                    // Only ice, steep relief and exposed solid faces qualify.
                    const double slope=FMath::Abs(floor-CentreFloor)/reach;
                    if(!frozen&&(a==0||slope<.54))continue;
                    note(frozen?Frost:Stone,Blend(reach+.63,rad*.47,gap)*
                         (frozen?1.:Blend(.54,1.18,slope)),FVector(x,y,floor));
                }
            }
        }
        Valid=true;
        for(int i=0;i<Surfaces;i++){
            control.Touch[i]=PowerAt[i]*master;
            control.Pan[i]=Pan[i];
            control.Slip[i]=Slip[i];
        }
        if(trace&&time>=LastTrace&&(PowerAt[0]+PowerAt[1]+PowerAt[2])>.005f){
            LastTrace=time+.12;
            UE_LOG(LogTemp,Display,TEXT("BODY_BRUSH t=%.3f tree=%.4f rock=%.4f ice=%.4f"),time,PowerAt[0],PowerAt[1],PowerAt[2]);
        }
    }
};

// Aperiodic stick/slip excitation. Leaves break into short, soft rustles,
// grit excites two low modes and hard ice carries a thin inharmonic tail.
struct FBrushVoice {
    float LevelNow=0.f,PanNow=0.f,Rate=0.f,Lo=0.f,Mid=0.f,Hi=0.f,Grain=0.f;
    float X[2]{},Y[2]{};
    uint32 State=0;
    float Random(){
        State=State*1664525u+1013904223u;
        return float(State>>8)*1.1920928955e-7f-1.f;
    }
    void Render(int id,const FControl& in,float* out,int frames){
        const float gain=in.Touch[id];
        if(gain<.00001f&&LevelNow<.00001f)return;
        if(!State)State=0x94178431u+uint32(id)*0x5fea9u;
        const bool leaf=id==Leaves,ice=id==Frost;
        const float decay=leaf?.971f:ice?.99916f:.9952f;
        const float pulseDecay=leaf?.9988f:ice?.9976f:.9945f;
        const float attack=gain>LevelNow?.00132f:ice?.000165f:.00027f;
        const float pitch=1.f+.18f*Rate;
        float c[2],s[2];
        for(int j=0;j<2;j++){
            const float hz=leaf?(j?1170.f:388.f):ice?(j?1862.f:794.f):(j?486.f:178.f);
            const float a=2.f*UE_PI*hz*pitch/Hz;
            c[j]=decay*FMath::Cos(a);s[j]=decay*FMath::Sin(a);
        }
        for(int i=0;i<frames;i++){
            LevelNow+=attack*(gain-LevelNow);
            if(gain>.00001f){
                PanNow+=.00091f*(in.Pan[id]-PanNow);
                Rate+=.00056f*(in.Slip[id]-Rate);
            }
            const float hiss=Random();
            const float impulse=Random()>(leaf?.9983f:ice?.9977f:.9949f)-.006f*Rate?hiss:0.f;
            Grain=FMath::Max(Grain*pulseDecay,FMath::Abs(impulse));
            Lo+=.023f*(hiss-Lo);Mid+=.111f*(hiss-Mid);Hi+=.328f*(hiss-Hi);
            const float force=impulse*(.52f+.45f*Rate);
            float body=0.f;
            for(int j=0;j<2;j++){
                const float x=c[j]*X[j]-s[j]*Y[j]+force;
                Y[j]=s[j]*X[j]+c[j]*Y[j];
                X[j]=x;body+=Y[j]*(j?.55f:1.f);
            }
            const float comb=leaf?.034f*(Hi-Mid)+.049f*(Mid-Lo):
                             ice?.036f*(Mid-Lo)+.011f*(Hi-Mid):.104f*Lo+.018f*(Mid-Lo);
            const float value=comb*(.14f+.94f*Grain)+body*(leaf?.033f:ice?.012f:.031f);
            const float sample=FMath::Clamp(value,-.12f,.12f)*LevelNow;
            out[i*2]+=sample*(1.f-.46f*PanNow);
            out[i*2+1]+=sample*(1.f+.46f*PanNow);
        }
    }
};
