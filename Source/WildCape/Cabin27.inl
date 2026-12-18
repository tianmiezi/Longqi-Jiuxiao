// Standalone cabin. Keep label, geometry and hit bounds together so that
// head rays and the physical panel still agree after changing page height.
void ALongqiXR::FlightSource27(int32 value){
 InputMode27=FMath::Clamp(value,0,2);
 ForgetClasp26();Filter.Center();ControllerWindow26=0.;Steer=0.;
 PitchGuide27=PitchRate27=0.;HasNeutral=false;Intent={};
 if(!Checking){
    GConfig->SetInt(TEXT("Longqi.Riding"),TEXT("ControlMode"),InputMode27,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
 }
 UE_LOG(LogTemp,Display,TEXT("XR_SOURCE27 applied=%d controller_menu=1"),InputMode27);
}
void ALongqiXR::SetGesturePace31(int32 value){
 GesturePace31=FMath::Clamp(value,0,2);
 if(!Checking){
    GConfig->SetInt(TEXT("Longqi.Riding"),TEXT("GesturePace"),GesturePace31,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
 }
 UE_LOG(LogTemp,Display,TEXT("XR_PACE31 applied=%d"),GesturePace31);
}
void ALongqiXR::MenuMode27(int page){
 const int from=Page;
 Page=page;Cursor=Page==6?InputMode27:Page==11?GesturePace31:(Page==2&&from==11?1:0);MenuReady=false;
 ClearLook();DrawCabin();
}
void ALongqiXR::ReturnPage27(){
 switch(Page){
    case 10:MenuMode27(5);break;
    case 12:case 5:MenuMode27(1);break;
    case 8:MenuMode27(4);break;
    case 3:case 4:case 6:case 7:case 9:case 11:MenuMode27(2);break;
    default:MenuMode27(0);break;
 }
}
void ALongqiXR::ProjectMenu27(){
 Choices.Reset();
 auto add=[&](int id){Choices.Add(uint8(id));};
 uint8 title=116,tip=Row::HelpA27;
 const bool journey=!Full&&!Empty&&(!Atlas||Journey);
 switch(Page){
 case 1:
    title=Row::Place27;tip=Row::Pick27;
    if(CanJourney||CanAtlas)add(Row::Journey);
    if(CanAtlas){
       add(Row::Lake);add(Row::Estuary27);add(Row::Peak);add(Row::Ice);add(Row::Valley);add(Row::Court32);add(Row::Moon33);
       add(Row::Next27);
    }else if(CanRiver)add(Row::River);
    add(Row::Return);break;
 case 5:
    title=Row::MapTwo27;tip=Row::Pick27;
    for(int k=Row::Reeds;k<=Row::Coral;++k)add(k);
    add(Row::Grove);add(Row::Offshore);add(Row::Space);add(Row::WildSites27);
    add(Row::Return);break;
 case 10:
    title=Row::Sight27;tip=Row::FaunaTip27;
    add(Row::Stag27);add(Row::Egret28);add(Row::Turtle28);add(Row::Manta28);add(Row::Pod27);add(Row::Whale27);
    add(Row::Return);break;
 case 2:
    title=Row::OptionTitle;tip=Row::HandNote27;
    add(Row::CurrentAuto27+InputMode27);add(Row::PaceSlow31+GesturePace31);
    add(Row::Flight27);add(Row::Display27);
    add(Row::Keys);add(Row::Aim);
    if(!Empty)add(Row::Again);
    add(Row::Quit);add(Row::Return);break;
 case 12:
    title=Row::Moon33;tip=Row::Pick27;
    for(int k=Row::MoonHome33;k<=Row::MoonClaw33;++k)add(k);
    add(Row::Return);break;
 case 11:
    title=Row::PaceTitle31;tip=Row::PaceNote31;
    for(int k=0;k<3;++k)add(Row::PaceSlow31+k);
    add(Row::Return);break;
 case 6:
    title=Row::Source27;tip=Row::HandNote27;
    for(int k=0;k<3;++k)add((k==InputMode27?Row::SelectedAuto27:Row::Auto27)+k);
    add(Row::Return);break;
 case 7:
    title=Row::Flight27;tip=Row::FlyNote27;
    add(TwoHand?Row::HandOn:Row::HandOff);
    if(Atlas)add(LowMotion22?Row::CalmOn:Row::CalmOff);
    if(!Empty)add(Leisure?Row::ComfortOn:Row::ComfortOff);
    if(journey){add(Guided?Row::PilotOn:Row::PilotOff);add(LoopRoute?Row::LoopOn:Row::LoopOff);}
    add(Row::Return);break;
 case 4:
    title=Row::View27;
    if(Scenery)add(Row::Detail27);
    add(Reduced?Row::Buffer80:Row::Buffer100);
    add(DoMetrics?Row::StatsOn:Row::StatsOff);add(Record?Row::RecordOn:Row::RecordOff);
    if(CanRiver&&CanAtlas)add(Row::River);
    if(CanSmoke&&!Empty)add(Row::Smoke);
    add(Row::Return);break;
 case 8:
    title=Row::Detail27;
    if(Scenery){
       add(Scenery->SkipDragon?Row::DrOff:Row::DrOn);
       if(!Scenery->Moon33){
          add(Scenery->SkipFoliage?Row::FoliageOff:Row::FoliageOn);
          add(Scenery->SkipSurface?Row::WaterOff:Row::WaterOn);
       }
       add(CompactPreset?Row::CompactOn:Row::CompactOff);
    }
    add(Row::Return);break;
 case 3:title=Row::Control27;add(Row::Return);break;
 case 9:title=Row::Confirm27;add(Row::Cancel27);add(Row::QuitNow27);break;
 default:
    add(Welcome?Row::Go:Row::Ride);add(Row::Atlas);add(Row::Options);break;
 }
 Cursor=FMath::Clamp(Cursor,0,Choices.Num()-1);
 TArray<FVector> pos;
 TArray<FVector2D> uv,whole,strip;
 TArray<FColor> color;
 TArray<int32> index;
 const bool topLevel=Page==0;
 const double header=topLevel?34.:18.;
 const double foot=topLevel?10.8:10.;
 RowHeight27=topLevel?18.5:Choices.Num()<=4?12.2:11.55;
 const double guide=Page==3?7.*11.35:0.;
 PanelWidth27=149.;
 PanelHeight27=header+guide+RowHeight27*Choices.Num()+(topLevel?2.26:1.25)*foot;
 double at=0.;
 auto row=[&](int glyph,FColor paint,double height,int span=1){
    // Compact extended atlas uses retired single-height labels, not extra textures.
    if(glyph>=Row::MoonHome33&&glyph<=Row::MoonClaw33){
       static constexpr int cells[]={0,1,7,11,39,40,41,48,49};
       static_assert(UE_ARRAY_COUNT(cells)==Row::MoonClaw33-Row::MoonHome33+1);
       glyph=cells[glyph-Row::MoonHome33];
    }
    // The atlas uses all 128 cells. A spacer samples just the top-left
    // black texel instead of squeezing the grove label into the border.
    const double x=glyph<0?.5/2048.:(glyph/64+.003)*.5,y=glyph<0?.5/4096.:(glyph%64+.04)/64.;
    const double u=glyph<0?x:x+.497,v=glyph<0?y:(glyph%64+span-.04)/64.;
    const double z=.5*PanelHeight27-at,w=PanelWidth27*.5;
    const int k=pos.Num();
    pos.Append({FVector(0.,-w,z),FVector(0.,w,z),FVector(0.,w,z-height),FVector(0.,-w,z-height)});
    uv.Emplace(x,y);uv.Emplace(u,y);uv.Emplace(u,v);uv.Emplace(x,v);
    for(int j=0;j<4;++j){
       double a=j==1||j==2?1.:0.,b=j>1?1.:0.;
       strip.Emplace(a,b);whole.Emplace(a,(at+b*height)/PanelHeight27);color.Add(paint);
    }
    index.Append({k,k+1,k+2,k,k+2,k+3});at+=height;
 };
 if(topLevel)row(title,FColor::Green,header,4);
 else{
    row(-1,FColor::Blue,4.);
    row(title,FColor::Green,11.8);row(-1,FColor::Blue,2.2);
 }
 if(Page==3)for(int i=Row::Key1;i<=Row::Key7;++i)row(i,FColor::Blue,11.35);
 FirstChoice27=.5*PanelHeight27-at;
 for(int i=0;i<Choices.Num();++i){
    int id=Choices[i];
    const int label=!topLevel?id:i==0?(Welcome?108:114):i==1?110:112;
    const bool active=(Page==6&&i==InputMode27)||(Page==11&&i==GesturePace31);
    row(label,FColor(i==Cursor?255:0,0,active?135:0,255),RowHeight27,topLevel?2:1);
 }
 if(topLevel){row(Row::Focus27,FColor::Blue,foot);row(Row::Open27,FColor::Blue,foot);}
 else row(tip,FColor::Blue,foot);
 row(-1,FColor::Blue,PanelHeight27-at);
 Panel->CreateMeshSection(0,pos,index,{},uv,whole,strip,{},color,{},false);
}
