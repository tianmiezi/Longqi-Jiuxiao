// Airless site in the existing XR world. Keep physics on the desktop
// samples even when a distant page is drawn at a lower resolution.
#include "JadeScenery.h"
#include "FlightMesh.h"
#include "GameFramework/Actor.h"
#include "Async/ParallelFor.h"
#include "Misc/FileHelper.h"

namespace Mare33 {
static const FVector Centre(JadeField::LunarX,JadeField::LunarY,0.);
static const FVector Bearing=FRotator(12.45,8.6,0.).Vector();
static const FVector Source=FRotator(27.,-115.,0.).Vector();
static FLinearColor Triplet(FVector v){return FLinearColor(float(v.X),float(v.Y),float(v.Z),1.f);}
struct FAlbedo {uint8 Grey,Glass,Ambient,Eject;};
struct FSite {
    TArray<uint8> Bytes;
    const float* Axis=nullptr;
    const float* Z=nullptr;
    const FAlbedo* Pigment=nullptr;
    const uint8* Direct=nullptr;
    int N=0;
    bool Load(const TCHAR* name,int size){
        const FString path=FPaths::ProjectContentDir()/TEXT("XRAtlas")/name;
        if(!FFileHelper::LoadFileToArray(Bytes,*path)||Bytes.Num()!=16+size*4+size*size*9)return false;
        int32 header[4];FMemory::Memcpy(header,Bytes.GetData(),16);
        if(FMemory::Memcmp(header,"MT33",4)||header[1]!=1||header[2]!=size)return false;
        N=size;Axis=reinterpret_cast<const float*>(Bytes.GetData()+16);
        Z=Axis+size;Pigment=reinterpret_cast<const FAlbedo*>(Z+size*size);
        Direct=reinterpret_cast<const uint8*>(Pigment+size*size);
        for(int i=0;i<size;i++)if(!FMath::IsFinite(Axis[i])||(i&&Axis[i]<=Axis[i-1]))return false;
        for(int i=0;i<size*size;i++)if(!FMath::IsFinite(Z[i])||FMath::Abs(Z[i])>50000.f)return false;
        return true;
    }
    float Height(double x,double y)const{
        const int half=(N-1)/2;
        const double step=N==2049?.25:.015625;
        const double a=FMath::Clamp(x*step+half,.0,double(N-1));
        const double b=FMath::Clamp(y*step+half,.0,double(N-1));
        const int i=FMath::Min(int(a),N-2),j=FMath::Min(int(b),N-2);
        const int k=i+j*N;
        const double u=a-i,v=b-j;
        // Split the quad on exactly the same diagonal as the index buffer.
        return float((1.-FMath::Max(u,v))*Z[k]+FMath::Min(u,v)*Z[k+1+N]+
                     (u>v?(u-v)*Z[k+1]:(v-u)*Z[k+N]));
    }
    FVector Normal(int x,int y,int stride)const{
        const int l=FMath::Max(x-stride,0),r=FMath::Min(x+stride,N-1);
        const int u=FMath::Max(y-stride,0),d=FMath::Min(y+stride,N-1);
        return FVector((Z[l+y*N]-Z[r+y*N])/(Axis[r]-Axis[l]),
                       (Z[x+u*N]-Z[x+d*N])/(Axis[d]-Axis[u]),1.).GetSafeNormal();
    }
};
struct FAtlas {
    FSite Basin,Mare;
    float Height(double x,double y)const{
        x-=Centre.X;y-=Centre.Y;
        return (FMath::Max(FMath::Abs(x),FMath::Abs(y))<=4096.?Basin:Mare).Height(x,y);
    }
};
static FAtlas* Active=nullptr;
static float Sample(double x,double y){return Active?Active->Height(x,y):0.f;}

struct FChunk {
    TArray<FVector> Vert,Norm;
    TArray<FVector2D> UV;
    TArray<FColor> Colour;
    TArray<FProcMeshTangent> Tan;
    TArray<int32> Ind;
    void V(const FVector& v,const FVector& normal,FColor c,double eject){
        Vert.Add(v*100.);Norm.Add(normal);Colour.Add(c);
        FVector axis=FMath::Abs(normal.Y)<.96?FVector::RightVector:FVector::ForwardVector;
        Tan.Emplace((axis^normal).GetSafeNormal(),false);
        UV.Emplace(0.,eject);
    }
    FFlightSurface Finish()const{
        return UFlightMeshComponent::Prepare(Vert,Ind,Norm,UV,Colour,Tan);
    }
    void Tri(int a,int b,int c){Ind.Add(a);Ind.Add(b);Ind.Add(c);}
    void Ground(const FSite& src,int x0,int y0,int stride){
        // The outer 64 samples are an extrapolation out to 200 km. Even
        // a single coarse triangle there can bridge 100 km across the limb.
        // End the rectangular mesh on its last *uniform* survey sample.
        const bool mare=src.N==2177;
        const int edge=mare?64:0;
        const int x1=FMath::Min(x0+128,src.N-1-edge),y1=FMath::Min(y0+128,src.N-1-edge);
        x0=FMath::Max(x0,edge);y0=FMath::Max(y0,edge);
        const int w=(x1-x0)/stride+1,h=(y1-y0)/stride+1,base=Vert.Num();
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            const int x=x0+i*stride,y=y0+j*stride,k=x+y*src.N;
            FAlbedo t=src.Pigment[k];
            uint8 direct=src.Direct[k];
            FVector point(src.Axis[x],src.Axis[y],src.Z[k]);
            FVector normal=src.Normal(x,y,FMath::Max(1,stride/2));
            // Keep the full 60 km flying area intact. Turn down the last
            // strip under the polar cap, without lighting its buried slope.
            if(mare&&point.SizeSquared2D()>60400.*60400.){
                constexpr double radius=2488200.;
                const double r=point.Size2D(),fade=FMath::SmoothStep(60400.,63900.,r);
                const double sag=FMath::Sqrt(radius*radius-r*r);
                const double sink=FMath::SmoothStep(63800.,66400.,r);
                point.Z=FMath::Lerp(point.Z,sag-radius+1110.,fade)-2400.*sink;
                normal=FMath::Lerp(normal,FVector(point.X,point.Y,sag)/radius,fade).GetSafeNormal();
                t.Grey=uint8(FMath::Lerp(double(t.Grey),99.,fade));
                t.Glass=uint8(double(t.Glass)*(1.-fade));
                t.Eject=uint8(double(t.Eject)*(1.-fade));
                t.Ambient=uint8(FMath::Lerp(double(t.Ambient),239.,fade));
                direct=uint8(FMath::Lerp(double(direct),255.,fade));
            }
            V(point,normal,FColor(t.Grey,t.Glass,t.Ambient,direct),double(t.Eject)/255.);
        }
        for(int j=0;j<h-1;j++)for(int i=0;i<w-1;i++){
            const int a=base+j*w+i;
            Tri(a,a+w,a+w+1);Tri(a,a+w+1,a+1);
        }
        // Use shallow edge skirts for joins between asynchronously
        // published levels. They do not affect collision or motion.
        auto close=[&](int start,int inc,int count){
            const int first=Vert.Num();
            for(int i=0;i<count;i++){
                const int k=start+inc*i;
                const FVector v=Vert[k]*.01;
                const double depth=src.N==2049?4.+stride*4.2:47.+stride*48.;
                const FVector n=Norm[k];const FColor c=Colour[k];const double t=UV[k].Y;
                V(v-FVector(0.,0.,depth),n,c,t);
                if(i){Tri(k-inc,k,first+i);Tri(k-inc,first+i,first+i-1);}
            }
        };
        close(base,1,w);close(base+w-1,w,h);close(base+w*h-1,-1,w);close(base+w*(h-1),-w,h);
    }
    // Split only along a shared latitude, preserving edge normals. The
    // back of the disc is hidden by curvature on a low-altitude visit.
    FFlightSurface NearRim()const{
        constexpr int first=576*25;
        FChunk rim;
        rim.Vert.Append(Vert.GetData(),first+576);
        rim.Norm.Append(Norm.GetData(),first+576);
        rim.Tan.Append(Tan.GetData(),first+576);
        rim.UV.Append(UV.GetData(),first+576);
        rim.Colour.Append(Colour.GetData(),first+576);
        rim.Ind.Append(Ind.GetData(),first*6);
        return rim.Finish();
    }
    bool Crown(){
        constexpr double radius=2488200.;
        constexpr int width=576,rows=104;
        constexpr int total=(rows+1)*width;
        const FString path=FPaths::ProjectContentDir()/TEXT("XRAtlas/Crown33.lqt");
        TArray<uint8> raw;
        if(!FFileHelper::LoadFileToArray(raw,*path)||raw.Num()!=16+total*8||FMemory::Memcmp(raw.GetData(),"MC33",4))return false;
        const int32* h=reinterpret_cast<const int32*>(raw.GetData());
        if(h[1]!=1||h[2]!=width||h[3]!=rows)return false;
        const float* relief=reinterpret_cast<const float*>(raw.GetData()+16);
        const FAlbedo* pigment=reinterpret_cast<const FAlbedo*>(relief+total);
        Vert.SetNumUninitialized(total);Norm.SetNumUninitialized(total);Tan.SetNumUninitialized(total);
        UV.SetNumUninitialized(total);Colour.SetNumUninitialized(total);Ind.SetNumUninitialized(rows*width*6);
        TArray<FVector> azimuth;azimuth.SetNumUninitialized(width);
        for(int i=0;i<width;i++){
            double a=2.*UE_DOUBLE_PI*i/width;
            azimuth[i]=FVector(FMath::Cos(a),FMath::Sin(a),0.);
        }
        for(int j=0;j<=rows;j++){
            const double polar=FMath::Lerp(60300./radius,FMath::DegreesToRadians(99.),FMath::Pow(double(j)/rows,1.54));
            const double s=FMath::Sin(polar),c=FMath::Cos(polar);
            for(int i=0;i<width;i++){
                const int n=j*width+i;
                FVector pos=azimuth[i]*s;pos.Z=c;
                if(!FMath::IsFinite(relief[n]))return false;
                Vert[n]=(pos*(radius+relief[n])-FVector(0.,0.,radius))*100.;
                const auto& tone=pigment[n];
                Colour[n]=FColor(tone.Grey,tone.Glass,tone.Ambient,255);
                UV[n]=FVector2D(0.,double(tone.Eject)/255.);
            }
        }
        for(int j=0;j<=rows;j++)for(int i=0;i<width;i++){
            const int n=j*width+i,next=j*width+(i+1)%width,prev=j*width+(i+width-1)%width;
            const FVector along=Vert[next]-Vert[prev];
            const FVector out=Vert[n+(j<rows?width:0)]-Vert[n-(j?width:0)];
            Norm[n]=(out^along).GetSafeNormal();
            Tan[n]=FProcMeshTangent(along.GetSafeNormal(),false);
            if(j<rows){
                int32* idx=&Ind[n*6];idx[0]=n;idx[1]=next;idx[2]=next+width;
                idx[3]=n;idx[4]=next+width;idx[5]=n+width;
            }
        }
        return true;
    }
};

