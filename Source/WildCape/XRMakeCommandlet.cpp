#include "XRMakeCommandlet.h"
#if WITH_EDITOR
#include "Engine/World.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "CloudDragon.h"
#include "CapeField.h"
#include "Serialization/MemoryWriter.h"
#include "SpaceIceBake.inl"
static bool ExportLongqiXR(){
 using namespace Eastern;
 auto dragon=MakeUnique<FCloudDragon>();
 dragon->Construct();
 auto out=FPaths::ProjectSavedDir()/TEXT("XRExport");
 IFileManager::Get().MakeDirectory(*out,true);
 for(int u=0;u<2;u++){
   const auto& sec=u?dragon->Silk:dragon->Scales;
   TArray<uint8> data;
   FMemoryWriter dst(data);
   int32 n=sec.Bind.Num(),m=sec.Indices.Num();
   dst<<n<<m;
   for(int32 i=0;i<n;i++){
      const auto& b=sec.Bind[i];
      auto col=sec.Color[i];
      float f[10]={b.Local.X,b.Local.Y,b.Local.Z,b.Normal.X,b.Normal.Y,b.Normal.Z,b.Distance,b.Motion,
              float(sec.UV[i].X),float(sec.UV[i].Y)};
      uint8 c[]={col.R,col.G,col.B,b.Control};
      uint16 tag=b.Quill,reserve=0;
      dst.Serialize(f,sizeof(f));dst.Serialize(c,4);
      dst<<tag<<reserve;
   }
   dst.Serialize((void*)sec.Indices.GetData(),m*4);
   dst.Close();
   if(!FFileHelper::SaveArrayToFile(data,*(out/(u?TEXT("Mane.bin"):TEXT("Dragon.bin")))))return false;
   UE_LOG(LogTemp,Display,TEXT("XR_RIG_EXPORT section=%d vertices=%d triangles=%d"),u,n,m/3);
 }
 if(!Cape::LQ::Load())return false;
 constexpr int w=Cape::LQ::W,h=Cape::LQ::H;
 const FString atlas=FPaths::ProjectContentDir()/TEXT("XRAtlas");
 IFileManager::Get().MakeDirectory(*atlas,true);
 TArray<uint8> grid;
 grid.SetNumUninitialized(w*h*8);
 ParallelFor(h,[&](int j){
    const float y=-24000.f+float(j)*25.f;
    for(int i=0;i<w;i++){
       const float x=-32000.f+float(i)*25.f;
       const FVector biome=Cape::LQ::Habitat(x,y);
       uint8* target=grid.GetData()+8*(i+j*w);
       const float z=Cape::Height(x,y);
       uint16 geo=uint16(FMath::Clamp(FMath::RoundToInt((z+4096.f)*8.f),0,65535));
       uint16 wet=uint16(FMath::Clamp(FMath::RoundToInt(Cape::LQ::Water(x,y)*8.f),0,65535));
       FMemory::Memcpy(target,&geo,2);FMemory::Memcpy(target+2,&wet,2);
       for(int k=0;k<3;k++)target[4+k]=uint8(FMath::Clamp(FMath::RoundToInt(biome[k]*255.),0,255));
       target[7]=Cape::LQ::Brook(x,y)?255:0;
    }
 });
 if(!FFileHelper::SaveArrayToFile(grid,*(atlas/TEXT("Island.bin"))))return false;
 UE_LOG(LogTemp,Display,TEXT("XR_EXPORT_DONE grid=%dx%d bytes=%d"),w,h,grid.Num());
 return true;
}
#endif
UXRMakeCommandlet::UXRMakeCommandlet(){ IsClient=false;IsServer=false;IsEditor=true;LogToConsole=true; }
int32 UXRMakeCommandlet::Main(const FString& Params){
#if WITH_EDITOR
 if(FParse::Param(FCommandLine::Get(),TEXT("SpaceIceBake")))return SpaceIce::Run()?0:12;
 if(FParse::Param(FCommandLine::Get(),TEXT("ExportMobile")))return ExportLongqiXR()?0:5;
 auto prepare=[](const FString& name){
    const auto pkg=FString(name.StartsWith(TEXT("XR_"))?TEXT("/Game/XR/"):TEXT("/Game/XRKit/"))+name;
    UPackage* obj=FPackageName::DoesPackageExist(pkg)?LoadPackage(nullptr,*pkg,LOAD_None):CreatePackage(*pkg);
    obj->FullyLoad();return obj;
 };
 auto save=[](UObject* obj,bool map=false){
    UPackage* outer=obj->GetOutermost();
    FSavePackageArgs options;options.TopLevelFlags=RF_Standalone|RF_Public;
    options.SaveFlags=SAVE_NoError;
    FString path=FPackageName::LongPackageNameToFilename(outer->GetName(),map?FPackageName::GetMapPackageExtension():FPackageName::GetAssetPackageExtension());
    obj->MarkPackageDirty();
    FAssetRegistryModule::AssetCreated(obj);
    if(!UPackage::SavePackage(outer,obj,*path,options)){
       UE_LOG(LogTemp,Fatal,TEXT("Could not save %s"),*path);
    }
 };
 const FName name(TEXT("IMC_Longqi"));
 auto* package=prepare(name.ToString());
 auto* input=FindObject<UInputMappingContext>(package,*name.ToString());
 if(!input)input=NewObject<UInputMappingContext>(package,name,RF_Public|RF_Standalone);
 // Add SDK bindings to the existing action set, including all axis modifiers
 // and pause triggers. A cook performed on Windows need not load a second HMD.
 if(FParse::Param(FCommandLine::Get(),TEXT("PicoInput28"))){
    const auto previous=input->GetMappings();
    int added=0;
    for(auto const& item:previous){
       FString key=item.Key.GetFName().ToString();
       if(!item.Action||!key.RemoveFromStart(TEXT("LongqiNeo_")))continue;
       for(const TCHAR* profile:{TEXT("PICONeo3_"),TEXT("PICO4_"),TEXT("PICOUltra_")}){
          const FString id=FString(profile)+key;
          const FKey physical{FName(*id)};
          if(!physical.IsValid()){
             const uint32 flags=FKeyDetails::GamepadKey|(item.Action->ValueType==EInputActionValueType::Axis1D?FKeyDetails::Axis1D:0);
             EKeys::AddKey(FKeyDetails(physical,FText::FromString(id),flags));
          }
          if(!previous.ContainsByPredicate([&](auto const& it){return it.Key==physical&&it.Action==item.Action;})){
             auto& map=input->MapKey(item.Action,physical);
             map.Modifiers=item.Modifiers;map.Triggers=item.Triggers;
          }
          ++added;
       }
    }
    if(added!=36||input->GetMappings().Num()<72)return 7;
    save(input);
    UE_LOG(LogTemp,Display,TEXT("XR_INPUT28 SDK mappings=%d total=%d"),added,input->GetMappings().Num());
    return 0;
 }
 input->UnmapAll();
 int32 binds=0,neo=0,desktop=0;
 auto add=[&](const TCHAR* code,bool analog,const TCHAR* id,const TCHAR* pad,const TCHAR* index=nullptr){
    const FString label=FString(TEXT("IA_"))+code;
    auto* pkg=prepare(label);
    auto* act=FindObject<UInputAction>(pkg,*label);
    if(!act)act=NewObject<UInputAction>(pkg,FName(*label),RF_Public|RF_Standalone);
    act->ValueType=analog?EInputActionValueType::Axis1D:EInputActionValueType::Boolean;
    act->bTriggerWhenPaused=true;
    act->ActionDescription=FText::FromString(FString(TEXT("Longqi "))+code);
    save(act);
    auto bind=[&](const FString& key){
       const FKey arg{FName(*key)};
       if(!arg.IsValid()){UE_LOG(LogTemp,Warning,TEXT("XR_KEYS unavailable %s"),*key);return;}
       input->MapKey(act,arg);binds++;
       if(key.StartsWith(TEXT("LongqiNeo")))neo++;
       if(key.StartsWith(TEXT("OculusTouch")))desktop++;
    };
    bind(FString(TEXT("LongqiNeo_"))+id);
    bind(FString(TEXT("OculusTouch_"))+id);
    if(index)bind(FString(TEXT("ValveIndex_"))+index);
    if(pad)bind(pad);

 };
 add(TEXT("Yaw"),true,TEXT("Left_Thumbstick_X"),TEXT("Gamepad_LeftX"),TEXT("Left_Thumbstick_X"));
 add(TEXT("Climb"),true,TEXT("Left_Thumbstick_Y"),TEXT("Gamepad_LeftY"),TEXT("Left_Thumbstick_Y"));
 add(TEXT("Drive"),true,TEXT("Right_Trigger_Axis"),TEXT("Gamepad_RightTriggerAxis"),TEXT("Right_Trigger_Axis"));
 add(TEXT("Brake"),true,TEXT("Left_Trigger_Axis"),TEXT("Gamepad_LeftTriggerAxis"),TEXT("Left_Trigger_Axis"));
 add(TEXT("LeftHorn"),true,TEXT("Left_Grip_Axis"),TEXT("Gamepad_LeftShoulder"),TEXT("Left_Grip_Axis"));
 add(TEXT("RightHorn"),true,TEXT("Right_Grip_Axis"),TEXT("Gamepad_RightShoulder"),TEXT("Right_Grip_Axis"));
 add(TEXT("Align"),false,TEXT("Right_A_Click"),TEXT("Gamepad_FaceButton_Bottom"),TEXT("Right_A_Click"));
 add(TEXT("Hold"),false,TEXT("Right_B_Click"),TEXT("Gamepad_FaceButton_Right"),TEXT("Right_B_Click"));
 add(TEXT("Home"),false,TEXT("Left_X_Click"),TEXT("Gamepad_FaceButton_Left"),TEXT("Left_A_Click"));
 add(TEXT("HornMode"),false,TEXT("Left_Y_Click"),TEXT("Gamepad_FaceButton_Top"),TEXT("Left_B_Click"));
 add(TEXT("Dash"),false,TEXT("Right_Thumbstick_Click"),TEXT("Gamepad_RightThumbstick"),TEXT("Right_Thumbstick_Click"));
 add(TEXT("Guide"),false,TEXT("Left_Thumbstick_Click"),TEXT("Gamepad_LeftThumbstick"),TEXT("Left_Thumbstick_Click"));
 if(neo!=12||desktop!=12){UE_LOG(LogTemp,Error,TEXT("XR action setup failed Neo=%d Touch=%d"),neo,desktop);return 2;}
 save(input);
 for(auto map:{TEXT("XR_Smoke"),TEXT("XR_River"),TEXT("XR_Voyage"),TEXT("XR_World"),TEXT("XR_Island")}){
    auto* worldPkg=prepare(map);
    auto* world=FindObject<UWorld>(worldPkg,map);
    if(!world)world=UWorld::CreateWorld(EWorldType::Inactive,false,FName(map),worldPkg,false);
    if(!world||!world->PersistentLevel)return 3;
    world->SetFlags(RF_Public|RF_Standalone);
    save(world,true);
    UE_LOG(LogTemp,Display,TEXT("XR_MAP %s"),map);
 }
 UE_LOG(LogTemp,Display,TEXT("XR_CONTENT_READY bindings=%d Neo=%d Touch=%d"),binds,neo,desktop);
 return 0;
#else
 return 1;
#endif
}
