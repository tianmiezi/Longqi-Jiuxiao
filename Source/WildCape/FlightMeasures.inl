if(TransitRoute>=71&&TransitRoute<=73){
   const auto& bones=dragon.Joints;
   const auto& flow=dragon.Flow;
   const bool rider=dragon.StartInEyes||FParse::Param(FCommandLine::Get(),TEXT("FlightEyes"));
   if(take>=7)test(dragon.PilotEyes==rider,TEXT("selected camera"));
   if(firstSample){
      SpineSamples=TEXT("frame,stage,take,mode,active,cross,return,swing,bend,eye_dist,look,chin,length,fore,hind,angle,front_curve,gap,tip_gap,rail_dot,cam_gap");
      for(int k:{0,52,96,160,224,290,352,374,424,472,520,568,592,600})
          SpineSamples+=FString::Printf(TEXT(",x%d,y%d,z%d"),k,k,k);
      SpineSamples+=TEXT(",mesh,centre,face_clip\n");
   }
   double span=0.,fore=0.,hind=0.,gap=1e6,tipGap=1e6,rail=1.,camGap=1e6;
   const FVector tip=dragon.BrushTip()-dragon.Head;
   for(int i=1;i<=dragon.Links;++i){
      span+=(bones[i].P-bones[i-1].P).Size();
      if(i==52)fore=span;if(i==374)hind=span;
      rail=FMath::Min(rail,bones[i-1].R|bones[i].R);
      if(i%6)continue;
      if(i<470)tipGap=FMath::Min(tipGap,(bones[i].P-tip).Size());
      for(int j=0;j<=i-128;j+=6)gap=FMath::Min(gap,(bones[i].P-bones[j].P).Size());
      camGap=FMath::Min(camGap,(bones[i].P+at-camera).Size());
   }
   auto angle=[](FVector a,FVector b){return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(a|b,-1.,1.)));};
   const double headAngle=angle(bones[0].F,(bones[0].P-bones[4].P).GetSafeNormal());
   const double foreAngle=angle(bones[0].F,bones[52].F);
   test(FMath::Abs(span-64.)<.05&&FMath::Abs(fore-4.91892)<.015&&FMath::Abs(hind-35.37838)<.03,TEXT("length"));
   test(headAngle<10.01,TEXT("head lead"));
   SpineSamples+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%.4f,%.5f,%.4f"),
       Frame,LapStep,take,int(dragon.Mode),int(flow.Over),flow.Crossing,flow.Return,flow.Sweep,flow.Curve,
       (at-camera).Size(),dragon.Act.PoseYaw,dragon.Act.PosePitch,span,fore,hind,headAngle,foreAngle,gap,tipGap,rail,camGap);
   for(int k:{0,52,96,160,224,290,352,374,424,472,520,568,592,600}){
      FVector p=k==600?tip:bones[k].P;
      SpineSamples+=FString::Printf(TEXT(",%.5f,%.5f,%.5f"),p.X,p.Y,p.Z);
   }
   // Test the rendered mesh in the lens, not just the simulation bones.
   double surface=99.,centreGap=99.,muzzle=99.;
   if(rider&&dragon.PilotEyes){
      const FVector right=Lens->GetRightVector();
      const double half=FMath::Tan(FMath::DegreesToRadians(.5*double(Lens->FieldOfView)));
      for(const auto* part:{&dragon.Scales,&dragon.Silk}){
         for(int i=0;i<part->Bind.Num();i+=17){
            const FVector v=part->Position[i]*.01+at-camera;
            const double depth=v|front;
            if(depth<=.01||depth>12.||FMath::Abs(v|right)>depth*half||FMath::Abs(v|up)>depth*half*.5625)continue;
            surface=FMath::Min(surface,depth);
            if(FMath::Abs(v|right)>.155*depth||FMath::Abs(v|up)>.138*depth)continue;
            centreGap=FMath::Min(centreGap,depth);
            if(part->Bind[i].Distance<=88)muzzle=FMath::Min(muzzle,depth);
         }
      }
   }
   SpineSamples+=FString::Printf(TEXT(",%.5f,%.5f,%.5f\n"),surface,centreGap,muzzle);
   const bool still=take==21||take==49||take==77||take==88||take==102||take==118||take==126||take==132||take==139||take==149||take==164||take==183;
   const bool capture=FParse::Param(FCommandLine::Get(),TEXT("FlightStills"));
   if(TransitFilm||(capture&&(still||(LapStep==5&&take>=75&&take<=92)))){
      const FString file=FPaths::ProjectSavedDir()/TEXT("Transit")/FString::Printf(TEXT("%s-%d-%d-%03d.png"),rider?TEXT("Eyes"):TEXT("Flow"),TransitRoute,LapStep,take);
      FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);++FilmFrame;
   }
   if(take==209){
      int select=-1;
      FParse::Value(FCommandLine::Get(),TEXT("FlightTake="),select);
      if(select>=0||LapStep==(TransitRoute==73?4:7)){
          save();
          UE_LOG(LogTemp,Display,TEXT("TRANSIT_DONE route=%d frames=%d shots=%d failed=%d"),TransitRoute,Frame,FilmFrame,BadKeys);
          FPlatformMisc::RequestExit(false);
      }
   }
   return;
}