// One component contains at most sixteen neighbouring tiles, with one
// material and draw call. Subsequent refinement never waits on the loader.
struct FPlan {
    uint64 Levels=0;
    int32 Cost=0;
    int32 Step(int i)const{return 1<<((Levels>>(i*4))&15ull);}
    void Set(int index,int32 tier){
        Levels|=uint64(tier)<<(index*4);
        const int cells=128>>tier;
        Cost+=2*cells*cells+8*cells;
    }
};
struct FGroup {
    int X=0,Y=0;
    bool Outer=false;
    FPlan Live,Next,Baking;
    TWeakObjectPtr<UFlightMeshComponent> Mesh;
    TFuture<FFlightSurface> Worker;
    double Priority=0.;
    bool Inside(int x,int y)const{return Outer?(x<17&&y<17&&(x!=8||y!=8)):(x<16&&y<16);}
    FPlan Choose(const FVector& p,int grade){
        FPlan plan;
        Priority=1.e20;
        const double span=Outer?8192.:512.;
        const double shift=Outer?8.:7.5;
        const double trim=grade>=2?.73:grade==1?.87:1.;
        const double vertical=FMath::Max(.0,p.Z-(Outer?3100.:1820.));
        for(int k=0;k<16;++k){
            const int x=X+k%4,y=Y+k/4;
            if(!Inside(x,y))continue;
            const double dx=FMath::Max(.0,FMath::Abs(p.X-(x-shift)*span)-span*.5);
            const double dy=FMath::Max(.0,FMath::Abs(p.Y-(y-shift)*span)-span*.5);
            const double distance=FMath::Sqrt(dx*dx+dy*dy+vertical*vertical);
            Priority=FMath::Min(distance,Priority);
            const double size=span*trim;
            int q=distance<size*.423?0:distance<size*1.24?1:distance<size*2.55?2:distance<size*5.11?3:distance<size*10.4?4:5;
            // A full survey directly under the player is never discarded.
            if(distance<92.)q=0;
            if(Outer){
                const double radial=span*FMath::Sqrt(FMath::Square(x-shift)+FMath::Square(y-shift));
                if(radial>54500.&&radial<71600.)q=FMath::Min(q,4);
            }
            const int old=Live.Step(k);
            if(Live.Cost>0&&q>0&&(1<<q)>old){
                const double threshold=q==1?.423:q==2?1.24:q==3?2.55:q==4?5.11:10.4;
                if(distance<size*(threshold+.12))--q;
            }
            plan.Set(k,q);
        }
        return plan;
    }
    FFlightSurface Build(const FSite& grid,const FPlan& plan)const{
        FChunk chunk;
        const int estimate=plan.Cost/2+2112;
        chunk.Vert.Reserve(estimate);chunk.Norm.Reserve(estimate);chunk.Tan.Reserve(estimate);
        chunk.Colour.Reserve(estimate);chunk.UV.Reserve(estimate);chunk.Ind.Reserve(plan.Cost*3);
        for(int k=0;k<16;++k){
            const int x=X+k%4,y=Y+k/4;
            if(Inside(x,y))chunk.Ground(grid,x*128,y*128,plan.Step(k));
        }
        return chunk.Finish();
    }
};
} // namespace Mare33

