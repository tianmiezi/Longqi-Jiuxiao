// Development emulator only. Supply a tracking pose and 26 hand joints per
// side before the regular gesture recognisers. Never call Decide, SetHold,
// change the game camera, or set a movement command from this fixture.
void ALongqiXR::ReplayCabinHands(){
 if(Background||HeadsetOff){ProofLastAt=0.;return;}
 if(ProofLastAt>0.)ProofSeconds+=FMath::Clamp(StartTime-ProofLastAt,0.,.05);
 ProofLastAt=StartTime;
 const double t=ProofSeconds;
 if(t>41.){
    UE_LOG(LogTemp,Warning,TEXT("SPACE_CABIN incomplete step=%d page=%d"),ProofStep,Page);
    CabinProof=false;return;
 }
 auto hand=[&](int side,FVector local,double bend,double bank,bool pinch){
    auto& h=Tracked26[side];
    ModelPalm26(h,side,local,bend,1.,bank);
    auto& j=h.J;
    for(auto& joint:j)joint+=Frame.Eye;
    if(pinch)j[5]=j[10]+FVector(0.,.4,0.);
    if(!h.Read(Frame.Eye,side))return;
    Frame.Hand[side]=Reins::Articulate(Frame.Eye,j[1],j[0],j[7],j[22],j[12],
        j[5],j[10],j[15],j[25],side==0,MenuPinch27);
 };
 if(CheckFrame%24==9){
    UE_LOG(LogTemp,Display,TEXT("SPACE_HAND t=%.3f f=%d grip=%d show=%d yaw=%.4f climb=%.4f page=%d step=%d"),
       t,CheckFrame,Clasp26.Mask(),int(Gloves26&&Gloves26->IsVisible()),Spirit?double(Spirit->Rider.Steer):0.,Spirit?double(Spirit->Rider.Pitch):0.,Held?Page:-1,ProofStep);
 }
 if(!Held){
    if(t<1.||ProofStep>=0)return;
    const auto smooth=[t](double a,double b){return FMath::SmoothStep(a,b,t);};
    const auto pulse=[&](double a,double b,double c,double d){return smooth(a,b)-smooth(c,d);};
    const double turn=pulse(3.45,4.1,4.52,5.)-pulse(5.,5.65,6.1,6.7);
    const double up=pulse(6.6,7.1,7.6,8.1);
    const double palm=smooth(8.95,9.6);
    for(int side=0;side<2;++side){
       const double s=side?1.:-1.;
       const double reach=smooth(1.,1.85);
       const double grip=pulse(side?2.6:1.95,side?3.1:2.4,8.15,8.65);
       if(side&&t>9.55)continue;
       hand(side,{32.-2.*palm,s*(15.6+4.*(1.-reach)),
             -31.+17.4*reach+6.45*up-6.1*s*turn-(side?18.:3.)*palm},
             4.+42.*grip,s*turn*8.+124.*palm,false);
    }
    return;
 }
 if(!Panel||Choices.IsEmpty())return;
 // Hold on Settings, inspect the input page, return without changing the
 // control mode, then use the location picker and enter the manta habitat.
 constexpr int32 Pages[]={0,2,6,2,0,1,5,10};
 constexpr int32 Index[]={2,0,-1,-1,1,-2,-2,3};
 constexpr int32 Count=UE_ARRAY_COUNT(Pages);
 if(ProofStep<0||(ProofStep+1<Count&&Page==Pages[ProofStep+1])){
    ++ProofStep;ProofPageAt=t;
    UE_LOG(LogTemp,Display,TEXT("SPACE_PAGE t=%.3f step=%d page=%d choices=%d"),t,ProofStep,Page,Choices.Num());
 }
 if(ProofStep>=Count||Page!=Pages[ProofStep])return;
 const double elapsed=t-ProofPageAt;
 const int k=Index[ProofStep];
 const int row=k<0?Choices.Num()+k:k;
 if(!Choices.IsValidIndex(row))return;
 const double cycle=FMath::Fmod(elapsed,2.6);
 const bool pinch=ProofStep>0&&cycle>=1.35&&cycle<1.53;
 const double y=FMath::Lerp(-.65,double(row)+.5,FMath::SmoothStep(.31,.64,cycle));
 const FVector target=Panel->GetRelativeTransform().TransformPosition({0.,8.,FirstChoice27-y*RowHeight27});
 Frame.Head=(Origin->GetRelativeRotation().Quaternion()*(target-Frame.Eye).Rotation().Quaternion()).Rotator();
 hand(0,{31.,-15.8,-17.6},3.,0.,pinch);
}
