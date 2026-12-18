// Development probes. Neither switch is used by Play, Measure or Record.
// Keep these independent of shipping builds and timed flights.
namespace SpaceQA {
static bool Inventory(){
 static const bool enabled=FParse::Param(FCommandLine::Get(),TEXT("SpaceProof"))&&FParse::Param(FCommandLine::Get(),TEXT("SpaceTextures"));
 return enabled;
}
static bool Paired(){
 static const bool enabled=FParse::Param(FCommandLine::Get(),TEXT("SpaceProof"))&&FParse::Param(FCommandLine::Get(),TEXT("SpacePlates"));
 return enabled;
}
#if WITH_EDITOR
static bool NoDeck(){
 static const bool enabled=FParse::Param(FCommandLine::Get(),TEXT("XRColumn22"))&&FParse::Param(FCommandLine::Get(),TEXT("SpaceCutCloud"));
 return enabled;
}
#endif
constexpr int Frames=192;
constexpr int Hold=74;
static int Phase(int frame){return frame/Frames;}
static double Height(int frame){
 static constexpr double heights[]={850.,3620.,5150.,7150.,9460.,11000.,14600.,19200.,26500.,78000.,142000.};
 return heights[FMath::Min(Phase(frame)/2,int(UE_ARRAY_COUNT(heights))-1)];
}
#if WITH_EDITOR
static bool RefreshPolicy(){
 for(int hz:{60,72,80,90}){
    FRideBudget22 policy;
    policy.SetDisplay(hz);
    auto frames=[&](int band,double factor,int n){
       int grade=-1;
       for(int k=0;k<n;++k)grade=policy.Push(band,1000.*factor/hz);
       return grade;
    };
    const int ground=frames(0,1.,145);
    const int late=frames(0,1.25,145);
    const int clouds=frames(2,1.,145);
    const int returnGrade=frames(0,1.,2);
    const int recovered=frames(0,1.,721);
    const bool pass=ground==0&&late==2&&clouds==0&&returnGrade==2&&recovered==0;
    UE_LOG(LogTemp,Display,TEXT("XR_BUDGET_TEST hz=%d levels=%d%d%d%d%d ok=%d"),
        hz,ground,late,clouds,returnGrade,recovered,pass);
    if(!pass)return false;
 }
 return true;
}
#endif
// The same metric that drives the red on-screen warning. Sample only
// on a development run and never change the pool at runtime.
static void Pool(int32 Frame){
 auto& streaming=IStreamingManager::Get();
 if(!streaming.IsTextureStreamingEnabled())return;
 auto& mgr=streaming.GetTextureStreamingManager();
 UE_LOG(LogTemp,Display,TEXT("XR_POOL frame=%d limit_bytes=%lld needed_bytes=%lld excess_bytes=%lld stream_kib=%llu fixed_kib=%llu"),
    Frame,(long long)mgr.GetPoolSize(),(long long)mgr.GetRequiredPoolSize(),
    (long long)mgr.GetMemoryOverBudget(),
    (unsigned long long)GRHIGlobals.StreamingTextureMemorySizeInKB,
    (unsigned long long)GRHIGlobals.NonStreamingTextureMemorySizeInKB);
}
static void Textures(){
 int count=0;
 for(TObjectIterator<UTexture2D> it;it;++it){
    const UTexture2D* tex=*it;
    if(!IsValid(tex)||!tex->GetResource()||!tex->GetPathName().StartsWith(TEXT("/Game/")))continue;
    const EPixelFormat fmt=tex->GetPixelFormat();
    if(fmt<=PF_Unknown||fmt>=PF_MAX)continue;
    UE_LOG(LogTemp,Display,TEXT("XR_RESIDENT name=%s width=%d height=%d mips=%d resident=%d bias=%d format=%s"),
       *tex->GetPathName(),tex->GetSizeX(),tex->GetSizeY(),tex->GetNumMips(),
       tex->GetNumResidentMips(),tex->GetCachedLODBias(),GPixelFormats[fmt].Name);
    ++count;
 }
 UE_LOG(LogTemp,Display,TEXT("XR_RESIDENT_END count=%d"),count);
}
}
