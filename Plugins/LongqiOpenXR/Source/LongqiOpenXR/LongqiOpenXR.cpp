#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "IOpenXRExtensionPlugin.h"
#include "OpenXRCore.h"
#include "IOpenXRHMDModule.h"
#include "InputCoreTypes.h"

#if PLATFORM_ANDROID
// UE 5.7 allocates *both* motion-vector chains as soon as the runtime
// advertises EXT_frame_synthesis or FB_space_warp, even with synthesis off.
// On the Neo3 5.13.7 runtime both creation requests fail.  Restrict the
// extensions seen by this app before the HMD module makes its selection.
// The layer is attached after UE has chosen the SDK or stock loader.
namespace LongqiNeoLimits {
 static PFN_xrGetInstanceProcAddr NextGetProc=nullptr;
 static PFN_xrEnumerateInstanceExtensionProperties NextEnumerate=nullptr;
 // Log only allocation at initialization or resize. No per-frame callbacks here.
 static PFN_xrCreateSwapchain NextCreateChain=nullptr;
 static XRAPI_ATTR XrResult XRAPI_CALL CreateChain(XrSession session,const XrSwapchainCreateInfo* info,XrSwapchain* handle){
    if(!NextCreateChain)return XR_ERROR_FUNCTION_UNSUPPORTED;
    const XrResult result=NextCreateChain(session,info,handle);
    if(info){
       const auto* extension=static_cast<const XrBaseInStructure*>(info->next);
       UE_LOG(LogTemp,Display,TEXT("XR_CHAIN30 format=%lld size=%ux%u array=%u samples=%u use=0x%llx next=%d result=%d"),
          (long long)info->format,info->width,info->height,info->arraySize,info->sampleCount,
          (unsigned long long)info->usageFlags,extension?int(extension->type):0,int(result));
    }
    return result;
 }
 static bool Unused(const ANSICHAR* name){
    return FCStringAnsi::Strcmp(name,"XR_EXT_frame_synthesis")==0 ||
           FCStringAnsi::Strcmp(name,"XR_FB_space_warp")==0;
 }
 static XRAPI_ATTR XrResult XRAPI_CALL Enumerate(const char* layer,uint32_t cap,uint32_t* count,XrExtensionProperties* out){
    if(layer||!count||(cap&&!out))return NextEnumerate(layer,cap,count,out);
    uint32_t n=0;
    XrResult status=NextEnumerate(nullptr,0,&n,nullptr);
    if(XR_FAILED(status)||!n){*count=n;return status;}
    if(n>4096)return XR_ERROR_RUNTIME_FAILURE;
    TArray<XrExtensionProperties> props;
    props.SetNumZeroed(n);
    for(auto& ext:props)ext.type=XR_TYPE_EXTENSION_PROPERTIES;
    status=NextEnumerate(nullptr,n,&n,props.GetData());
    if(XR_FAILED(status))return status;
    if(n>(uint32_t)props.Num())return XR_ERROR_RUNTIME_FAILURE;
    uint32_t used=0;
    for(uint32_t i=0;i<n;i++){
       if(Unused(props[i].extensionName))continue;
       if(used<cap){
          if(out[used].type!=XR_TYPE_EXTENSION_PROPERTIES)return XR_ERROR_VALIDATION_FAILURE;
          FMemory::Memcpy(out[used].extensionName,props[i].extensionName,sizeof(props[i].extensionName));
          out[used].extensionVersion=props[i].extensionVersion;
       }
       used++;
    }
    *count=used;
    if(cap>0&&cap<used)return XR_ERROR_SIZE_INSUFFICIENT;
    if(cap)UE_LOG(LogTemp,Display,TEXT("LONGQI_NEO extension_count=%u omitted_motion_extensions=%u"),used,n-used);
    return XR_SUCCESS;
 }
 static XRAPI_ATTR XrResult XRAPI_CALL GetProc(XrInstance instance,const char* name,PFN_xrVoidFunction* fn){
    XrResult status=NextGetProc(instance,name,fn);
    if(XR_SUCCEEDED(status)&&fn&&*fn&&name&&FCStringAnsi::Strcmp(name,"xrEnumerateInstanceExtensionProperties")==0){
       NextEnumerate=reinterpret_cast<PFN_xrEnumerateInstanceExtensionProperties>(*fn);
       *fn=reinterpret_cast<PFN_xrVoidFunction>(&Enumerate);
    }
    if(XR_SUCCEEDED(status)&&fn&&*fn&&name&&FCStringAnsi::Strcmp(name,"xrCreateSwapchain")==0){
       NextCreateChain=reinterpret_cast<PFN_xrCreateSwapchain>(*fn);
       *fn=reinterpret_cast<PFN_xrVoidFunction>(&CreateChain);
    }
    return status;
 }
}
#endif

