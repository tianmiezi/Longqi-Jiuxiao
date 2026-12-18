#include "CapeField.h"
#include "CloudDragon.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWave.h"

namespace Eastern {
// In thin air only a very quiet, body-conducted cue remains. Keep each
// component's original mix and playback envelope. No device-wide changes.
void FCloudDragon::UpdateAirGain(){
    const double z=JadeField::SoundAltitude(Head.Z);
    const double lower=FMath::SmoothStep(21000.,53000.,z);
    const double upper=FMath::SmoothStep(47000.,86000.,z);
    const float gain=float((1.-.74*lower)*(1.-.985*upper));
    if(FMath::Abs(gain-AirGain)<.00005f&&gain>.004f&&gain<1.f)return;
    if(gain==AirGain)return;
    AirGain=gain;
    for(int i=0;i<5;i++)if(Voice[i])Voice[i]->SetVolumeMultiplier(AirGain*(i==4?.59f:i%2?.53f:.66f));
    for(int i=0;i<3;i++)if(SlashAudio[i])SlashAudio[i]->SetVolumeMultiplier(AirGain*(i==1?.72f:.56f));
    if(ThunderSound[0])ThunderSound[0]->SetVolumeMultiplier(AirGain);
    if(ThunderSound[1])ThunderSound[1]->SetVolumeMultiplier(AirGain*float((Storm.Wet?.53:.83)*(.56+.44*Storm.Power)));
}
void FCloudDragon::InitVoice(){
    const TCHAR* names[]={TEXT("S_SkyCall"),TEXT("S_SkyChant"),TEXT("S_AbyssCall"),TEXT("S_AbyssChant"),TEXT("S_Inhale")};
    for(int i=0;i<5;++i){
        const FString asset=FString::Printf(TEXT("/Game/World/%s.%s"),names[i],names[i]);
        auto* wave=LoadObject<USoundWave>(nullptr,*asset);
        if(!ensure(wave))continue;
        auto* component=NewObject<UAudioComponent>(Mesh->GetOwner());
        component->SetupAttachment(Mesh);
        component->SetAutoActivate(false);
        component->bAllowSpatialization=false;
        component->SetSound(wave);
        component->SetVolumeMultiplier(i==4?.59f:i%2?.53f:.66f);
        component->RegisterComponent();
        Voice[i]=component;
    }
}
void FCloudDragon::Silence(){
    for(auto* track:Voice)if(track)track->Stop();
    HoldingVoice=false;VoiceTime=EchoTime=30.;VoiceHeld=EchoPower=0.;
}
void FCloudDragon::Vocalize(APlayerController* pc,double dt){
    VoiceTime+=dt;
    EchoTime+=dt;
    if(EchoTime>12.)EchoPower=0.;
    if((pc->WasInputKeyJustPressed(EKeys::Q)||VoxPressed)&&!HoldingVoice){
        HoldingVoice=true;VoiceHeld=0.;
        if(Voice[4])Voice[4]->Play();
    }
    if(!HoldingVoice)return;
    VoiceHeld+=dt;
    const bool held=VoiceHeld>=.52;
    if(!held&&(RiderVox||(pc->IsInputKeyDown(EKeys::Q)&&!pc->WasInputKeyJustReleased(EKeys::Q))))return;
    HoldingVoice=false;
    const FVector mouth=Head+Joints[0].P+Joints[0].F*1.84;
    const bool wet=mouth.Z-Cape::LQ::Datum(mouth)<-.20||(Mode==ETravel::Dive&&Head.Z-Cape::LQ::Datum(Head)<-.25);
    const int index=(wet?2:0)+(held?1:0);
    for(int i=0;i<5;++i)if(Voice[i]&&i!=index&&Voice[i]->IsPlaying())Voice[i]->FadeOut(.105f,0.f);
    if(Voice[index])Voice[index]->Play();
    VoiceTime=0.;LongVoice=held;
    if(wet){EchoSource=mouth;EchoTime=0.;EchoPower=held?1.:.35;}
    if(FParse::Param(FCommandLine::Get(),TEXT("EchoCheck"))||FParse::Param(FCommandLine::Get(),TEXT("EchoFilm")))
        UE_LOG(LogTemp,Display,TEXT("ECHO_CRY id=%d duration=%.3f origin=%s playing=%d"),index,VoiceHeld,*mouth.ToString(),int(Voice[index]&&Voice[index]->IsPlaying()));
}
}
