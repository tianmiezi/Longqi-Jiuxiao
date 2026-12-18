#include "Cape.h"
#include "FlightPaths.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Engine/GameViewportClient.h"
#include "ImageUtils.h"

// Short, independently staged manoeuvres, controlled by actual key events.
// Routes 0/1/2 remain uninterrupted trips from the regular launch point.
namespace {
constexpr int TakeFrames=420,TakeStart=45;
constexpr double Altitudes[]={3900.,25400.,95000.,220000.,6400000.,19000000.,25400000.};
}

// Three normal-input flights. 0: boost, select an island and dive,
// 1: drop onto the track below, 2: climb to the outer viewing distance.
void AExplorer::TransitInputs(APlayerController* pc){
    auto press=[pc](FKey key,bool down){
        pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,down?IE_Pressed:IE_Released,down?1.f:0.f));
    };
    auto& dragon=*Spirit;
    if(Frame==1&&TransitFilm&&FParse::Param(FCommandLine::Get(),TEXT("ChainReel"))){
        // Only for the offscreen recorder. Keep the game viewport and
        // ordinary PNG screenshots completely independent of this path.
        UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
            [this](int32 w,int32 h,const TArray<FColor>& colors){
                TArray64<uint8> data;
                const FString file=FPaths::ChangeExtension(FScreenshotRequest::GetFilename(),TEXT("jpg"));
                if(colors.Num()!=w*h||!FImageUtils::CompressImage(data,TEXT("jpg"),FImageView(colors.GetData(),w,h),97)
                   ||!FFileHelper::SaveArrayToFile(data,*file)){
                    if(++BadKeys<4)UE_LOG(LogTemp,Warning,TEXT("TRANSIT_FAIL write frame %s"),*file);
                }
            });
    }