// Profiles are mutually exclusive. The SDK provides its own Neo3 bindings;
// without that plugin keep the self-contained UE fallback.
// If XR_BD_controller_interaction is absent, UE still suggests Touch, Index
// and Simple controls to the PC runtime.
class FLongqiOpenXR final : public IModuleInterface, public IOpenXRExtensionPlugin {
public:
#if PLATFORM_ANDROID
 // Observe the actual session rate, not Android's idle panel mode or MaxFPS.
 PFN_xrGetDisplayRefreshRateFB ReadHz=nullptr;
 void PostCreateInstance(XrInstance instance) override {
    ReadHz=nullptr;
    auto* bridge=FModuleManager::GetModulePtr<IOpenXRHMDModule>(TEXT("OpenXRHMD"));
    if(bridge&&bridge->IsExtensionEnabled(TEXT("XR_FB_display_refresh_rate"))){
        PFN_xrVoidFunction fn=nullptr;
        if(XR_SUCCEEDED(xrGetInstanceProcAddr(instance,"xrGetDisplayRefreshRateFB",&fn))){
           ReadHz=reinterpret_cast<PFN_xrGetDisplayRefreshRateFB>(fn);
        }
    }
 }
 void OnEvent(XrSession session,const XrEventDataBaseHeader* event) override {
    if(!event)return;
    if(event->type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){
       const auto* e=reinterpret_cast<const XrEventDataSessionStateChanged*>(event);
       float rate=0.f;
       if(e->session&&e->state==XR_SESSION_STATE_FOCUSED&&ReadHz){
          if(XR_FAILED(ReadHz(e->session,&rate)))rate=0.f;
       }
       UE_LOG(LogTemp,Display,TEXT("XR_NEO_STATE state=%d focused=%d hz=%.3f"),int(e->state),int(e->state==XR_SESSION_STATE_FOCUSED),rate);
    }else if(event->type==XR_TYPE_EVENT_DATA_DISPLAY_REFRESH_RATE_CHANGED_FB){
       const auto* e=reinterpret_cast<const XrEventDataDisplayRefreshRateChangedFB*>(event);
       UE_LOG(LogTemp,Display,TEXT("XR_NEO_RATE from=%.3f hz=%.3f"),e->fromDisplayRefreshRate,e->toDisplayRefreshRate);
    }
 }
 bool IsStandaloneStereoOnlyDevice() override {return true;}
 bool InsertOpenXRAPILayer(PFN_xrGetInstanceProcAddr& proc) override {
    if(!proc||proc==&LongqiNeoLimits::GetProc)return false;
    LongqiNeoLimits::NextGetProc=proc;
    proc=&LongqiNeoLimits::GetProc;
    return true;
 }
#endif
 // Read the two submitted sub-images, not the mirror viewport. Access
 // sizes only on the RHI thread. Do not retain runtime-owned pointers.
 void UpdateCompositionLayers_RHIThread(XrSession session,TArray<XrCompositionLayerBaseHeader*>& layers) override{
   for(const auto* h:layers){
      if(!h||h->type!=XR_TYPE_COMPOSITION_LAYER_PROJECTION)continue;
      const auto* p=reinterpret_cast<const XrCompositionLayerProjection*>(h);
      if(!p->views||p->viewCount<2)continue;
      const auto& left=p->views[0].subImage;const auto& right=p->views[1].subImage;
      const FIntPoint l(left.imageRect.extent.width,left.imageRect.extent.height);
      const FIntPoint r(right.imageRect.extent.width,right.imageRect.extent.height);
      if(l!=LastL||r!=LastR){
         LastL=l;LastR=r;
         UE_LOG(LogTemp,Display,TEXT("XR_VIEWS left=%dx%d right=%dx%d array=%u,%u offsetX=%d,%d"),
            l.X,l.Y,r.X,r.Y,left.imageArrayIndex,right.imageArrayIndex,left.imageRect.offset.x,right.imageRect.offset.x);
      }
      break;
   }
 }
 FIntPoint LastL=FIntPoint::ZeroValue,LastR=FIntPoint::ZeroValue;
 void StartupModule() override {
   for(const TCHAR* hand:{TEXT("Left"),TEXT("Right")}){
      auto add=[&](const TCHAR* code,bool analog){
         FName id(*FString::Printf(TEXT("LongqiNeo_%s_%s"),hand,code));
         FText name=FText::FromString(FString::Printf(TEXT("Neo3 %s %s"),hand,code));
         if(!FKey(id).IsValid()){
            const uint32 flags=FKeyDetails::GamepadKey|FKeyDetails::NotBlueprintBindableKey;
            EKeys::AddKey(FKeyDetails(FKey(id),name,analog?(flags|FKeyDetails::Axis1D):flags));
         }
      };
      add(TEXT("Trigger_Axis"),true);add(TEXT("Grip_Axis"),true);
      add(TEXT("Thumbstick_X"),true);add(TEXT("Thumbstick_Y"),true);add(TEXT("Thumbstick_Click"),false);
      const bool left=FCString::Strcmp(hand,TEXT("Left"))==0;
      add(left?TEXT("X_Click"):TEXT("A_Click"),false);
      add(left?TEXT("Y_Click"):TEXT("B_Click"),false);
   }
   RegisterOpenXRExtensionModularFeature();
   UE_LOG(LogTemp,Display,TEXT("LONGQI_XR Neo3 interaction profile provider registered"));
 }
 void ShutdownModule() override {UnregisterOpenXRExtensionModularFeature();}
 FString GetDisplayName() override {return TEXT("Longqi Neo3 Controller");}
 bool GetOptionalExtensions(TArray<const ANSICHAR*>& extensions) override {
#if PLATFORM_ANDROID
   extensions.Add("XR_FB_display_refresh_rate");
#endif
   extensions.Add("XR_BD_controller_interaction");return true;
 }
 bool GetInteractionProfiles(XrInstance instance,TArray<FString>& prefixes,TArray<XrPath>& paths,TArray<bool>& haptic)override{
   auto* module=FModuleManager::GetModulePtr<IOpenXRHMDModule>(TEXT("OpenXRHMD"));
   if(!module||!module->IsExtensionEnabled(TEXT("XR_BD_controller_interaction")))return false;
   if(FModuleManager::Get().IsModuleLoaded(TEXT("PICOOpenXRInput"))){
      UE_LOG(LogTemp,Display,TEXT("XR_PROVIDER28 PICOOpenXRInput owns physical controller profiles"));
      return false;
   }
   XrPath path=XR_NULL_PATH;
   if(XR_FAILED(xrStringToPath(instance,"/interaction_profiles/bytedance/pico_neo3_controller",&path)))return false;
   prefixes.Add(TEXT("LongqiNeo"));paths.Add(path);haptic.Add(true);
   UE_LOG(LogTemp,Display,TEXT("LONGQI_XR runtime supports Neo3, publishing bindings"));
   return true;
 }
};
IMPLEMENT_MODULE(FLongqiOpenXR,LongqiOpenXR)
