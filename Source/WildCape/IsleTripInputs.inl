    if(TransitRoute==19){
        // Start in the spring, then visit each of the eight regions
        // with the normal gameplay camera and the real input bindings.
        constexpr int sites[]={11,7,15,9,3,1,14,2,6,13,8,10,12,4,5};
        static const FKey digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
        const int leg=(Frame-1)/270,tick=(Frame-1)%270;
        if(leg>=int(UE_ARRAY_COUNT(sites)))return;
        const int site=sites[leg];
        if(tick==0){
            LapStep=site;LapTime=Frame;
            if(site<=10){
                press(EKeys::RightAlt,true);
                press(digits[site-1],true);
            }else IslandStart(site);
        }
        if(site<=10&&tick==3){
            press(digits[site-1],false);
            press(EKeys::RightAlt,false);
        }
        const bool sliding=site!=11&&site!=15&&site!=10&&site!=14&&site!=3&&site!=9;
        if(sliding&&(tick==36||tick==266))press(EKeys::W,tick==36);
        if(site==11||site==3||site==15||site==9||site==13||site==10||site==14){
            if(tick==111||tick==112)press(EKeys::MouseScrollUp,tick==111);
            if(tick==253||tick==254)press(EKeys::MouseScrollDown,tick==253);
        }
        return;
    }
    if(TransitRoute==24){
       // A continuous approach from lake level to the windward meadow.
       // Only send mouse deltas and W/Shift through the player controller
       // after placing the dragon at its departure point.
       struct FBuoy{FVector P;double Along;int Sector;};
       static TArray<FBuoy> path;
       static bool shift=false,run=false,eyes=false;
       if(Frame==1){
          path.Reset();LapShots=0;LapStep=0;LapTime=Frame;
          TArray<FString> rows;
          FFileHelper::LoadFileToStringArray(rows,*(FPaths::ProjectSavedDir()/TEXT("Transit/Path-24.txt")));
          for(const auto& line:rows){
             TArray<FString> a;line.ParseIntoArrayWS(a);
             if(a.Num()!=5)continue;
             auto f=[&](int j){return FCString::Atod(*a[j]);};
             path.Add({FVector(f(0),f(1),f(2)),f(3),int(f(4))});
          }
          if(path.Num()<500){UE_LOG(LogTemp,Error,TEXT("TRANSIT_FAIL missing path"));FPlatformMisc::RequestExit(false);return;}
          GotoView(4);
          dragon.Place(path[0].P,(path[12].P-path[0].P).Rotation().Yaw,0.);
          dragon.Desired=dragon.Speed=dragon.SightSpeed=46.;
          dragon.Prime();dragon.Cut(0);
          shift=run=eyes=false;
       }
       if(path.IsEmpty())return;
       const auto head=dragon.Head;
       auto d=[&](int n){return (path[n].P-head).SizeSquared2D();};
       const int first=LapShots;
       for(int k=first+1;k<path.Num()&&k<=first+6;k++)if(d(k)<d(LapShots))LapShots=k;
       const auto& nearest=path[LapShots];
       const double along=nearest.Along;
       TransitFast=along;
       TransitGoal=nearest.P;
       if(nearest.Sector!=LapStep){LapStep=nearest.Sector;LapTime=Frame;}
       if(LapShots+4>=path.Num())InShadow=1;
       const bool fast=Frame>=29&&(along<5810.||along>9400.);
       if(fast!=shift)press(EKeys::LeftShift,shift=fast);
       const bool push=Frame>=11;
       if(push!=run)press(EKeys::W,run=push);
       const bool close=FParse::Param(FCommandLine::Get(),TEXT("Rider"))&&((along>2210.&&along<6000.)||(along>11400.&&along<15700.));
       if(close!=eyes){
          eyes=close;press(eyes?EKeys::MouseScrollUp:EKeys::MouseScrollDown,true);
       }else if(eyes){press(EKeys::MouseScrollUp,false);}else press(EKeys::MouseScrollDown,false);
       const int ahead=FMath::Clamp(int(dragon.Speed*.783/8.),7,19);
       const FVector lead=path[FMath::Min(LapShots+ahead,path.Num()-1)].P;
       const FRotator target=(lead-head).Rotation();
       const double deltaYaw=FMath::UnwindDegrees(target.Yaw-dragon.LookYaw);
       auto axis=[pc](FKey k,double amount){
          if(FMath::Abs(amount)>.32)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Axis,float(FMath::Clamp(amount,-29.,29.)),1));
       };
       axis(EKeys::MouseX,.293*deltaYaw/(.112*dragon.SteerGain));
       axis(EKeys::MouseY,.332*(target.Pitch-dragon.LookPitch)/(.081*dragon.SteerGain));
       return;
    }
    if(TransitRoute==25){
       // Three independent approaches with a pair of dives, a long
       // submerged turn and a return through the moving wave surface.
       const int tick=(Frame-1)%720,k=(Frame-1)/720;
       if(!tick){
          LapStep=k;LapTime=Frame;
          GotoView(k?4:3);
          const FVector origins[]={FVector(13376.,13494.,43.),FVector(17810.,-2871.,78.),FVector(-1050.,356.,593.)};
          constexpr double headings[]={106.,23.,-20.};
          dragon.Place(origins[k],headings[k],-1.);
          dragon.Desired=dragon.Speed=dragon.SightSpeed=61.;
          dragon.Prime();dragon.Cut(0);
       }
       auto held=[&](FKey key,int start,int end){
          if(tick==start)press(key,true);
          if(tick==end)press(key,false);
       };
       auto axis=[&](FKey key,int start,int end,float delta){
          if(tick>=start&&tick<end)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Axis,delta,1));
       };
       if(k==1)held(EKeys::LeftShift,4,106);
       held(EKeys::W,4,688);
       if(k!=1)held(EKeys::MouseScrollUp,14,15);
       if(k!=1)held(EKeys::MouseScrollDown,316,317);
       if(k==1)held(EKeys::MouseScrollUp,314,315);
       if(k==1)held(EKeys::MouseScrollDown,687,688);
       axis(EKeys::MouseY,28,52,-18.5f);
       axis(EKeys::MouseX,105,148,k==2?9.f:-11.f);
       axis(EKeys::MouseY,210,220,15.2f);
       axis(EKeys::MouseX,264,285,k==2?-11.f:13.f);
       axis(EKeys::MouseY,356,381,-18.3f);
       axis(EKeys::MouseX,417,453,k==2?-12.f:16.5f);
       axis(EKeys::MouseY,526,536,15.8f);
       axis(EKeys::MouseX,598,635,k==2?11.f:-16.f);
       return;
    }