#include "FlightTakes.inl"
#include "IsleTripInputs.inl"
    if(TransitRoute==18){
       const bool gorge=Frame>862;
       const int tick=Frame-1-(gorge?862:0);
       if(!tick){LapStep=gorge?1:0;LapTime=Frame;ParkStart(gorge?1:2);}
       if(tick==5||tick==(gorge?668:858)){
          press(EKeys::W,tick==5);press(EKeys::LeftShift,tick==5);
       }
       if(tick==(gorge?332:270))press(EKeys::MouseScrollUp,true);
       if(tick==(gorge?333:271))press(EKeys::MouseScrollUp,false);
       if(tick==(gorge?410:528))press(EKeys::MouseScrollDown,true);
       if(tick==(gorge?411:529))press(EKeys::MouseScrollDown,false);
       return;
    }
    if(TransitRoute==17){
       // Speed cues and signed turns. All 12 runs use normal controller input.
       constexpr double levels[]={76.,145.,-12.,-41.,-100.,-200.,-12.,3500.,6000.,10000.,15000.,25000.};
       const int leg=(Frame-1)/210,tick=(Frame-1)%210;
       if(!tick){
          LapStep=leg;LapTime=Frame;GotoView(4);
          const double z=levels[leg];
          dragon.Place({z<0.?18800.:18000.,-1000.,FMath::Max(30.,z)},0.,0.);
          if(z<0.){
             dragon.Travel(Eastern::ETravel::Dive);
             dragon.Swim=dragon.Sub=1.;dragon.Head.Z=z;
             dragon.SeekingDepth=false;dragon.DiveDepth=-z;
             dragon.Desired=dragon.Speed=34.;
          }
          dragon.Prime();dragon.Cut(0);
       }
       auto keyAt=[&](FKey k,int first,int last){
          if(tick==first)press(k,true);
          if(tick==last)press(k,false);
       };
       keyAt(EKeys::MouseScrollUp,4,5);
       keyAt(EKeys::W,leg?8:33,leg?203:147);
       keyAt(EKeys::LeftShift,leg?8:92,leg?203:147);
       if(!leg)keyAt(EKeys::LeftControl,151,195);
       if(leg==1){
          keyAt(EKeys::D,40,85);keyAt(EKeys::A,118,163);
          keyAt(EKeys::D,181,184); // light correction after the two sustained bends
       }
       if(leg==6){
          keyAt(EKeys::X,51,97);keyAt(EKeys::E,111,200);
       }
       return;
    }
    if(TransitRoute==16){
       // Continuous low, high and banked lines share the same throttle
       // and physical key events. Only the setup between legs is a cut.
       constexpr double heights[]={42.,420.,1000.,2200.,3500.,145.,122.,70.,4125.};
       const int leg=(Frame-1)/240,tick=(Frame-1)%240;
       if(!tick){
          LapStep=leg;LapTime=Frame;
          GotoView(4);
          if(leg==8)dragon.Place({-7800.,-7200.,heights[leg]},0.,0.);
          else dragon.Place({18000.,-1000.,heights[leg]},0.,0.);
          dragon.Cut(0);
       }
       auto keyAt=[&](FKey k,int first,int last){
          if(tick==first)press(k,true);
          if(tick==last)press(k,false);
       };
       if(leg!=6)keyAt(EKeys::MouseScrollUp,4,5);
       keyAt(EKeys::W,8,234);keyAt(EKeys::LeftShift,8,234);
       if(leg==5){keyAt(EKeys::D,71,112);keyAt(EKeys::A,146,188);}
       if(leg==7){keyAt(EKeys::E,55,89);keyAt(EKeys::X,159,196);}
       return;
    }
    if(TransitRoute==15){
       using M=Eastern::ETravel;
       constexpr int times[]={0,166,332,498,628,1168,1338,1508,1658,1828};
       int leg=0;
       while(leg<8&&Frame>times[leg+1])++leg;
       const int tick=Frame-1-times[leg];
       if(tick==0){
          LapStep=leg;LapTime=Frame;
          GotoView(leg<3||leg>=5?4:3);
          dragon.Place({18000.,-1000.,120.},0.);
          if(leg<2||leg==5||leg==6){
             const bool surface=leg==0;
             const double z=surface?1.14:leg==1?-41.:leg==5?-137.:-112.;
             if(leg>=5)dragon.Place({19000.,-4000.,30.},leg==5?-4.:14.);
             dragon.Travel(surface?M::Swim:M::Dive);
             dragon.Swim=1.;dragon.Sub=surface?0.:1.;dragon.Head.Z=z;
             dragon.SeekingDepth=false;dragon.DiveDepth=-z;
             dragon.Desired=dragon.Speed=leg>=5?7.:34.;
          }else if(leg==3||leg==4)dragon.Place({-5400.,5400.,1970.},-21.,0.);
          else if(leg==7)LongqiStop(11);
          else if(leg==8)Trailhead(3);
          dragon.Prime();dragon.Cut(0);
       }
       auto pulse=[&](FKey key,int at){if(tick==at)press(key,true);if(tick==at+1)press(key,false);};
       if(leg<3){
          if(tick==6||tick==158){press(EKeys::W,tick==6);press(EKeys::LeftShift,tick==6);}
          if(leg<2){if(tick==26)press(EKeys::T,true);if(tick==69)press(EKeys::T,false);}
       }
       if(leg==3||leg==4){
          if(tick==22)press(EKeys::T,true);
          if(tick==(leg==3?36:175))press(EKeys::T,false);
       }
       if(leg==5&&tick==1){press(EKeys::LeftAlt,true);press(EKeys::Nine,true);}
       if(leg==5&&tick==2){press(EKeys::Nine,false);press(EKeys::LeftAlt,false);}
       if(leg==5) {if(tick==82)press(EKeys::Q,true);if(tick==123)press(EKeys::Q,false);}
       if(leg==6){if(tick==45)press(EKeys::E,true);if(tick==84)press(EKeys::E,false);}
       if(leg==7){if(tick==11)press(EKeys::W,true);if(tick==25)press(EKeys::W,false);}
       if(leg==8){if(tick==44)press(EKeys::D,true);if(tick==54)press(EKeys::D,false);}
       if(leg==3||leg==4||leg==5||leg==7||leg==8)pulse(EKeys::MouseScrollUp,8);
       return;
    }
    if(TransitRoute==14){
       // Switch via the same controller path as the player's wheel.
       const int leg=(Frame-1)/204,tick=(Frame-1)%204;
       if(!tick){
          LapStep=leg;LapTime=Frame;
          if(!leg)Trailhead(3);
          if(leg==1)LongqiStop(10);
          if(leg==2)LongqiStop(7);
          if(leg==3)LongqiStop(11);
          if(leg==4)Trailhead(5);
          if(leg==5){
             GotoView(10);
             dragon.Place({-4890.,6010.,1040.},8.,-17.);
             dragon.Speed=dragon.Desired=52.;dragon.Prime();dragon.Cut(0);
          }
       }
       auto pulse=[&](FKey key,int when){if(tick==when)press(key,true);if(tick==when+1)press(key,false);};
       for(int i=0;i<8;i++)pulse(EKeys::MouseScrollDown,3+i*4);
       pulse(leg==4?EKeys::C:EKeys::MouseScrollUp,65);
       if(leg!=4)pulse(EKeys::MouseScrollUp,97);
       pulse(leg==4?EKeys::C:EKeys::MouseScrollDown,143);
       for(int i=0;i<5;i++)pulse(EKeys::MouseScrollDown,154+i*5);
       if(leg<=1||leg==4){
          if(tick==36)press(EKeys::D,true);
          if(tick==44)press(EKeys::D,false);
          if(tick==77)press(EKeys::A,true);
          if(tick==92)press(EKeys::A,false);
          if(tick==119)press(EKeys::D,true);
          if(tick==126)press(EKeys::D,false);
       }
       if(leg==1||leg==3||leg==4){
          if(tick==31)press(EKeys::W,true);
          if(tick==46)press(EKeys::W,false);
       }
       if(leg==2){pulse(EKeys::B,80);pulse(EKeys::B,121);}
       if(!leg||leg==5){
          if(tick==100)press(EKeys::RightMouseButton,true);
          if(tick==124)press(EKeys::RightMouseButton,false);
          if(tick>101&&tick<119)pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,11.f,1));
       }
       if(leg==4){
          if(tick==86)press(EKeys::LeftShift,true);
          if(tick==124)press(EKeys::E,true);
          if(tick==160){press(EKeys::E,false);press(EKeys::LeftShift,false);}
       }
       return;
    }
    if(TransitRoute==13){
        constexpr int frames=216;
        // Simulated key events are read by AExplorer on the following tick.
        // Queue each bookmark before the cut, including the first on frame 1.
        if(Frame==1){press(EKeys::LeftShift,true);press(EKeys::F11,true);return;}
        const int band=(Frame-2)/frames,tick=(Frame-2)%frames;
        // Use the public rider shortcuts. The last two starts cross the
        // untouched forest independently of the authored corridors.
        const FKey keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
        if(tick==frames-1&&band<7){press(EKeys::LeftAlt,true);press(keys[band+1],true);}
        if(tick==0){
           LapStep=band;LapTime=Frame;
           if(band>=8){
              GotoView(band==8?10:4);
              const FVector pos=band==8?FVector(-4900,6000,718.):FVector(14200,-2240,119.);
              dragon.Place(pos,0.,band==8?0.:-2.);
              dragon.Speed=dragon.Desired=29.;dragon.Prime();dragon.Cut(0);
           }
        }
        if(band==0){
           if(tick==3)press(EKeys::F11,false);
           if(tick==16)press(EKeys::LeftShift,false);
        }else if(tick==2&&band<8){
           press(keys[band],false);press(EKeys::LeftAlt,false);
        }
        if(tick==36)press(EKeys::W,true);
        if(tick==46)press(EKeys::W,false);
        if(band==0||band==3||band==5||band==8||band==9){
           if(tick==73)press(EKeys::D,true);
           if(tick==79)press(EKeys::D,false);
           if(tick==113)press(EKeys::A,true);
           if(tick==125)press(EKeys::A,false);
           if(tick==161)press(EKeys::D,true);
           if(tick==167)press(EKeys::D,false);
        }
        if(band==2||band==7){
           if(tick==72)press(band==7?EKeys::D:EKeys::A,true);
           if(tick==82)press(band==7?EKeys::D:EKeys::A,false);
        }
        return;
    }
    if(TransitRoute==12){
        // Reverse leg also starts in live flight, with a straight approach
        // from outside and no override to steering or the spring arm.
        if(Frame==1||Frame==245){
           LapStep=Frame==1?0:1;LapTime=Frame;
           if(LapStep==0)LongqiStop(11);
           else{
              GotoView(3);
              dragon.Place({6681.,1141.,325.},179.9,-.18);
              dragon.Speed=dragon.Desired=28.;dragon.Prime();dragon.Cut(0);
           }
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("CaveEyes"))){
           const int tick=Frame-LapTime;
           if(tick==8&&!dragon.PilotEyes)press(EKeys::MouseScrollUp,true);
           if(tick==9)press(EKeys::MouseScrollUp,false);
        }
        if(Frame==48)press(EKeys::W,true);
        if(Frame==65)press(EKeys::W,false);
        return;
    }
    if(TransitRoute==11){
        // Swim out of both the original headrace and the hanging pool.
        const int site=(Frame-1)/239;
        if(site<2&&(Frame-1)%239==0){
            LapStep=site;LapTime=Frame;
            GotoView(3);
            const FVector p=site?FVector(6394.,1137.,480.):FVector(6170.,1172.,522.);
            dragon.Place(p,0.,0.);dragon.Travel(Eastern::ETravel::Swim);
            dragon.Head.Z=Cape::LQ::Datum(p)+1.14;
            dragon.Swim=1.;dragon.Speed=dragon.Desired=17.;dragon.Prime();dragon.Cut(0);
        }
        return;
    }
    if(TransitRoute==10){
        // Timed entries, then ordinary steering integration. No position
        // correction or camera override between the cuts.
        const int band=(Frame-1)/168,tick=(Frame-1)%168;
        if(!tick&&band<6){
           LapStep=band;LapTime=Frame;
           if(band==0||band==1)LongqiStop(10+band);
           else{
              GotoView(3);
              struct FLine{FVector from; double yaw,pitch,rate;int view;};
              const FLine path[]={
                 {{6374.,1140.,557.},3.,-14.,79.,0},
                 {{7162.,1250.,174.},-169.,1.,44.,0},
                 {{7340.,1693.,880.},-148.,-28.,87.,1},
                 {{7140.,1466.,193.5},-175.2,0.,26.,0}};
              const auto& q=path[band-2];
              dragon.Place(q.from,q.yaw,q.pitch);dragon.Speed=dragon.Desired=q.rate;
              dragon.Prime();dragon.Cut(q.view);
           }
        }
        if(band==1&&tick==15)press(EKeys::W,true);
        if(band==1&&tick==35)press(EKeys::W,false);
        if(band==2&&tick==49)press(EKeys::X,true);
        if(band==2&&tick==114)press(EKeys::X,false);
        if(band==0&&tick==138)press(EKeys::E,true);
        if(band==0&&tick==158)press(EKeys::E,false);
        if(band==3&&tick==99)press(EKeys::E,true);
        if(band==3&&tick==150)press(EKeys::E,false);
        return;
    }
    // A contact sheet of true game viewpoints on the lit and dark sides.
    if(TransitRoute==6){
        if(Frame<TakeStart)return;
        struct FCelestialView {double H,Yaw,Pitch,Lon,Lat;int View;};
        const FCelestialView shots[]={
            {25400,18,0,0,28,0},{104000,-110,0,0,28,0},{162000,36,0,0,28,0},
            {430000,31,0,0,28,0},{5200000,71,0,0,28,1},{17700000,18,0,0,28,1},
            {28800000,241,0,-43,32,1},{49500000,107,0,-69,10,1},
            {720000,87,0,-83,43,2},{165000,52,-26,-76,39,0},{43000,-67,-16,-83,43,0},
            {6200000,205,0,109,-28,1},{13400000,317,0,158,32,1},
            {15300000,18,52,0,28,0},{2600000,220,68,-22,28,0},
            {45000,32,-72,0,28,0},{162000,-58,0,0,28,1},{1070000,-110,27,0,28,0},
            {6300000,64,0,74,18,1},{1200000,277,0,-142,3,2},
            {460000,112,0,-115.16,52.56,2},{65000,92,-22,-115.38,52.42,0},
            {330000,33,-43,-109.16,36.03,0},{153000,28,-52,-48.69,52.1,0},
            {201000,105,-16,-80.58,30.91,0},{186000,0,0,-78.8,41.3,2}
        };
        const int t=(Frame-TakeStart)%36;
        const int j=(Frame-TakeStart)/36;
        if(j>=UE_ARRAY_COUNT(shots))return;
        if(t==0){
            auto s=shots[j];LapStep=j+1;LapTime=Frame;
            dragon.Place({2370.,0.,s.H},s.Yaw,s.Pitch);
            dragon.Cut(s.View);dragon.Desired=dragon.Speed=38.;
            const double a=FMath::DegreesToRadians(s.Lon),p=FMath::DegreesToRadians(s.Lat);
            const FVector e(1.,0.,0.),pole(0.,-.882947593,.469471563),zero(0.,.469471563,.882947593);
            const FVector n=(zero*FMath::Cos(a)*FMath::Cos(p)+e*FMath::Sin(a)*FMath::Cos(p)+pole*FMath::Sin(p)).GetSafeNormal();
            auto& sky=dragon.SpacePath;
            sky.RadiusVector=n*(Cape::WorldRadius+s.H);
            sky.Basis=FQuat::FindBetweenNormals(FVector::UpVector,n);
        }
        return;
    }
    if(TransitRoute==9){
        // No Place or Cut. Exercise the new playable launch shortcut itself.
        if(Frame==1){LapStep=1;LapTime=Frame;}
        if(Frame==101)press(EKeys::E,true);
        if(Frame==228)press(EKeys::E,false);
        if(Frame==307)press(EKeys::C,true);
        if(Frame==310)press(EKeys::C,false);
        if(Frame==485)press(EKeys::C,true);
        if(Frame==488)press(EKeys::C,false);
        if(Frame==584)press(EKeys::C,true);
        if(Frame==587)press(EKeys::C,false);
        return;
    }
    if(TransitRoute==8){
        // Real mouse climb and manual descent over the snowfields; no
        // island should be captured in the absence of a return command.
        if(Frame<TakeStart)return;
        const int t=Frame-TakeStart;
        if(t==0){
            dragon.Place({2370.,0.,49000.},47.);
            dragon.Speed=dragon.Desired=96.;
            dragon.Cut(0);LapStep=1;LapTime=Frame;
            auto& sky=dragon.SpacePath;
            const FVector snow=FVector(-.5508,-.823,.139).GetSafeNormal();
            sky.RadiusVector=snow*(Cape::WorldRadius+dragon.Head.Z);
            sky.Basis=FQuat::FindBetweenNormals(FVector::UpVector,snow);
            press(EKeys::LeftShift,true);
        }
        if(t>=10&&t<40)pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,-14.f,1));
        if(t==1190)press(EKeys::SpaceBar,true);
        if(t==1193)press(EKeys::SpaceBar,false);
        if(t==1290)press(EKeys::E,true);
        if(t==1910){press(EKeys::E,false);press(EKeys::LeftShift,false);}
        return;
    }
    if(TransitRoute==7){
        if(Frame<TakeStart)return;
        const int t=Frame-TakeStart;
        auto held=[&](FKey key,int start,int end){
            if(t==start)press(key,true);
            if(t==end)press(key,false);
        };
        auto axis=[&](FKey key,float value){
            pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Axis,value,1));
        };
        if(t==0){
            dragon.Place({2370.,0.,18200000.},18.);
            dragon.Speed=dragon.Desired=96.;
            dragon.Cut(0);LapStep=1;LapTime=Frame;
        }
        held(EKeys::LeftShift,2,940);
        held(EKeys::E,52,216);
        held(EKeys::D,247,298);
        held(EKeys::RightMouseButton,353,494);
        if(t>=358&&t<400)axis(EKeys::MouseY,-13.f);
        if(t>=373&&t<389)axis(EKeys::MouseX,23.f);
        held(EKeys::X,448,628);
        held(EKeys::RightMouseButton,698,799);
        if(t>=709&&t<732)axis(EKeys::MouseY,18.f);
        held(EKeys::W,758,917);
        held(EKeys::SpaceBar,901,904);
        return;
    }
    if(TransitRoute==4){
        if(Frame==TakeStart){
            dragon.Place({2370.,0.,6400000.},18.);
            dragon.Speed=dragon.Desired=96.;
            press(EKeys::W,true);press(EKeys::LeftShift,true);LapStep=1;LapTime=Frame;
        }
        return;
    }
    if(TransitRoute==5){
        const double z=dragon.Head.Z;
        if(Frame==50){
            TransitStart=dragon.Head;
            press(EKeys::E,true);press(EKeys::LeftShift,true);LapStep=1;
        }
        if(LapStep==1&&z>54000.){press(EKeys::W,true);LapStep=2;LapTime=Frame;}
        if(LapStep==2&&z>142000.){press(EKeys::E,false);LapStep=3;LapTime=Frame;}
        if(LapStep==3){
            const int n=Frame-LapTime;
            if(n==264)press(EKeys::D,true);
            if(n==342)press(EKeys::D,false);
            if(n==397)press(EKeys::A,true);
            if(n==467)press(EKeys::A,false);
            if(n==518)press(EKeys::LeftAlt,true);
            if(n==519)press(EKeys::Six,true);
            if(n==521)press(EKeys::Six,false);
            if(n==522)press(EKeys::LeftAlt,false);
            if(n==540){press(EKeys::W,false);press(EKeys::X,true);LapStep=4;LapTime=Frame;}
        }
        if(LapStep==4&&z<2400.){press(EKeys::X,false);press(EKeys::LeftShift,false);LapStep=5;LapTime=Frame;}
        return;
    }
    if(TransitRoute==3){
        if(Frame<TakeStart)return;
        const int n=(Frame-TakeStart)/TakeFrames, t=(Frame-TakeStart)%TakeFrames;
        if(n>=UE_ARRAY_COUNT(Altitudes))return;
        LapStep=n+1;
        LapTime=Frame-t;
        if(t==0){
            dragon.Place(FVector(-4200.,-1850.,Altitudes[n]),18.);
            dragon.Speed=dragon.Desired=96.;
            press(EKeys::W,true);
        }
        auto hold=[&](FKey k,int a,int b){
            if(t==a)press(k,true);
            if(t==b)press(k,false);
        };
        if(n<=2||n==6){
            if(n>0)hold(EKeys::LeftShift,1,403);
            hold(EKeys::E,46,164);
            hold(EKeys::X,233,351);
            if(n==0){
                hold(EKeys::E,270,300); // direct reversal with X released below
                if(t==270)press(EKeys::X,false);
                if(t==300)press(EKeys::X,true);
            }
        }else{
            hold(EKeys::LeftShift,1,391);
            hold(EKeys::D,72,147);
            hold(EKeys::A,229,339);
        }
        if(t==403)press(EKeys::W,false);
        return;
    }
    double h=dragon.Head.Z;
    if(Frame==50){
        press(EKeys::E,true);press(EKeys::LeftShift,true);LapStep=1;
        TransitStart=dragon.Head;
    }
    const double peak=TransitRoute==2?50500000.:TransitRoute==1?110000.:211000.;
    if(LapStep==1&&h>=peak){
        press(EKeys::E,false);press(EKeys::LeftShift,false);
        LapStep=2;LapTime=Frame;
    }
    if(LapStep==2){
        const int t=Frame-LapTime;
        if(TransitRoute==2){
            if(t==88||t==154)press(EKeys::C,true);
            if(t==91||t==157)press(EKeys::C,false);
        }else{
            if(t==27){
                press(EKeys::W,true);
                if(TransitRoute==0)press(EKeys::LeftShift,true);
            }
            if(TransitRoute==0){
                if(t==130)press(EKeys::LeftAlt,true);
                if(t==131)press(EKeys::Six,true);
                if(t==133)press(EKeys::Six,false);
                if(t==134)press(EKeys::LeftAlt,false);
            }
        }
        if(t==(TransitRoute==2?165:TransitRoute==1?131:176)){
            press(EKeys::W,false);press(EKeys::LeftShift,true);
            press(EKeys::X,true);LapStep=3;LapTime=Frame;
        }
    }
    if(LapStep==3&&h<2400.){
        press(EKeys::X,false);press(EKeys::LeftShift,false);
        LapStep=4;LapTime=Frame;
    }
}

