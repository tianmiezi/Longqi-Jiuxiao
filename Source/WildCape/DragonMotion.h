#pragma once
#include "CoreMinimal.h"

namespace Eastern {
// Player gestures are independent of locomotion. A greeting never forces a
// swimming or coiled dragon into the air. A leap may take off on its push.
enum class EGesture : uint8 {None,Look,Leap,Roll,Call,Return};
struct FRequest {EGesture Kind=EGesture::None; double Side=1.;};
struct FBodyCue {
 double Look=0.,Chin=0.,Gather=0.,Reach=0.,Roll=0.,Load=0.,Lift=0.,Turn=0.;
 double Charge=0.,Drive=0.;
 double Twist=0.,Paddle=0.,Flare=0.,Breathe=0.,Lunge=0.,Snap=0.,Paw=0.,Settle=0.;
};
struct FPerformance {
 static constexpr int Count=192;
 static constexpr double Interval=1./120.;
 FBodyCue Trail[Count]{},Live{};
 int Cursor=0;
 double Remainder=0.;
 FRequest Queue[3]{};
 int Queued=0,Started=0;
 EGesture Last=EGesture::None;
 double RestTime=0.,RestWeight=0.;
 double Gate=0.,LastTurn=0.;
 double LookT=20.,CallT=20.,JumpT=20.,SpinT=20.,ReturnT=20.,LaunchT=20.;
 double SpinTurns=1.,SpinRate=1.;
 double SpinBase=0.,SpinSide=1.,PitchDrive=0.,Thrust=0.,Jaw=0.,Blink=0.;
 double VLook=0.,VChin=0.,VJaw=0.,VTurn=0.,VLift=0.,VLoad=0.;
 double LookSign=1.,PoseYaw=0.,PosePitch=0.,PrevYaw=0.,PrevPitch=0.,Whisker=0.,Droop=0.;
 double Brake=0.,Shore=0.,Crouch=0.,LastSurge=0.,Coast=0.,GroundLoad=0.;
 bool OnLand=false,Pushed=true,HasSpin=false,FromWater=false;
 void Record(double dt);
 FBodyCue Read(double seconds)const;
};
}
