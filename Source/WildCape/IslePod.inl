// Three family groups moving in world space along the southeast deep cut.
// Arc-length parameterization keeps their speed through both curved ends.
// Only the near pod needs animated materials, spray and a surface wake.
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
struct FIslePod{
 struct FSwimmer{
   TWeakObjectPtr<UStaticMeshComponent> skin;
   TWeakObjectPtr<UProceduralMeshComponent> jet;
   TWeakObjectPtr<UMaterialInstanceDynamic> body,spray;
   FVector at=FVector::ZeroVector;
   FVector forward=FVector::ForwardVector;
   FRotator turn=FRotator::ZeroRotator;
   double air=0.,puff=0.;
 };
 TArray<FSwimmer> school;
 static constexpr int Sections=1024;
 double station[Sections+1]={};
 FVector map[Sections+1];
 double perimeter=0.;
 bool wake=false,probe=false;
 int trace=0;
 static FVector Point(double angle){
    const double v=2240.*FMath::Sin(angle);
    return {14362.-.318*v+393.*FMath::Cos(angle)+59.*FMath::Cos(3.*angle)+32.*FMath::Sin(5.*angle),
       13755.+v,0.};
 }
 static FLinearColor AsColor(FVector p){return FLinearColor(p.X,p.Y,p.Z,1.);}
 FVector Route(double s)const{
    double d=FMath::Fmod(s,perimeter);
    if(d<0.)d+=perimeter;
    int lo=0,hi=Sections;
    while(hi>lo+1){int i=(lo+hi)/2;if(d>station[i])lo=i;else hi=i;}
    const double t=(d-station[lo])/(station[hi]-station[lo]);
    return FMath::Lerp(map[lo],map[hi],t);
 }
 void Init(AExplorer* owner){
    probe=FParse::Param(FCommandLine::Get(),TEXT("PodTrace"));
    double shallow=1e6;
    for(int i=0;i<=Sections;i++){
       map[i]=Point(UE_DOUBLE_PI-2.*UE_DOUBLE_PI*i/Sections);
       if(i)perimeter+=(map[i]-map[i-1]).Size();
       station[i]=perimeter;
       for(double lane:{-85.,0.,85.})shallow=FMath::Min(shallow,-double(Cape::LQ::Bed(map[i].X+lane,map[i].Y)));
    }
    auto* mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Northbound.M_Northbound"));
    if(!mat)return;
    for(int i=0;i<10;++i){
       const int variation=(i+i/3)%3;
       auto* shape=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/Geo_Baleen_%03d.Geo_Baleen_%03d"),variation,variation));
       if(!shape)break;
       auto& member=school.AddDefaulted_GetRef();
       auto* form=NewObject<UStaticMeshComponent>(owner);
       form->SetupAttachment(owner->GetRootComponent());
       form->SetMobility(EComponentMobility::Movable);
       form->SetStaticMesh(shape);
       form->SetCanEverAffectNavigation(false);form->SetCollisionEnabled(ECollisionEnabled::NoCollision);
       form->SetLightingChannels(true,true,false);
       form->SetCastShadow(true);form->bAffectDistanceFieldLighting=false;
       form->SetBoundsScale(1.69f);form->SetVisibility(false);
       form->SetMaterial(0,mat);form->RegisterComponent();
       member.skin=form;member.body=form->CreateDynamicMaterialInstance(0);
       auto* foam=NewObject<UProceduralMeshComponent>(owner);
       foam->SetupAttachment(owner->GetRootComponent());foam->SetMobility(EComponentMobility::Movable);
       foam->SetBoundsScale(3.7f);foam->SetVisibility(false);foam->SetTranslucentSortPriority(3);
       Shoal::Mesh mist;
       for(int plane=0;plane<5;plane++){
          const double turn=plane*2.4;
          const FVector right(FMath::Cos(turn),FMath::Sin(turn),0.);
          const FVector face(-right.Y,right.X,0.);
          for(int j=0;j<=9;j++)for(int k=0;k<=7;k++){
             const double h=j/9.,u=k/3.5-1.;
             const FVector at=right*(u*(1.14+h*2.3)+.412*h*FMath::Sin(turn))+
                FVector(.19*h,FMath::Cos(turn)*h*.55,-.9+h*(6.5+.7*FMath::Sin(turn)));
             int v=mist.Point(at,face,{.0,.0,1.},u,h);
             if(j&&k)mist.Strip(v,8);
          }
       }
       mist.Build(foam,TEXT("/Game/World/M_Breath.M_Breath"));
       foam->RegisterComponent();
       member.jet=foam;member.spray=foam->CreateDynamicMaterialInstance(0);
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_POD members=%d circuit=%.2f shallow=%.2f"),school.Num(),perimeter,shallow);
 }
 static double Bell(double a){return FMath::Exp(-a*a);}
 static double modulo(double age,double period){
    const double f=FMath::Fmod(age,period);return f<0.?f+period:f;
 }
 void Advance(double t,double seaTime,FVector eye,UMaterialInstanceDynamic* sea){
    const bool distant=FMath::Abs(eye.X-14322.)>4380.||FMath::Abs(eye.Y-13751.)>5440.||eye.Z>2585.;
    if(distant&&!wake&&!probe)return;
    FLinearColor surf[4]={{0,0,0,1},{0,0,0,1},{0,0,0,1},{0,0,0,1}};
    FLinearColor flow[4]={{1,0,0,1},{1,0,0,1},{1,0,0,1},{1,0,0,1}};
    int clues=0;
    const bool log=probe&&trace++%60==0;
    for(int i=0;i<school.Num();++i){
       auto& c=school[i];
       if(!c.skin.IsValid()||!c.jet.IsValid()||!c.body.IsValid()||!c.spray.IsValid())continue;
       if(distant&&!probe){c.skin->SetVisibility(false);c.jet->SetVisibility(false);continue;}
       const int family=i<4?0:i<7?1:2;
       const int order=i<4?i:(i-4)%3;
       const double scales[]={1.19,.674,1.05,1.22,1.26,.966,.739,1.16,1.044,.876};
       const double size=scales[i];
       const double stagger[]={0.,-12.,-34.,-62.};
       const double lanes[]={0.,-13.,31.,-43.};
       const double speed=family==1?4.551:family==0?5.031:5.343;
       const double s=(family==0?0.:(family==1?.333:.689))*perimeter+
                          stagger[order]+speed*t+3.47*FMath::Sin(.073*t+i*2.11);
       FVector horizontal=(Route(s+9.)-Route(s-9.)).GetSafeNormal();
       const FVector side(-horizontal.Y,horizontal.X,0.);
       const double offset=lanes[order]+3.617*FMath::Sin(.071*t+i*1.39);
       const FVector pivot=Route(s)+side*offset;
       const double far=(eye-pivot).Size();
       const bool show=!distant&&far<2690.;
       if(c.skin->IsVisible()!=show)c.skin->SetVisibility(show);
       if(!show&&!probe){if(c.jet->IsVisible())c.jet->SetVisibility(false);continue;}
       // Three breaths in a loose sequence, followed by a deeper feeding run.
       const double duration=107.+family*12.;
       const double age=t+family*31.7-order*3.69-6.;
       const double clock=modulo(age+duration*.5,duration)-duration*.5;
       const double crest=FMath::Max3(Bell(clock/4.7),Bell((clock-16.)/4.95),Bell((clock-33.)/4.3));
       const double second=FMath::Max3(Bell(clock/1.8),Bell((clock-16.)/1.73),Bell((clock-33.)/1.84));
       const double recovery=FMath::SmoothStep(-13.,-3.,clock)*(1.-FMath::SmoothStep(32.,52.,clock));
       const double run=19.+2.67*order+5.71*FMath::Sin(.068*t+2.61*i);
       const double base=FMath::Lerp(run,6.4+1.19*order,recovery);
       const double now=FMath::Min3(modulo(clock+.633,duration),modulo(clock-16.+.639,duration),modulo(clock-33.+.594,duration));
       const FVector mouth=pivot+horizontal*(3.2085*size);
       const double water=Cape::OceanLift(mouth.X,mouth.Y,seaTime,80.,true);
       const double splash=FMath::Clamp(crest*1.17,0.,1.);
       const double z=-base*(1.-crest)+splash*water+size*(.68*second-.295*crest);
       const double pitch=9.6*Bell((clock+4.4)/3.8)-12.*Bell((clock-4.6)/3.24)
               +11.*Bell((clock-11.7)/3.3)-13.*Bell((clock-20.3)/3.2)
               +8.*Bell((clock-29.2)/3.6)-23.8*Bell((clock-37.1)/4.43)+3.9*FMath::Sin(.067*t+.717*i);
       const double roll=FMath::Sin(t*.268+.73*i)*6.1+5.18*FMath::Cos(t*.158+1.43*i);
       c.turn=FRotator(pitch,horizontal.Rotation().Yaw+1.5*FMath::Sin(.23*t+i*5.),roll);
       c.at=pivot+FVector(0.,0.,z);
       c.forward=c.turn.Vector();
       c.puff=now;c.air=splash;
       const FRotationMatrix axes(c.turn);
       const auto fin=axes.GetUnitAxis(EAxis::Y);
       const double power=.651+.257*FMath::Sin(t*.39+2.*i)+.273*Bell((clock-38.)/3.81);
       const double stroke=t*(1.529+.078/(.18+size))+.44*FMath::Sin(.441*t)+4.2*i;
       c.skin->SetRelativeTransform(FTransform(c.turn,c.at*100.,FVector(size)));
       c.body->SetVectorParameterValue(TEXT("Propulsion"),FLinearColor(stroke,power,size));
       c.body->SetVectorParameterValue(TEXT("Home"),AsColor(c.at));
       c.body->SetVectorParameterValue(TEXT("LongAxis"),AsColor(c.forward));
       c.body->SetVectorParameterValue(TEXT("Heel"),AsColor(fin));
       const FVector vent=c.at+c.turn.RotateVector(FVector(3.2085,.0,1.054)*size);
       const bool jet=now<2.39&&eye.Z>0.&&show;
       if(c.jet->IsVisible()!=jet)c.jet->SetVisibility(jet);
       if(jet){
          // Anchor evaporating mist near the exhalation point as the animal advances.
          FVector cloud=vent-horizontal*FMath::Max(0.,now-.29)*(speed*.82);
          cloud.Z=FMath::Max(water+.07,vent.Z);
          c.jet->SetRelativeTransform(FTransform(FRotator(0.,c.turn.Yaw,.0),cloud*100.,FVector(size)));
          c.spray->SetVectorParameterValue(TEXT("Exhale"),FLinearColor(now,size,(i+1)*.087f));
       }
       if(show&&splash>.005&&clues<4){
          surf[clues]=FLinearColor(pivot.X,pivot.Y,splash);
          flow[clues]=FLinearColor(horizontal.X,horizontal.Y,size);++clues;
       }
       if(log&&i==0)UE_LOG(LogTemp,Display,TEXT("ISLE_BALEEN time=%.2f x=%.3f y=%.3f z=%.2f yaw=%.2f slope=%.2f surf=%.2f nose=%.2f breath=%d"),
          t,pivot.X,pivot.Y,z,c.turn.Yaw,pitch,water,vent.Z,int(jet));
    }
    if(sea&&(wake||clues)){
       static const FName locations[]={TEXT("Rorqual0"),TEXT("Rorqual1"),TEXT("Rorqual2"),TEXT("Rorqual3")};
       static const FName headings[]={TEXT("Fluke0"),TEXT("Fluke1"),TEXT("Fluke2"),TEXT("Fluke3")};
       for(int i=0;i<4;i++){
          sea->SetVectorParameterValue(locations[i],surf[i]);sea->SetVectorParameterValue(headings[i],flow[i]);
       }
    }
    wake=!distant;
 }
};