void AExplorer::TransitReadout(){
    if(TransitRoute==13&&Frame==1)return;
    const bool firstSample=Frame==(TransitRoute==13?2:1);
    auto& dragon=*Spirit;
    const FVector at=Loong->GetComponentLocation()*.01;
    const FVector camera=Lens->GetComponentLocation()*.01;
    const FVector centre(2370.,0.,-Cape::WorldRadius);
    const double h=dragon.Head.Z;
    const auto& path=dragon.SpacePath;
    const double speed=path.Rate*(Cape::WorldRadius+h);
    const double displacement=(at-LastWorld).Size();
    auto test=[this](bool ok,const TCHAR* text){
        if(!ok&&++BadKeys<=5)UE_LOG(LogTemp,Warning,TEXT("TRANSIT_FAIL %d %s"),Frame,text);
    };
    test(Riding&&!at.ContainsNaN()&&!camera.ContainsNaN()&&(at-camera).Size()<232.,TEXT("camera"));
    test(h<=Cape::FlightCeiling+.01,TEXT("ceiling"));
    if(h>33000.)test(FMath::Abs((at-centre).Size()-(Cape::WorldRadius+h))<.04,TEXT("projection"));
    const int take=Frame-LapTime;
    const bool sequence=TransitRoute==3;
    if(firstSample)FlightSamples=TEXT("frame,stage,take,height,x,y,z,vz,along,speed,yaw,pitch,eye_x,eye_y,eye_z,forward_x,forward_y,forward_z,up_x,up_y,up_z,fov,sun_x,sun_y,sun_z,moon_x,moon_y,moon_z,returning,arc,film,orbit,warp,coast,insertion,orbital_speed,gravity_turn\n");
    const FVector front=Lens->GetForwardVector(),up=Lens->GetUpVector();
    FlightSamples+=FString::Printf(TEXT("%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.5f,%.8f,%.8f,%.8f,%.6f,%.6f,%.6f,%d,%.12f,%d,%d,%.9f,%.5f,%.5f,%.6f,%.5f\n"),
        Frame,LapStep,take,h,at.X,at.Y,at.Z,dragon.VelocityZ,speed,dragon.Speed,dragon.Yaw,dragon.Tilt,
        camera.X,camera.Y,camera.Z,front.X,front.Y,front.Z,up.X,up.Y,up.Z,Lens->FieldOfView,
        SpaceSun.X,SpaceSun.Y,SpaceSun.Z,MoonKm.X,MoonKm.Y,MoonKm.Z,int(path.Returning),path.Arc,FilmFrame,int(path.FreeOrbit),path.TimeScale,path.CoastTime,path.Insertion,path.Kepler.Size(),dragon.GravityTurn);
    // Probe the actual deformed skeleton, independently of the travel vector.
    if(sequence || TransitRoute==5 || TransitRoute==7 || TransitRoute==10 || TransitRoute==12 || TransitRoute==13 || TransitRoute==14 || TransitRoute==15){
        if(firstSample){
            SpineSamples=TEXT("frame,stage,take,length,min_gap,eye_to_head");
            for(int j:{0,96,224,352,480,568})
                SpineSamples+=FString::Printf(TEXT(",pitch%d,angle%d,x%d,y%d,z%d"),j,j,j,j,j);
            SpineSamples+=TEXT("\n");
        }
        const auto& j=dragon.Joints;
        if(j.Num()>dragon.Links){
            double length=0.,gap=9999.;
            for(int k=1;k<=dragon.Links;++k)length+=(j[k].P-j[k-1].P).Size();
            for(int k=128;k<=dragon.Links;k+=8)
                for(int l=0;l<=k-128;l+=8)gap=FMath::Min(gap,(j[k].P-j[l].P).Size());
            SpineSamples+=FString::Printf(TEXT("%d,%d,%d,%.6f,%.5f,%.5f"),Frame,LapStep,take,length,gap,(at-camera).Size());
            for(int k:{0,96,224,352,480,568}){
                const FVector v=k?(j[k-16].P-j[k+16].P):j[0].F;
                const FVector a=dragon.Follow(FMath::Max(0.,dragon.ArcAt(k*.125)-1.)).P-dragon.Follow(dragon.ArcAt(k*.125)+1.).P;
                SpineSamples+=FString::Printf(TEXT(",%.5f,%.5f,%.5f,%.5f,%.5f"),v.Rotation().Pitch,a.Rotation().Pitch,j[k].P.X,j[k].P.Y,j[k].P.Z);
            }
            SpineSamples+=TEXT("\n");
        }
    }
    auto save=[&](){
        if(!SpineSamples.IsEmpty()){
            const FString joints=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Joints-%d.csv"),TransitRoute);
            test(FFileHelper::SaveStringToFile(SpineSamples,*joints,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("spine telemetry"));
        }
        const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Track-%d.csv"),TransitRoute);
        test(FFileHelper::SaveStringToFile(FlightSamples,*file,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("telemetry"));
    };
#include "FlightMeasures.inl"
#include "IsleTripReadout.inl"
    if(TransitRoute==18){
       double bottom=0.,roof=0.;
       const bool gate=Cape::LQ::Icefield::Span(at.X,at.Y,bottom,roof);
       const double ground=Cape::Height(at.X,at.Y);
       const double clearance=h-ground;
       const double headroom=gate?bottom-h:1000.;
       test(dragon.Mode==Eastern::ETravel::Air&&clearance>3.6,TEXT("ground contact"));
       if(gate)test(headroom>20.,TEXT("bridge hit"));
       double body=9999.,lid=9999.;
       for(int k=0;k<dragon.Joints.Num();k+=9){
          const FVector part=at+dragon.Joints[k].P;
          body=FMath::Min(body,part.Z-Cape::Height(part.X,part.Y));
          if(Cape::LQ::Icefield::Span(part.X,part.Y,bottom,roof))lid=FMath::Min(lid,bottom-part.Z);
       }
       test(body>1.2&&lid>12.,TEXT("body clearance"));
       if(firstSample)SpineSamples=TEXT("frame,stage,take,floor,clearance,ceiling_gap,spine_floor,spine_roof,bank\n");
       SpineSamples+=FString::Printf(TEXT("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n"),Frame,LapStep,take,ground,clearance,headroom,body,lid,dragon.TurnRate);
       if(take%150==0)UE_LOG(LogTemp,Display,TEXT("PARK_RIDE %d t=%d x=%.1f y=%.1f z=%.1f gap=%.1f rate=%.1f"),LapStep,take,at.X,at.Y,h,clearance,dragon.Speed);
       const bool record=LapStep?(take>=53&&take<640):((take>=32&&take<224)||(take>=310&&take<503)||(take>=670&&take<780));
       if(TransitFilm?record:take==116){
          const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Park-%d-%04d.png"),LapStep,take);
          FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
          FilmFrame++;
       }
       if(Frame==1532){
          save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=18 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
       return;
    }
    if(TransitRoute==17){
       // Project deformed muzzle and whisker vertices through the live lens.
       // Compare framing independently of the spring and speed commands.
       const auto& layer=dragon.Scales;
       const FVector right=Lens->GetRightVector();
       const double half=FMath::Tan(FMath::DegreesToRadians(.5*double(Lens->FieldOfView)));
       double nose=0.,left=0.,starboard=0.;
       for(int i=0;i<layer.Bind.Num();i++){
          const auto& bind=layer.Bind[i];
          const bool whisker=bind.Control==dragon.LongWhisker;
          if(!whisker&&(bind.Distance!=0.f||bind.Local.X<2.6f||bind.Control!=0))continue;
          const FVector v=at-camera+layer.Position[i]*.01;
          const double dist=v|front;
          if(dist<.02||FMath::Abs(v|right)>dist*half)continue;
          const double top=.5+.5*(v|up)/(dist*half*(9./16.));
          if(top>1.)continue;
          double& extent=whisker?(bind.Local.Y>0.?starboard:left):nose;
          extent=FMath::Max(top,extent);
       }
       if(take>12){
          test(dragon.PilotEyes,TEXT("cockpit selected"));
          test(nose<.17,TEXT("nose above safe area"));
          if(FMath::Abs(dragon.TurnRate)<2.)test(left==0.&&starboard==0.,TEXT("whisker at rest"));
       }
       if(firstSample)SpineSamples=TEXT("frame,stage,take,yaw_rate,sight_speed,nose,left,right,left_lift,right_lift,floor\n");
       SpineSamples+=FString::Printf(TEXT("%d,%d,%d,%.6f,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.3f\n"),
           Frame,LapStep,take,dragon.TurnRate,dragon.SightSpeed,nose,left,starboard,
           dragon.Feelers[0].Lift,dragon.Feelers[1].Lift,double(Cape::Height(at.X,at.Y)));
       if(take==190)UE_LOG(LogTemp,Display,TEXT("TRIM leg=%d z=%.2f speed=%.2f nose=%.4f"),LapStep,h,dragon.SightSpeed,nose);
       const bool movie=TransitFilm&&(LapStep==0||LapStep==1||LapStep==6||LapStep==7)&&(take>=16&&take<202);
       if(movie||(!TransitFilm&&(take==27||take==61||take==136||take==190))){
          const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Trim-%d-%03d.png"),LapStep,take);
          FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
          ++FilmFrame;
       }
       if(Frame==2520){
          save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=17 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
       return;
    }
    if(TransitRoute==16){
       if(take>11)test(dragon.PilotEyes==(LapStep!=6),TEXT("flight view selection"));
       if(LapStep==8&&take%6==0)UE_LOG(LogTemp,Display,TEXT("RIDGE t=%d x=%.1f z=%.1f floor=%.1f speed=%.2f gain=%.3f"),take,at.X,h,double(dragon.Ground(at.X,at.Y,false)),dragon.Speed,dragon.ClearanceGain);
       if(take==225)UE_LOG(LogTemp,Display,TEXT("LINE leg=%d z=%.2f speed=%.2f gain=%.3f"),LapStep,h,dragon.Speed,dragon.ClearanceGain);
       const bool movie=TransitFilm&&(LapStep==0||LapStep==3||LapStep>=5)&&(take>=27&&take<233);
       if(movie||(!TransitFilm&&take==135)){
          const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Line-%d-%03d.png"),LapStep,take);
          FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
          FilmFrame++;
       }
       if(Frame==2160){
          save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=16 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
       return;
    }
    if(TransitRoute==15){
       const int leg=LapStep;
       auto& s=dragon.Storm;
       if(leg<2)test(!s.Busy()&&s.Age==0.,TEXT("T disabled in water"));
       if(leg<=2&&take==151){
          const double goal=leg==0?210.:leg==1?128.23:180.;
          test(FMath::Abs(dragon.Speed-goal)<4.,TEXT("wrong speed order"));
       }
       if((leg==3||leg==4)&&take==(leg==3?101:335)){
          test(dragon.Act.HasSpin&&dragon.Act.SpinTurns==(leg==3?1.:2.),TEXT("wrong dash roll count"));
       }
       if(leg==4&&take==523)test((dragon.Head-s.Launch).Size()>8450.,TEXT("charged range"));
       if(take%30==17 || (leg<=2&&take==151)|| (leg==4&&take==523)){
          UE_LOG(LogTemp,Display,TEXT("TORRENT leg=%d t=%d speed=%.2f z=%.2f floor=%.2f held=%.2f roll=%.1f span=%.1f"),
             leg,take,dragon.Speed,h,Cape::Height(at.X,at.Y),s.Age,dragon.Act.Live.Roll,(dragon.Head-s.Launch).Size());
       }
       const bool sample=take==37||take==61||take==94||take==126||take==149||
             (leg==4&&(take==196||take==222||take==239||take==254||take==270||take==296||take==341||take==519));
       const bool movie=TransitFilm&&((leg==0||leg==1||leg>=5)?(take>=21&&take<=145):
                         leg==3?(take>=16&&take<127):leg==4?(take>=126&&take<347):false);
       if(TransitFilm?movie:sample){
          const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Torrent-%02d-%03d.png"),leg,take);
          FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);++FilmFrame;
       }
       if(Frame==1828){
          save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=15 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
       return;
    }
    if(TransitRoute==14){
       const double range=(at-camera).Size();
       test(dragon.View==0&&range<15.65,TEXT("shoulder range"));
       if(take>=68&&take<143)test(dragon.PilotEyes&&range<4.,TEXT("eye position"));
       if(take<65||take>146)test(!dragon.PilotEyes,TEXT("back to shoulder"));
       const bool sample=take==54||take==71||take==95||take==115||take==137||take==169||take==198;
       const bool film=TransitFilm&&(LapStep<2||LapStep==3||LapStep==4);
       if(sample){
          UE_LOG(LogTemp,Display,TEXT("REACH_CHECK leg=%d tick=%d eyes=%d dist=%.3f fov=%.2f alt=%.2f patches=%d/%d/%d"),
            LapStep,take,dragon.PilotEyes,range,Lens->FieldOfView,h,GroundTiles.Num(),HerbTiles.Num(),RidgeTiles.Num());
       }
       if(film?(take>=24&&take<200):sample){
           const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Reach-%02d-%03d.png"),LapStep,take);
           FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);++FilmFrame;
       }
       if(Frame==1224){
           save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=14 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
           FPlatformMisc::RequestExit(false);
       }
       return;
    }
    if(TransitRoute==13){
       if(take>0)test(displacement<3.6,TEXT("flight continuity"));
       if(LapStep==0&&take==15)test(dragon.Speed<30.||LongqiPaths::Baseline,TEXT("station must not boost"));
       LastWorld=at;
       if(take%60==30){
          auto near=LongqiPaths::Sample(at.X,at.Y);
          UE_LOG(LogTemp,Display,TEXT("PATH_CHECK stop=%d t=%d line=%d dist=%.1f x=%.1f y=%.1f agl=%.2f speed=%.2f forest=%.2f"),
              LapStep,take,near.Line,near.Distance,at.X,at.Y,h-dragon.Ground(at.X,at.Y,false),dragon.Speed,dragon.ForestBlend);
       }
       bool reel=LapStep==0||LapStep==1||LapStep==3||LapStep==5||LapStep==8||LapStep==9;
       if(TransitFilm&&reel?(take>=30&&take<203):take%21==15){
          const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Trail-%02d-%03d.png"),LapStep,take);
          FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
          FilmFrame++;
       }
       if(Frame==2161){
          save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=13 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
       return;
    }
    if(TransitRoute==12){
        if(take>0){
           test(displacement<1.45,TEXT("vault position continuity"));
           test(h>313.&&h<337.,TEXT("vault altitude"));
           if(take>33&&FParse::Param(FCommandLine::Get(),TEXT("CaveEyes")))
              test(dragon.PilotEyes,TEXT("vault pilot eyes"));
        }
        LastWorld=at;
        if(take==239)test(LapStep?at.X<6472.:at.X>6665.,TEXT("vault traversal"));
        if(take%40==20){
           UE_LOG(LogTemp,Display,TEXT("GROTTO_PASS leg=%d t=%d x=%.2f y=%.2f z=%.2f lens=%.2f ground=%.2f"),LapStep,take,at.X,at.Y,h,camera.Z,dragon.Ground(at.X,at.Y));
        }
        if(TransitFilm?(take>=14&&take<240):take%30==22){
           const bool eyes=FParse::Param(FCommandLine::Get(),TEXT("CaveEyes"));
           const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("%s-%d-%03d.png"),eyes?TEXT("VeilEyes"):TEXT("Cave"),LapStep,take);
           FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
           FilmFrame++;
        }
        if(Frame==488){
           save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=12 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
           FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(TransitRoute==11){
        if(take==230){
            UE_LOG(LogTemp,Display,TEXT("BRINK id=%d x=%.2f y=%.2f z=%.2f airborne=%d"),LapStep,dragon.Head.X,dragon.Head.Y,h,int(dragon.Mode==Eastern::ETravel::Air));
            test(dragon.Mode==Eastern::ETravel::Air&&dragon.Head.X>(LapStep?6510.:6280.),TEXT("lip departure"));
        }
        if(Frame==478){
            save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=11 frames=%d failed=%d"),Frame,BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(TransitRoute==10){
        if((TransitFilm&&take>=18&&take<166)||(!TransitFilm&&(take==34||take==80||take==122||take==151))){
            const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Forest-%02d-%03d.png"),LapStep,take);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
            FilmFrame++;
        }
        if(take==90){
            UE_LOG(LogTemp,Display,TEXT("FOREST_PASS id=%d x=%.2f y=%.2f z=%.2f bed=%.2f speed=%.1f"),LapStep,dragon.Head.X,dragon.Head.Y,h,Cape::Height(dragon.Head.X,dragon.Head.Y),dragon.Speed);
        }
        if(Frame==1008){
            save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=10 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(TransitRoute==9){
        const FVector radial=(at-centre).GetSafeNormal();
        if(Frame==95)test(dragon.View==1&&h>17690000.&&(front|radial)<-.965,TEXT("globe entry"));
        if(Frame==214)test(dragon.View==0&&h>17900000.&&(front|radial)>.89,TEXT("launch chase"));
        if(Frame==475)test(dragon.View==1&&(front|radial)<-.96,TEXT("panorama"));
        if(Frame==575)test(dragon.View==2&&(front|radial)<-.98,TEXT("geography"));
        if(Frame==756)test(dragon.View==0&&(front|radial)>-.49,TEXT("pilot"));
        if(TransitFilm||Frame==95||Frame==214||Frame==475||Frame==575||Frame==756){
            const FString name=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Intro-%04d.png"),Frame);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(name),false,false);
        }
        if(Frame==759){
            save();
            UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=9 frames=%d failed=%d"),Frame,BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(TransitRoute==8){
        if(Frame<TakeStart)return;
        const int t=Frame-TakeStart;
        test(path.Remote&&!path.Captured&&!path.Returning&&Exosphere&&HighActive,TEXT("remote steering"));
        test(h>=Eastern::FOrbitPath::Flyover-.1&&FMath::Abs((at-centre).Size()-(Cape::WorldRadius+h))<.04,TEXT("remote elevation"));
        if(t==1180)test(h<16000.,TEXT("cloud top pass"));
        if(t==1900)test(h>28000.,TEXT("lift clear"));
        if(t%120==0||t==1180||t==1900){
            UE_LOG(LogTemp,Display,TEXT("CELESTIAL_FLYOVER t=%d h=%.2f pitch=%.1f"),t,h,dragon.Tilt);
            const FString name=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Pass-%04d.png"),t);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(name),false,false);
        }
        if(t==1930){
            save();
            UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=8 frames=%d failed=%d"),Frame,BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(TransitRoute==6||TransitRoute==7){
        if(Frame<TakeStart)return;
        const bool sheet=TransitRoute==6;
        const int t=Frame-TakeStart;
        const bool still=sheet?take==34:t%40==0;
        if(still)UE_LOG(LogTemp,Display,TEXT("CELESTIAL_SHOT %d t=%d h=%.1f pitch=%.1f cam=%s look=%d sight=%d r=%d"),
            LapStep,t,h,dragon.Tilt,*Lens->GetComponentRotation().ToString(),int(dragon.SkyLooking),int(dragon.SightDive),int(path.Returning));
        if(still||(!sheet&&TransitFilm)){
            const FString name=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("%s-%04d.png"),
                sheet?TEXT("Light"):TEXT("Steer"),sheet?LapStep:t);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(name),false,false);
            ++FilmFrame;
        }
        if(!sheet){
            const FVector radial=(at-centre).GetSafeNormal();
            if(t==182)test((front|radial)>.91&&dragon.VelocityZ>100000.,TEXT("forward to deep sky"));
            if(t==436)test(dragon.SkyLooking&&(front|radial)<-.968,TEXT("free look"));
            if(t==590)test(dragon.SightDive&&dragon.VelocityZ<-30000.,TEXT("sight dive"));
            if(t==685)test(!dragon.SightDive&&!path.Returning,TEXT("abort"));
            if(t==869)test(dragon.Tilt>24.&&dragon.VelocityZ>30000.,TEXT("steer to gaze"));
        }
        if((sheet&&LapStep==26&&take==35)||(!sheet&&t==959)){
            save();
            UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=%d frames=%d shots=%d failed=%d"),TransitRoute,Frame,FilmFrame,BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(TransitRoute==4){
        if(Frame<TakeStart)return;
        const FVector normal=(at-centre).GetSafeNormal();
        if(take==0){FirstNormal=normal;StartArc=path.Arc;}
        const double angular=path.Arc-StartArc;
        if(take>5)test(path.FreeOrbit&&FMath::Abs(h-6400000.)<1.,TEXT("unpowered orbit"));
        if(take>0)test(displacement<6100.,TEXT("coast step"));
        if(Frame%1500==0)UE_LOG(LogTemp,Display,TEXT("COAST_PROGRESS frame=%d orbit=%.6f dz=%.6f"),Frame,angular/(2.*UE_DOUBLE_PI),h-6400000.);
        LastWorld=at;
        if(angular>=2.*UE_DOUBLE_PI||Frame>19000){
            test(angular>=2.*UE_DOUBLE_PI&&(normal|FirstNormal)>.9999998,TEXT("orbit closure"));
            save();
            UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=4 frames=%d seconds=%.2f turn=%.9f closure_m=%.2f failed=%d"),Frame,take/30.,angular,(normal-FirstNormal).Size()*(Cape::WorldRadius+6400000.),BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(TransitRoute==5){
        if(Frame>2)test(displacement<520.,TEXT("insertion step"));
        if(LapStep==3&&take==255)test(path.FreeOrbit&&path.CoastTime>1.,TEXT("circularized"));
        bool mark=Frame==47||(LapStep==3&&(take==25||take==250||take==380||take==500))||
                  (LapStep==4&&(take==56||take==190))||(LapStep==5&&take==30);
        for(double z:{4200.,7600.,9800.,15500.,22400.,26100.,30100.,36000.,54000.,69000.,87000.,100000.,119000.,134000.,142000.})
            if((AscentPrev<z&&h>=z)||(AscentPrev>z&&h<=z))mark=true;
        if(mark)UE_LOG(LogTemp,Display,TEXT("INSERT_SHOT %d stage=%d f=%d h=%.1f vz=%.1f vt=%.1f pitch=%.2f coast=%.2f gap=%.1f bad=%d"),++AscentSamples,LapStep,Frame,h,dragon.VelocityZ,speed,dragon.Tilt,path.CoastTime,path.FromHome*Cape::WorldRadius,BadKeys);
        const bool record=(LapStep==1&&h>27500.)||LapStep==2||LapStep==3||(LapStep==4&&take<96);
        if(TransitFilm?record:mark){
            const FString name=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("%s-%04d.png"),TransitFilm?TEXT("Insert"):TEXT("Coast"),TransitFilm?FilmFrame++:AscentSamples);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(name),false,false);
        }
        if(path.Captured&&!TransitCapture){TransitCapture=true;TransitGoal=dragon.Head;}
        if(LapStep==3)TransitFast=FMath::Max(TransitFast,path.CoastTime);
        AscentPrev=h;LastWorld=at;
        if(Frame>13500||(LapStep==5&&take>=48)){
            test(TransitCapture&&LapStep==5&&!HighActive&&TransitFast>5.,TEXT("return from orbit"));
            test((dragon.Head-TransitGoal).Size2D()<2200.,TEXT("island"));
            save();
            UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=5 frames=%d shots=%d film=%d coast=%.2f end=%.1f failed=%d"),Frame,AscentSamples,FilmFrame,TransitFast,h,BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(sequence){
        LastWorld=at;
        if(Frame<TakeStart)return;
        if(take>0){
            test(displacement<11000.,TEXT("step"));
            test(path.Rate<.016,TEXT("angular speed"));
        }
        const bool shot=take==40||take==61||take==79||take==107||take==162||take==188||take==220||take==255||take==318||take==403;
        if(shot)UE_LOG(LogTemp,Display,TEXT("SKYMOTION_SHOT segment=%d take=%d h=%.1f radial=%.2f along=%.2f heading=%.1f bad=%d"),LapStep,take,h,dragon.VelocityZ,speed,dragon.Yaw,BadKeys);
        const bool shortReel=FParse::Param(FCommandLine::Get(),TEXT("ChainReel"));
        const bool movement=shortReel?((LapStep==2||LapStep==3||LapStep==5||LapStep==6)&&take>=31&&take<361):(take>=31&&take<391);
        if(TransitFilm?movement:shot){
            const FString name=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("%s-%02d-%03d.png"),TransitFilm?(shortReel?TEXT("Chain"):TEXT("Move")):TEXT("Mark"),LapStep,take);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(name),false,false);
            ++FilmFrame;
        }
        if(LapStep==UE_ARRAY_COUNT(Altitudes)&&take==TakeFrames-1){
            save();
            UE_LOG(LogTemp,Display,TEXT("SKYMOTION_END segments=%d frames=%d shots=%d failed=%d"),LapStep,Frame,FilmFrame,BadKeys);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(Frame>2){
        test(displacement<11100.,TEXT("world step"));
        LapRadius=FMath::Max(LapRadius,displacement);
    }
    if(LapStep==2)TransitFast=FMath::Max(TransitFast,speed);
    AscentPeak=FMath::Max(AscentPeak,h);
    if(path.Captured&&!TransitCapture){
        TransitCapture=true;
        TransitGoal=dragon.Head;
        const FVector n=(at-centre).GetSafeNormal();
        const FVector sub=centre+n*(Cape::WorldRadius/FMath::Max(.0001,n.Z));
        if(TransitRoute==1)test((sub-TransitGoal).Size2D()<5800.,TEXT("track projection"));
        UE_LOG(LogTemp,Display,TEXT("TRANSIT_CAPTURE goal=%s track=%s step=%.2f"),*TransitGoal.ToString(),*sub.ToString(),displacement);
    }
    const int t=Frame-LapTime;
    bool sample=Frame==45||(LapStep==2&&(t==23||t==72||t==121||t==164))||
        (LapStep==3&&(t==15||t==76||t==175))||(LapStep==4&&t==49);
    for(double mark:{5100.,9800.,13500.,16500.,18600.,21000.,23200.,24750.,25400.,25800.,27000.,29600.,33000.,44000.,75000.,100000.,180000.,6400000.,10200000.,17500000.,23500000.})
        if((AscentPrev<mark&&h>=mark)||(AscentPrev>mark&&h<=mark))sample=true;
    const bool film=TransitRoute==2?(h>15000000.&&LapStep==2&&t<148):
        ((LapStep==1&&h>7200.&&h<35300.)||(LapStep==2&&t>=15)||(LapStep==3&&(t<94||(h>9500.&&h<23900.)))||(LapStep==4&&t<50));
    if(sample){
        ++AscentSamples;
        UE_LOG(LogTemp,Display,TEXT("TRANSIT_SHOT %02d f=%d step=%d h=%.1f along=%.1f radial=%.1f gap=%.2f pos=%s pitch=%.1f frames=%d bad=%d"),
            AscentSamples,Frame,LapStep,h,speed,dragon.VelocityZ,path.FromHome*Cape::WorldRadius,*dragon.Head.ToString(),Lens->GetComponentRotation().Pitch,FilmFrame,BadKeys);
    }
    if(TransitFilm?film:sample){
        const FString pathName=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("%s-%d-%04d.png"),TransitFilm?TEXT("Arc"):TEXT("Wing"),TransitRoute,TransitFilm?FilmFrame++:AscentSamples);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(pathName),false,false);
    }
    AscentPrev=h; LastWorld=at;
    if(Frame%600==0)UE_LOG(LogTemp,Display,TEXT("TRANSIT_PROGRESS f=%d stage=%d h=%.1f speed=%.1f bad=%d"),Frame,LapStep,h,speed,BadKeys);
    if(Frame>(TransitRoute==2?35000:14500)||(LapStep==4&&t>=53)){
        save();
        const double move=(dragon.Head-TransitStart).Size2D(),miss=(dragon.Head-TransitGoal).Size2D();
        test(TransitCapture&&LapStep==4&&h<3000.&&!HighActive,TEXT("landing"));
        test(miss<1800.,TEXT("accuracy"));
        if(TransitRoute==0){
            const auto q=Cape::WorldIsle(5);
            test(TransitFast>9000.&&TransitFast<16000.&&move>42500.,TEXT("boost"));
            test((TransitGoal-FVector(q.X,q.Y,0.)).Size2D()<.5,TEXT("selected island"));
        }else if(TransitRoute==1)test(move>9500.&&move<Cape::Limit,TEXT("ground displacement"));
        else test(AscentPeak>50500000.&&AscentPeak<=Cape::FlightCeiling,TEXT("deep view"));
        UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=%d seconds=%.2f shots=%d film=%d peak_m=%.1f top_mps=%.1f distance_m=%.1f miss_m=%.1f end_m=%.1f max_step=%.1f failed=%d"),
               TransitRoute,(Frame-50)/30.,AscentSamples,FilmFrame,AscentPeak,TransitFast,move,miss,h,LapRadius,BadKeys);
        FPlatformMisc::RequestExit(false);
    }
}
