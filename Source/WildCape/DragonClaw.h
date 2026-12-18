#pragma once
#include "CoreMinimal.h"

namespace Eastern {
// Wrist space, metres. Inner and opposing hooks are deep and strong.
// The central toe reaches furthest, the outer ray braces the fan.
struct FDragonDigit {
 FVector Root,Hinge,Socket,Along,HingeAxis;
 double Width,Hook;
 static constexpr int First=8,Count=5,Palm=First+4*Count,Carpal=Palm+4;
 static constexpr double Sole=.466;
 // Reference centre line shared by the sculpt and the opposing digit's
 // clearance calculation. Wrist-space metres; u=0 at the nail bed.
 FVector Nail(double u)const{
    const double h=1.-u;
    return Socket+FVector::UpVector*.015+Hook*(Along*(.041*h*h*h+3.*.424*h*h*u+3.*.562*h*u*u+.234*u*u*u)
           +FVector::UpVector*(.002*h*h*h+3.*.112*h*h*u-3.*.284*h*u*u-.478*u*u*u));
 }
 static FDragonDigit Bind(double side,bool fore,int i){
    constexpr double angle[]={-46.,-12.,16.,55.,-148.};
    constexpr double length[]={.622,.868,.77,.51,.576};
    constexpr double girth[]={.138,.14,.121,.098,.151};
    constexpr double x[]={.121,.236,.202,.089,-.118};
    constexpr double y[]={-.226,-.066,.136,.26,-.127};
    constexpr double arch[]={.111,.144,.097,.064,.034};
    constexpr double size[]={1.10,1.0,.92,.78,1.145};
    double a=FMath::DegreesToRadians(angle[i]+(fore?0.:4.));
    FVector f(FMath::Cos(a),side*FMath::Sin(a),0.);
    FVector root(x[i],y[i]*side,i==4?-.124:-.183);
    double reach=length[i]*(fore?1.:.92);
    double r=girth[i]*(fore?1.:1.06);
    FVector hinge=root+f*(reach*.49)+FVector(0,0,arch[i]);
    FVector socket=root+f*reach;
    socket.Z=-Sole+1.46*r;
    return {root,hinge,socket,f,FVector::UpVector^f,r,size[i]*(fore?1.:.94)};
 }
};
}