struct FJadeMoon33 {
    Mare33::FAtlas Field;
    TWeakObjectPtr<UMaterialInstanceDynamic> Sky;
    TWeakObjectPtr<UMaterialInstanceDynamic> Soil;
    TWeakObjectPtr<UFlightMeshComponent> Dome,Horizon,Rim;
    TArray<Mare33::FGroup> Pages;
    FVector LastPosition=FVector(1.e12),Offset=FVector::ZeroVector;
    int LastGrade=-1;
    bool Started=false;
    double LogAt=-5.;
};
bool FJadeScenery::BeginMoon33(UMaterialInstanceDynamic* soil,UMaterialInstanceDynamic* sky){
    using namespace Mare33;
    const double stamp=FPlatformTime::Seconds();
    Moon33=MakeShared<FJadeMoon33>();
    auto& s=*Moon33;
    if(!soil||!sky||!Owner.IsValid()||!Anchor||!Crest)return false;
    if(!s.Field.Basin.Load(TEXT("Basin33.lqt"),2049)||!s.Field.Mare.Load(TEXT("Mare33.lqt"),2177))return false;
    FChunk horizon;
    if(!horizon.Crown())return false;
    Active=&s.Field;JadeField::MoonBed33=&Sample;
    s.Sky=sky;s.Soil=soil;
    sky->SetVectorParameterValue(TEXT("Bearing"),Triplet(Bearing));
    sky->SetVectorParameterValue(TEXT("KeyLight"),Triplet(Source));
    soil->SetVectorParameterValue(TEXT("KeyLight"),Triplet(Source));
    Crest->SetVectorParameterValue(TEXT("Sun"),Triplet(Source));
    Crest->SetVectorParameterValue(TEXT("Atmosphere"),FLinearColor(0.f,.81f,1.f,1.f));
    auto add=[this](UMaterialInterface* mat,FFlightSurface mesh){
        auto* item=NewObject<UFlightMeshComponent>(Owner.Get());
        item->SetupAttachment(Anchor);
        item->SetMobility(EComponentMobility::Movable);
        item->SetRelativeLocation(Centre*100.);
        item->SetCanEverAffectNavigation(false);
        item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        item->SetCastShadow(false);item->SetMaterial(0,mat);
        item->Publish(0,MoveTemp(mesh));item->RegisterComponent();
        return item;
    };
    FChunk cube;
    // Stand outside the furthest rendered limb even at the high-view stop.
    for(int k=0;k<8;k++){
        FVector v((k&1)?1.:-1.,(k&2)?1.:-1.,(k&4)?1.:-1.);
        cube.V(v*15300000.,-v.GetSafeNormal(),FColor::White,.0);
    }
    for(auto q:TArray<FIntVector>{{0,1,3},{0,3,2},{4,7,5},{4,6,7},{0,5,1},{0,4,5},
                        {2,3,7},{2,7,6},{0,2,6},{0,6,4},{1,7,3},{1,5,7}})cube.Tri(q.X,q.Y,q.Z);
    s.Dome=add(sky,cube.Finish());
    s.Rim=add(soil,horizon.NearRim());
    s.Horizon=add(soil,horizon.Finish());s.Horizon->SetVisibility(false);
    s.Pages.Reserve(41);
    for(int outer=0;outer<2;outer++){
        for(int y=0;y<16+outer;y+=4)for(int x=0;x<16+outer;x+=4){
            auto& page=s.Pages.AddDefaulted_GetRef();
            page.X=x;page.Y=y;page.Outer=outer==1;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("XR_LUNA33 ready basin=%d mare=%d pages=%d read_ms=%.1f"),s.Field.Basin.N,s.Field.Mare.N,s.Pages.Num(),(FPlatformTime::Seconds()-stamp)*1000.);
    return true;
}
void FJadeScenery::DrawMoon33(const FVector& eye,const FVector& focus,double elapsed){
    using namespace Mare33;
    if(!Moon33)return;
    auto& s=*Moon33;
    if(auto* sky=s.Sky.Get()){
        const double turn=elapsed/300.;
        sky->SetVectorParameterValue(TEXT("Orbit"),FLinearColor(float(FMath::Frac(.181+turn)),
           float(FMath::Fmod(turn*.072,1.)),float(FMath::DegreesToRadians(4.82)),1.f));
    }
    const FQuat attitude=JadeField::ApproachFrame33(focus.Z);
    const FVector local=(focus-LocalOffset+attitude.RotateVector(Centre-focus))*100.;
    if(auto* dome=s.Dome.Get())dome->SetRelativeLocation((eye-LocalOffset)*100.);
    const bool high=focus.Z>16000.;
    if(s.Horizon.IsValid()&&s.Rim.IsValid()&&s.Horizon->IsVisible()!=high){
        s.Horizon->SetVisibility(high);
        s.Rim->SetVisibility(!high);
    }
    if(!s.Started||!s.Offset.Equals(LocalOffset,.001)){
        s.Offset=LocalOffset;
        if(auto* soil=s.Soil.Get()){
            soil->SetVectorParameterValue(TEXT("Centre35"),Triplet(local*.01));
            soil->SetVectorParameterValue(TEXT("East35"),Triplet(attitude.GetAxisX()));
            soil->SetVectorParameterValue(TEXT("North35"),Triplet(attitude.GetAxisY()));
        }
        if(JadeField::LunarApproach33){
            if(auto* sky=s.Sky.Get()){
                sky->SetVectorParameterValue(TEXT("Bearing"),Triplet(attitude.RotateVector(Bearing)));
                sky->SetVectorParameterValue(TEXT("KeyLight"),Triplet(attitude.RotateVector(Source)));
            }
            if(auto* soil=s.Soil.Get())soil->SetVectorParameterValue(TEXT("KeyLight"),Triplet(attitude.RotateVector(Source)));
            Crest->SetVectorParameterValue(TEXT("Sun"),Triplet(attitude.RotateVector(Source)));
        }
        if(auto* rim=s.Rim.Get())rim->SetRelativeLocationAndRotation(local,attitude);
        if(auto* remote=s.Horizon.Get())remote->SetRelativeLocationAndRotation(local,attitude);
        for(auto& g:s.Pages)if(auto* item=g.Mesh.Get())item->SetRelativeLocationAndRotation(local,attitude);
    }
    const FVector pos=focus-Centre;
    const int grade=(Tight||Compact)?2:Grade22;
    const bool replan=!s.Started||s.LastGrade!=grade||(pos-s.LastPosition).SizeSquared()>54.*54.;
    if(replan){
        s.LastGrade=grade;s.LastPosition=pos;
        for(auto& g:s.Pages)g.Next=g.Choose(pos,grade);
    }
    if(!s.Started){
        const double began=FPlatformTime::Seconds();
        TArray<FFlightSurface> ready;
        ready.SetNum(s.Pages.Num());
        ParallelFor(ready.Num(),[&](int i){
            auto& g=s.Pages[i];
            ready[i]=g.Build(g.Outer?s.Field.Mare:s.Field.Basin,g.Next);
        },EParallelForFlags::Unbalanced);
        for(int i=0;i<ready.Num();++i){
            auto& g=s.Pages[i];
            auto* part=NewObject<UFlightMeshComponent>(Owner.Get());
            part->SetupAttachment(Anchor);part->SetRelativeLocationAndRotation(local,attitude);
            part->SetMobility(EComponentMobility::Movable);
            part->SetCanEverAffectNavigation(false);part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            part->SetCastShadow(false);part->SetMaterial(0,s.Soil.Get());
            part->Publish(0,MoveTemp(ready[i]));part->RegisterComponent();
            g.Live=g.Next;g.Mesh=part;
        }
        s.Started=true;
        UE_LOG(LogTemp,Display,TEXT("XR_LUNA33 patch_init_ms=%.2f"),(FPlatformTime::Seconds()-began)*1000.);
    }
    int queued=0,swaps=0,triangles=576*(high?104:25)*2;
    FGroup* want=nullptr;
    for(auto& g:s.Pages){
        if(g.Worker.IsValid()){
            if(!swaps&&g.Worker.IsReady()){
                auto shape=g.Worker.Consume();
                if(shape&&g.Mesh.IsValid()&&g.Baking.Levels==g.Next.Levels){
                    g.Mesh->Publish(0,MoveTemp(shape));g.Live=g.Baking;swaps++;
                }
            }else ++queued;
        }
        triangles+=g.Live.Cost;
        if(g.Live.Levels!=g.Next.Levels&&!g.Worker.IsValid()&&(!want||g.Priority<want->Priority))want=&g;
    }
    if(want&&queued<2){
        want->Baking=want->Next;
        const FSite* site=want->Outer?&s.Field.Mare:&s.Field.Basin;
        // Pages are never resized during play. Release joins both workers.
        const FPlan plan=want->Baking;
        want->Worker=Async(EAsyncExecution::ThreadPool,[want,site,plan](){return want->Build(*site,plan);});
    }
    if(elapsed-s.LogAt>3.95){
        s.LogAt=elapsed;
        UE_LOG(LogTemp,Display,TEXT("XR_LUNA33 t=%.3f local=%s faces=%d grade=%d pending=%d"),elapsed,*pos.ToString(),triangles,grade,queued);
    }
}
void FJadeScenery::ReleaseMoon33(){
    if(!Moon33)return;
    auto& s=*Moon33;
    if(Mare33::Active==&s.Field){Mare33::Active=nullptr;JadeField::MoonBed33=nullptr;}
    for(auto& g:s.Pages){
        if(g.Worker.IsValid())g.Worker.Wait();
        if(g.Mesh.IsValid())g.Mesh->DestroyComponent();
    }
    if(s.Rim.IsValid())s.Rim->DestroyComponent();
    if(s.Horizon.IsValid())s.Horizon->DestroyComponent();
    if(s.Dome.IsValid())s.Dome->DestroyComponent();
    Moon33.Reset();
}
