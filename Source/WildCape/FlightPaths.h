#pragma once
#include "CoreMinimal.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"

// Main-island flight clearings. Metres, positive Y south. The index is rebuilt
// only on world load. No projections or compulsory headings in normal flight.
namespace LongqiPaths {
struct FMark {
 FVector2D XY{};
 double Width=0., Along=0.;
 int Line=-1,Group=-1;
};
struct FSection {
 FVector2D A,D;
 double Inv;
 int End;
};
struct FSite {
 int Line=-1,Group=-1;
 double Distance=99999.,Width=0.,Along=0.,Left=0.;
 double Margin() const {return Distance-Width;}
};
inline TArray<FMark> Points;
inline TArray<FSection> Runs;
inline TMap<FIntPoint,TArray<int>> Bins;
inline bool Baseline=false;
inline FIntPoint Cell(double x,double y){
 return {FMath::FloorToInt32(x/192.),FMath::FloorToInt32(y/192.)};
}
inline bool Init(){
 Points.Reset();Runs.Reset();Bins.Reset();
 Baseline=FParse::Param(FCommandLine::Get(),TEXT("PathsBaseline"));
 TArray<FString> rows;
 if(!FFileHelper::LoadFileToStringArray(rows,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Airways.txt"))))return false;
 TArray<FString> args;
 for(auto& row:rows){
    if(row.IsEmpty())continue;
    row.ParseIntoArrayWS(args);
    if(args.Num()!=6)return false;
    FMark cur{{FCString::Atod(*args[2]),FCString::Atod(*args[3])},FCString::Atod(*args[4]),FCString::Atod(*args[5]),FCString::Atoi(*args[0]),FCString::Atoi(*args[1])};
    const int end=Points.Add(cur);
    if(!end||Points[end-1].Line!=cur.Line)continue;
    const auto& prev=Points[end-1];
    const auto d=cur.XY-prev.XY;
    if(d.SizeSquared()<.01||cur.Along<=prev.Along)return false;
    const int id=Runs.Add(FSection{prev.XY,d,1./d.SizeSquared(),end});
    const double r=FMath::Max(cur.Width,prev.Width)+93.;
    const FIntPoint a=Cell(FMath::Min(cur.XY.X,prev.XY.X)-r,FMath::Min(cur.XY.Y,prev.XY.Y)-r);
    const FIntPoint b=Cell(FMath::Max(cur.XY.X,prev.XY.X)+r,FMath::Max(cur.XY.Y,prev.XY.Y)+r);
    for(int x=a.X;x<=b.X;++x)for(int y=a.Y;y<=b.Y;++y)Bins.FindOrAdd(FIntPoint(x,y)).Add(id);
 }
 UE_LOG(LogTemp,Display,TEXT("AIRWAYS vertices=%d segments=%d cells=%d baseline=%d"),Points.Num(),Runs.Num(),Bins.Num(),Baseline);
 return Points.Num()>0&&Points.Num()-Runs.Num()==16;
}
inline FSite Sample(double x,double y){
 FSite q;
 const auto* list=Bins.Find(Cell(x,y));
 if(!list)return q;
 for(const int i:*list){
    const auto& s=Runs[i];
    const FVector2D offset=FVector2D(x,y)-s.A;
    const double t=FMath::Clamp((offset|s.D)*s.Inv,0.,1.);
    const auto& b=Points[s.End];const auto& a=Points[s.End-1];
    const double w=a.Width+t*(b.Width-a.Width);
    const double dist=(offset-s.D*t).SizeSquared();
    const double limit=FMath::Min(90.,q.Margin())+w;
    if(limit<=0.||dist>=limit*limit)continue;
    q={b.Line,b.Group,FMath::Sqrt(dist),w,a.Along+(b.Along-a.Along)*t,s.D.X*offset.Y-s.D.Y*offset.X};
 }
 return q;
}
inline bool At(int line,double along,FVector2D& pos,FVector2D& dir){
 for(const auto& s:Runs){
    const auto& b=Points[s.End];const auto& a=Points[s.End-1];
    if(b.Line!=line||along>b.Along||along<a.Along)continue;
    pos=s.A+s.D*((along-a.Along)/(b.Along-a.Along));
    dir=s.D.GetSafeNormal();return true;
 }
 return false;
}
}
