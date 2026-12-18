#pragma once
#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "FlightAudio.generated.h"

struct FPassageDSP;

// Created by the riding pawn. The renderer owns its bank and never calls
// back into the world or a motion controller from the audio thread.
UCLASS(Transient)
class UFlightBed : public USoundWaveProcedural {
    GENERATED_BODY()
public:
    TSharedPtr<FPassageDSP,ESPMode::ThreadSafe> Mixer;
    Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override {
        return Audio::EAudioMixerStreamDataFormat::Float;
    }
    int32 GeneratePCMData(uint8* AudioData,int32 SamplesNeeded) override;
};
