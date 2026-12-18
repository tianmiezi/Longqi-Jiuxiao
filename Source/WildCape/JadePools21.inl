// All geometry for a reach shares a single opaque pass and a common
// current field. Sections are built off-thread, not at the moment of diving.
namespace Pools21 {
using namespace Garden;
using FPatch=FJadePatch21;
TSharedPtr<FPatch> Land(FIntPoint key){
 auto out=MakeShared<FPatch>();
 FJadeChunk local;
 PlantCell(local,key,false,false,nullptr,0,false,true);
 Understory::Edge(local,key,true);
 out->FullTrees25=local.FullTrees25;out->Trees=local.Crowns;out->Batch=MoveTemp(local.Flora);
 return out;
}
// Each plant is rooted on the A-C triangle actually rendered by the 78 grid.
inline double Receiver(double x,double y){
 const double scale=288./78.;
 const double a=FMath::FloorToDouble(x/scale)*scale,b=FMath::FloorToDouble(y/scale)*scale;
 const double u=(x-a)/scale,v=(y-b)/scale;
 using JadeField::Bed;
 const double z00=Bed(a,b),z11=Bed(a+scale,b+scale);
 return u>v?(1.-u)*z00+(u-v)*Bed(a+scale,b)+v*z11:(1.-v)*z00+(v-u)*Bed(a,b+scale)+u*z11;
}
#include "JadeReef22.inl"
#include "JadeBarrier25.inl"
#include "JadeRun27.inl"
TSharedPtr<FPatch> Pool(FIntPoint key,bool plant){
 using namespace JadeField;
 auto out=MakeShared<FPatch>();
 auto& b=out->Batch;b.Map=true;
 FRandomStream gen(int32(0xb5145137u+uint32(key.X)*315863u+uint32(key.Y)*865733u));
 auto rand=[&](){return double(gen.FRand());};
 const double left=key.X*96.,right=key.Y*96.;
 // A mix of submerged meadows, sloping rock, coral colonies and sparse talus.
 // Thermal streams, glacial lakes and deep basins have distinct cover.
 const bool basin=left>-390.&&left<690.&&right>-530.&&right<380.;
 const bool outer22=FSites22::Reef(left+48.,right+48.);
 Lagoon23::FColony pc23(b,gen.GetInitialSeed()^0x32a18246);
 if(outer22)Barrier25::Close(*out,left,right);
 const bool stream27=Channel27::InReach(left+48.,right+48.,49.);
 if(stream27){
    River27::FReach river(*out,gen.GetInitialSeed()^0x15cd8b4e);
    river.Build(left,right);
 }
 const int samples=outer22?73:basin?62:stream27?41:49;
 int complete23=0;
 for(int i=0;i<samples;i++){
    const double x=left+96.*rand(),y=right+96.*rand();
    const auto point=Site(x,y);
    const double z=Receiver(x,y),depth=point.Pool-z;
    if(depth<2.4||depth>358.||b.P.Num()>15300)continue;
    const bool sea=point.Pool<.1f,glacial=point.Pool>2300.f;
    const double shelf=Ease(sea?66.:59.,sea?19.:25.,depth);
    const double slope=FMath::Sqrt(FMath::Square(Bed(x+3.,y)-z)+FMath::Square(Bed(x,y+3.)-z))/3.;
    if(slope>2.72||rand()>(.20+.814*shelf)*(glacial?.52:1.))continue;
    const double angle=rand()*6.2831853;
    const double scale=FMath::Min(depth*.39,(.77+rand()*1.87)*(1.+.66*rand()));
    const double h=scale*(.48+.49*rand());
    const FVector foot(x,y,z-.21*h);
    const double clump=.5+.34*Wave(x*.83,y*.96)+.2*Wave(-x*2.3,y*1.94);
    const bool rock=rand()<(outer22?.81:.42+.34*clump+.27*slope);
    if(sea&&depth>73.&&rand()<.37){
       if(complete23<4){pc23.Glass(foot,1.38+2.49*rand());out->Fans++;++complete23;}
       continue;
    }
    const bool passage25=outer22&&FMath::Abs(x-17985.)<266.&&FMath::Abs(y-FSites22::Passage25(x))<19.8;
    if(passage25)continue;
    if(rock){
       const FVector stone25=FMath::Lerp(FVector(.095,.154,.134),FVector(.296,.258,.204),rand());
       if(sea&&scale>1.48&&rand()<.76){
          if(depth>58.&&scale>2.32)pc23.Scar(foot,FVector(2.22*scale,1.51*scale,h*1.212),stone25,angle,rand()*9.);
          else pc23.Limestone(foot,FVector(scale,scale*.873,h),stone25,10,rand()*7.,angle);
       }else{
          const int first=b.P.Num();
          Cobble(b,foot,scale,h,angle,gen);
          if(slope>.29&&(outer22||basin))FitSkirt24(b,first,12,scale);
       }
       out->Stones++;
       if(rand()<.68&&slope<.69){
          FVector j=foot+Dir(angle)*scale;
          j.Z=Receiver(j.X,j.Y)-.16*h;
          if(j.Z+h<point.Pool){Cobble(b,j,scale*.63,h*.64,angle+.52,gen);out->Stones++;}
       }
       const bool reef=sea&&!glacial;
       if(reef&&shelf>.19&&depth>4.&&rand()<(sea?.94:.493)){
          const double reach=FMath::Min(depth*.32,1.39+rand()*2.21);
          const FVector anchor=foot+Z*(.722*h);
          const double style=rand();
          if(complete23<6&&b.P.Num()<11100){
             if(style<.68)pc23.Crown(anchor,reach*1.17,pc23.PickColor(),rand()<.33);
             else if(style<.89)pc23.Sponges(anchor,reach*.89);
             else pc23.Antlers25(anchor,reach,pc23.PickColor(),angle,5);
             pc23.Shell(foot+Dir(angle)*scale*.83,.47+.8*rand(),angle);
             ++complete23;
          }else pc23.Antlers25(anchor,reach,pc23.PickColor(),angle,4);
          out->Fans++;
          if(outer22&&rand()<.37){
             pc23.Antlers25(anchor+Dir(angle)*(.32*scale)-Z*(.106*h),reach*.67,pc23.PickColor(),angle+1.19,3);
             out->Fans++;
          }

       }
    }
    if(stream27&&!sea&&depth>30.&&slope<.29&&rand()<.798)continue;
    if(glacial||shelf<.075||slope>(basin?1.83:1.1)||rand()>(basin?.72:.48)+clump*.64)continue;
    const double length=FMath::Min(.56*depth,2.39+5.14*rand())*(sea?1.05:.91);
    if(rand()<.241&&b.P.Num()<13000){
       pc23.Grass(foot,length,sea);out->Fronds+=5;
    }else if(rand()<(sea?.36:.343)){
       Ribbon22(b,foot,length*.874,angle,gen);out->Fronds+=5;
    }
    const int count=7+int((outer22?8.:12.)*rand());
    for(int j=0;j<count;j++){
       const double a=angle+j*2.39996323;
       const double r=(rock?scale*.91:.32)+rand()*(j%4==1?4.7:1.48);
       FVector root=foot+r*Dir(a);
       root.Z=Receiver(root.X,root.Y)-.125;
       const double size=length*(.437+.71*rand());
       if(root.Z+.88*size>Water(root.X,root.Y)-.89)continue;
       Blade(b,root,size,a,gen);out->Fronds++;
    }
 }
 // Independent swimming bells live near the deep sand terraces. Exclude
 // shallow lanes and lakes so the lagoon and abyss have distinct profiles.
 const auto basin25=Site(left+48.,right+48.);
 if(basin25.Pool<.1&&basin25.Floor< -64.&&b.P.Num()<13900){
    for(int j=0;j<6;j++){
       const double x=left+9.+78.*rand(),y=right+8.+81.*rand();
       const double depth=FMath::Min(-double(Bed(x,y))*.764,52.+114.*rand());
       if(depth>39.)pc23.Medusa(FVector(x,y,-depth),.71+1.39*rand(),rand()*6.27);
    }
 }
 // Schools cross the natural channel between the two limestone banks.
 // Samples belong to a world-space patch, never to a moving camera.
 // Trade one off-channel school for this one. Silhouettes use the
 // existing opaque batch and WPO orbit. Test clearance around the orbit.
 bool occupied=false;
 if(outer22){
    for(int i=-6;i<=6;++i){
       FRandomStream shoal(91243+i*6977);
       const double sx=18045.+i*43.7+3.8*ArcRand(shoal);
       const double sy=FSites22::Passage25(sx);
       if(sx<left||sx>=left+96.||sy<right||sy>=right+96.)continue;
       const double dir=1.23+ArcRand(shoal)*.286+(i%2?UE_DOUBLE_PI:0.);
       const int pigment=(i+6)%4;
       const int kinds[]={2,5,0,1};
       const int species=kinds[pigment];
       const double elevation=-13.7+2.2*ArcRand(shoal);
       const double phase=3.+(i+6)%13;
       const int n=10+shoal.RandRange(0,6);
       for(int j=0;j<n;++j){
          const double u=j*2.39996,rad=FMath::Sqrt(j+.25);
          const FVector pos(sx+rad*1.38*FMath::Sin(u),sy+rad*1.01*FMath::Cos(u),elevation+.611*rad*FMath::Sin(1.21*u));
          bool clear=true;
          for(int k=0;k<8;++k){
             const FVector test=pos+Dir(dir)*(6.6*FMath::Sin(k*.78539816))+Dir(dir+1.5707963)*(4.3*FMath::Cos(k*.78539816));
             if(Bed(test.X,test.Y)>pos.Z-4.6){clear=false;break;}
          }
          if(!clear)continue;
          const double size=1.29+.78*shoal.FRand()+.182*(j<3);
          const double turn=dir+.163*ArcRand(shoal);
          // The leading fish cross the rider at arm's length. Give these the
          // full loft, curved operculum, fin rays and domed cornea. Use the
          // regular shoal topology behind them and bound the vertex cost.
          if(j<4&&b.P.Num()<18750)Lagoon23::Place(b,pos,size*1.05,turn,phase,species);
          else if(j<9)Fish(b,pos,size,turn,phase,0,species);
          else Shoals23::Bait(b,pos,size*.87,turn,int(phase),true,false);
          occupied=true;++out->FishCount;
       }
    }
 }
 for(int group=0;group<(occupied?3:4);group++){
    const double x=left+14.+68.*rand(),y=right+14.+68.*rand();
    const auto home=Site(x,y);
    const double room=home.Pool-home.Floor;
    if(room<6.9||home.Pool>2300.f||rand()>(group?.772:.981))continue;
    const bool marine=home.Pool<.1f;
    const int species=(marine?0:2)+int(rand()>.5);
    const int kind23=marine?(group==3&&room>90.?6:gen.RandRange(0,5)):gen.RandRange(7,8);
    const double target=kind23==6?FMath::Min(84.+53.*rand(),room*.79):
       group?FMath::Min(11.+18.*rand(),room*.57):FMath::Min(5.+11.*rand(),room*.61);
    const double yaw=.3+5.67*rand(),size=(species==3?1.51:1.14)*(.84+.51*rand());
    const double seed=2.+int(rand()*17.);
    const int count=11+int(9.*rand());
    for(int j=0;j<count;j++){
       const double a=yaw+.245*ArcRand(gen);
       const FVector p=FVector(x,y,home.Pool-target)+Dir(yaw)*(ArcRand(gen)*8.9)+Dir(yaw+1.5707963)*(ArcRand(gen)*4.81)+Z*(1.92*ArcRand(gen));
       bool free=true;
       for(int k=0;k<8&&free;k++){
          const FVector q=p+Dir(k*.78539816)*7.75;
          auto probe=Site(q.X,q.Y);
          free=probe.Floor<p.Z-2.6&&probe.Pool>p.Z+2.3;
       }
       if(!free||Bed(p.X,p.Y)>p.Z-2.6)continue;
       const double bodySize23=size*(.822+.573*rand());
       if(j<(group==0?2:1)&&b.P.Num()<17400) Lagoon23::Place(b,p,bodySize23*1.14,a,seed,kind23);
       else if(j<4&&b.P.Num()<17300)Fish(b,p,bodySize23,a,seed,species,kind23);
       else Shoals23::Bait(b,p,bodySize23*.83,a,int(seed),marine,kind23==6);
       out->FishCount++;
    }
 }
 if(plant){
    if(basin&&b.P.Num()<15800)GardenBanks23(b,left,right,*out,false);
    Understory::Floor(*out,key);
 }
 return out;
}
}
