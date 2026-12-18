// All six faces share edges, including behind the rider. The inscription is
// at a fixed binocular distance. Keep HMD translation, yaw and tilt live.
void ALongqiXR::SetupVerse32(){
 auto* mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/XRKit/M_Prologue32.M_Prologue32"));
 if(!mat||!Origin){UE_LOG(LogTemp,Error,TEXT("XR_UNRESOLVED M_Prologue32"));return;}
 VerseInk32=UMaterialInstanceDynamic::Create(mat,this);
 VersePanel32=NewObject<UProceduralMeshComponent>(this);
 VersePanel32->SetupAttachment(Origin);
 VersePanel32->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 VersePanel32->SetCanEverAffectNavigation(false);
 VersePanel32->SetCastShadow(false);
 VersePanel32->SetTranslucentSortPriority(32100);
 VersePanel32->SetMaterial(0,VerseInk32);
 VerseInk32->SetVectorParameterValue(TEXT("Prologue"),FLinearColor(0.,1.,0.,1.));
 TArray<FVector> p;TArray<int32> ix;TArray<FVector2D> uv;
 auto face=[&](FVector n,FVector right,FVector up,bool quote){
    const int v=p.Num();
    for(FVector2D d:{FVector2D(-1.,1.),FVector2D(1.,1.),FVector2D(1.,-1.),FVector2D(-1.,-1.)}){
       p.Add((n+right*d.X+up*d.Y)*225.);
       uv.Add(quote?FVector2D(.5+.5*d.X,.5-.5*d.Y):FVector2D::ZeroVector);
    }
    ix.Append({v,v+1,v+2,v,v+2,v+3});
 };
 const FVector f=FVector::ForwardVector,r=FVector::RightVector,z=FVector::UpVector;
 face(f,r,z,true);face(-f,-r,z,false);
 face(r,-f,z,false);face(-r,f,z,false);
 face(z,r,-f,false);face(-z,r,f,false);
 VersePanel32->CreateMeshSection(0,p,ix,{},uv,{},{},false);
 VersePanel32->RegisterComponent();
}
bool ALongqiXR::TickVerse32(double dt){
 if(!VersePanel32||!VerseInk32)return false;
 const double now=FPlatformTime::Seconds();
 const double step=FMath::Clamp(now-VerseLast32,0.,.08);
 VerseLast32=now;
 VerseAt32+=Checking&&Simulate?dt:step;
 const double t=VerseAt32;
 // Fade the letters completely before revealing the opening landscape.
 const float white=float(FMath::SmoothStep(.18,.94,t)*(1.-FMath::SmoothStep(3.40,4.42,t)));
 const float black=float(1.-FMath::SmoothStep(4.54,5.59,t));
 VerseInk32->SetVectorParameterValue(TEXT("Prologue"),FLinearColor(white,black,0.f,1.f));
 if(t<5.59)return true;
 VersePanel32->DestroyComponent();VersePanel32=nullptr;VerseInk32=nullptr;VerseAt32=-1.;
 ClearLook();MenuReady=false;AwaitRelease=true;ForgetClasp26();
 if(Held)OpenCabin();
 UE_LOG(LogTemp,Display,TEXT("XR_PROLOGUE32 complete seconds=%.3f welcome=%d"),t,Welcome);
 return true;
}
