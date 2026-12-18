#pragma once
#include "CoreMinimal.h"

// Distances and velocities are in metres, world space. Prepared without any
// UObject access by the same worker that owns a tile's reef and sand heights.
struct FSwimmer {
 FVector P,Dir,Next;
 float Size=1,Speed=1,Beat=0,Bend=0,Fear=0,Nerve=1,Stride=0;
 float TargetSpeed=0,Alarm=0,Personality=0,Place=0,Flank=0,Level=0;
 FTransform Last=FTransform::Identity;
 bool Seen=false;
};
struct FPod {
 FVector Home,Guide,Course,Mean;
 double Age=0,Azimuth=0,Decision=0,Pitch=0,Target=0,Tempo=1;
 double Radius=12,Speed=1,Spacing=1;
 FRandomStream Random;
 int Kind=0;
 TArray<FSwimmer> Fish;
};
struct FFishPatch {
 FIntPoint Key{MAX_int32,MAX_int32};
 TArray<FPod> Pods;
 TArray<float> Bed;
 void Begin(FIntPoint cell,const TArray<FVector>& reef);
 int Spawn(FVector center,int kind,int count,double length,int seed,double yaw=100.);
};
struct FFishOcean;
