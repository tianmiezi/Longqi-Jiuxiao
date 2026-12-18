// Independent launches through the packaged game's normal control path.
// 71 and 72 mirror one another. 73 probes mouse, abort, low altitude.
if(TransitRoute>=71&&TransitRoute<=73){
   const int tick=(Frame-1)%210;
   int select=-1;
   FParse::Value(FCommandLine::Get(),TEXT("FlightTake="),select);
   const int shot=select<0?(Frame-1)/210:select;
   const FKey side=TransitRoute==72?EKeys::A:EKeys::D;
   if(tick==0){
      LapTime=Frame;LapStep=shot;
      GotoView(0);
      const bool low=TransitRoute==73&&shot==2;
      dragon.Place(low?FVector(15240.,-6650.,12.):FVector(6886.,1444.,437.),7.,0.);
      dragon.Speed=dragon.Desired=34.;dragon.Prime();dragon.Cut(0);
   }
   auto hold=[&](FKey key,int on,int off){if(tick==on||tick==off)press(key,tick==on);};
   if(FParse::Param(FCommandLine::Get(),TEXT("FlightEyes"))&&!dragon.StartInEyes)hold(EKeys::C,3,5);
   if(TransitRoute==73){
      hold(EKeys::E,25,73);
      if(shot==0){if(tick==74)dragon.Aim(0.,-295.,1./30.);}
      else if(shot==3){if(tick==74)dragon.Aim(0.,-51.,1./30.);}
      else hold(EKeys::X,73,102);
      if(shot==1)hold(EKeys::LeftControl,92,107);
      if(shot==4)hold(EKeys::LeftShift,22,110);
   }else if(shot==0){
      hold(EKeys::E,26,78);hold(side,78,87);hold(EKeys::X,78,104);
   }else if(shot==1){
      hold(EKeys::J,25,28);hold(side,54,177);
   }else if(shot==2){
      hold(side,32,42);hold(EKeys::V,32,35);
   }else if(shot==3){
      hold(side,42,47);hold(EKeys::Y,42,46);
   }else if(shot==4){
      hold(EKeys::Z,25,28);hold(EKeys::W,143,149);
   }else if(shot==5){
      hold(EKeys::Y,25,62);
      if(FParse::Param(FCommandLine::Get(),TEXT("FlatTest")))hold(EKeys::S,25,50);
      if(FParse::Param(FCommandLine::Get(),TEXT("TiltTest")))hold(side,25,50);
   }else if(shot==6){
      hold(EKeys::T,25,63);hold(EKeys::LeftControl,156,172);
   }else if(shot==7){
      hold(side,24,69);hold(side==EKeys::A?EKeys::D:EKeys::A,71,134);
   }
   return;
}
