    if(TransitRoute==19){
       const double ground=Cape::Height(at.X,at.Y);
       const double water=Cape::LQ::Datum(at);
       double belly=9999.;
       for(int k=0;k<dragon.Joints.Num();k+=9){
          const FVector part=at+dragon.Joints[k].P;
          belly=FMath::Min(belly,part.Z-Cape::Height(part.X,part.Y));
       }
       const double camGap=camera.Z-Cape::Height(camera.X,camera.Y);
       const double clearance=h-ground;
       const double eyeDepth=Cape::LQ::Datum(camera)-camera.Z;
       if(firstSample)SpineSamples=TEXT("frame,site,take,floor,water,clearance,body,cameraClear,eyeDepth,speed,mode,firstPerson\n");
       SpineSamples+=FString::Printf(TEXT("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d\n"),Frame,LapStep,take,ground,water,clearance,belly,camGap,eyeDepth,dragon.Speed,int(dragon.Mode),int(dragon.PilotEyes));
       if(take>=10){
          test(clearance>1.2&&camGap>0.,TEXT("ground/eye clipping"));
          if(LapStep==11)test(dragon.Mode==Eastern::ETravel::Swim&&FMath::Abs(h-water)<3.,TEXT("spring surface"));
          if(LapStep==10||LapStep==14)test(dragon.Mode==Eastern::ETravel::Dive&&eyeDepth>0.,TEXT("lost dive"));
       }
       if(take==12||take==135||take==250)UE_LOG(LogTemp,Display,TEXT("PARK_RIDE %d t=%d x=%.1f y=%.1f z=%.1f gap=%.1f body=%.1f eye=%.1f v=%.2f mode=%d"),LapStep,take,at.X,at.Y,h,clearance,belly,camGap,dragon.Speed,int(dragon.Mode));
       const bool sparse=FParse::Param(FCommandLine::Get(),TEXT("Sparse"));
       const bool record=TransitFilm&&!sparse?(take>=35&&take<=251):(take==40||take==96||take==165||take==204||take==249);
       if(record){
          const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("View-%02d-%04d.png"),LapStep,take);
          FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
          FilmFrame++;
       }
       if(Frame==4050){
          save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=19 frames=%d shots=%d failed=%d"),Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
       return;
    }
    if(TransitRoute==24||TransitRoute==25){
       const bool pasture=TransitRoute==24;
       const double ground=Cape::Height(at.X,at.Y),level=Cape::LQ::Datum(at);
       const double clearance=h-ground,eyeDepth=PlaneHeight-camera.Z;
       const double eyeGap=camera.Z-Cape::Height(camera.X,camera.Y);
       const double lateral=pasture?(TransitGoal-dragon.Head).Size2D():0.;
       double low=clearance;
       for(int k=0;k<dragon.Joints.Num();k+=6){
          const auto p=at+dragon.Joints[k].P;
          low=FMath::Min(low,p.Z-Cape::Height(p.X,p.Y));
       }
       if(firstSample)SpineSamples=TEXT("frame,site,take,floor,water,clearance,body,cameraClear,eyeDepth,speed,mode,firstPerson,under,waterline,along,lateral,tide,through\n");
       SpineSamples+=FString::Printf(TEXT("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%d\n"),Frame,LapStep,take,ground,level,clearance,low,eyeGap,eyeDepth,dragon.Speed,int(dragon.Mode),int(dragon.PilotEyes),int(Submerged),PlaneHeight,TransitFast,lateral,PlaneHeight-Cape::LQ::Datum(camera),int(ThroughWater));
       if(take>=4){
          test(clearance>1.2&&eyeGap>.0&&low>0.,TEXT("ground/eye clipping"));
          if(pasture)test(lateral<115.,TEXT("greenway departure"));
       }
       if(Frame%150==0||take==3)UE_LOG(LogTemp,Display,TEXT("PARK_RIDE %d f=%d x=%.1f y=%.1f z=%.1f gap=%.1f body=%.1f eye=%.1f v=%.2f mode=%d m=%.0f err=%.1f"),LapStep,Frame,at.X,at.Y,h,clearance,low,eyeDepth,dragon.Speed,int(dragon.Mode),TransitFast,lateral);
       const bool sparse=FParse::Param(FCommandLine::Get(),TEXT("Sparse"));
       if(TransitFilm&&Frame>=10&&(!sparse||Frame%(pasture?42:9)==0)){
          const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("Course-%d-%05d.png"),TransitRoute,Frame);
          FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
          FilmFrame++;
       }
       const bool done=pasture?InShadow==1:Frame==2160;
       if(done||Frame>6100){
          test(done,TEXT("never reached destination"));
          save();UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=%d frames=%d shots=%d failed=%d"),TransitRoute,Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
       return;
    }
