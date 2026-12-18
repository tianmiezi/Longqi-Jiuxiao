// The vault replaces a band of the baked cliff where it crossed the flight
// volume. No scenery cone or camera cut is used for the interior.
void BuildGrotto(FPoolMesh& rock,FPoolMesh& film,FPoolMesh& water,FPoolMesh& vines){
 using namespace LQ::Grotto;
 FRandomStream rng(193717);
 auto surface=[&](int nx,int ny,auto at){
    const int base=rock.Vert.Num();
    for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
       FVector p=at(double(i)/nx,double(j)/ny);
       int k=rock.Add(p,FVector::UpVector,FColor::White,p.X*.1,p.Z*.1);
       if(i&&j)rock.Quad(k-nx-2,k-nx-1,k-1,k);
    }
    for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
       int k=base+j*(nx+1)+i;
       FVector a=rock.Vert[k+(i<nx)]-rock.Vert[k-(i>0)];
       FVector b=rock.Vert[k+(j<ny)*(nx+1)]-rock.Vert[k-(j>0)*(nx+1)];
       rock.N[k]=(a^b).GetSafeNormal(1.e-8,FVector::UpVector);
       rock.Tan[k]=FProcMeshTangent(a.GetSafeNormal(),false);
    }
 };
 // Lake floor and the outside of the vaulted lip, both embedded in the rim.
 surface(93,109,[](double u,double v){
    double y=1050.+180.*v,x=6420.+u*(LQ::Reach::LipX(6500.,y-1176.)-6420.);
    double z=FMath::Max(436.,double(Height(x,y))-.31);
    return FVector(x,y,z);
 });
 auto section=[](double a,double b){
    double x=6388.+a*169.;
    for(int j=0;j<3;j++)x=6388.+a*(Rim(Centre(x)+b*Width(x))-6388.);
    const double y=Centre(x)+b*Width(x);
    return FVector(x,y,0.);
 };
 // The ceiling is one folded surface. Break horizontal bedding with radial
 // ribs, pendant fractures and the roots of a collapsed skylight.
 surface(183,112,[&](double u,double v){
    FVector p=section(u,2.15*(.5-v));
    double z=Crown(p.X,p.Y);
    p.Z=z-1.61*FMath::Abs(T(p.X,p.Y,2.84))+.76*T(p.X+10.,p.Y,1.82);
    return p;
 });
 surface(184,114,[&](double u,double v){
    FVector p=section(u,2.23*(v-.5));
    p.Z=Bottom(p.X,p.Y)+.17*T(p.X,p.Y,1.1);return p;
 });
 for(double sign:{-1.,1.}){
    surface(162,56,[&](double u,double v){
       FVector p=section(u,sign);
       double z=298.+64.*v;
       const double ledge=z+.14*p.X+1.5*T(z,p.X,9.);
       double scale=4.7*T(p.X,z,12.)+1.8*FMath::Clamp(4.*T(p.X*.33,ledge,3.3),-1.,1.);
       p.Y+=sign*(scale+.49*T(z,p.X,1.52));
       p.Z=z;
       return p;
    });
 }
 // Terminate the rear of the chamber in folded stone, sinking both
 // edges into the side walls before the plan-view section pinches out.
 surface(64,46,[](double u,double v){
    double y=1096.+u*94.,z=289.+v*90.;
    double x=6395.+6.*T(y,z,12.)+2.4*T(y,z,4.6)+.019*FMath::Square(y-1144.);
    return FVector(x,y,z);
 });
 // Buttresses on both sides seat the lip in the cliff. The recessed shelf
 // below the entrance falls away to the main basin.
 for(int cap=0;cap<2;cap++){
    surface(146,63,[&](double u,double v){
       double y=1039.+238.*u;
       double x=Rim(y),z=cap?Crown(x,y)-3.:Bottom(x,y)+2.9;
       double width=Ramp(41.,68.,FMath::Abs(y-Centre(x)));
       z+=cap?87.*v:-83.*v;
       x-=FMath::Pow(v,1.7)*71.+width*23.;
       x+=v*(16.*T(y,z,14.)-8.*FMath::Abs(T(y,z,5.)));
       return FVector(x,y,z);
    });
 }
 for(double side:{-1.,1.}){
    surface(56,98,[&](double u,double v){
       double z=240.+190.*v;
       double y=1141.+side*(43.+u*59.);
       double x=Rim(y)-32.*u+5.*T(y,z,12.)-11.*T(y,z,24.)+2.*T(y,z,3.1);
       return FVector(x,y,z);
    });
 }
 // Secondary curtain spilling over the local sill. The subdued surface uses
 // the same Single Layer Water shader as the river for real reflections.
 for(int j=0;j<=76;j++)for(int i=0;i<=136;i++){
    double x=6398.+i*(165./136.),y=Centre(x)+(j/38.-1.)*Width(x);
    x=FMath::Min(x,Rim(y)-1.);
    int k=water.Add({x,y,309.6},FVector::UpVector,FColor(0,119,0,255),x*.01,y*.01);
    if(i&&j)water.Quad(k-138,k-137,k-1,k);
 }
 for(int side:{-1,1})for(int j=0;j<145;j++){
    double x=rng.FRandRange(6400.,6556.);
    double q=rng.FRandRange(.52,1.);
    double y=Centre(x)+side*Width(x)*q;
    double z=Bottom(x,y),r=.46+FMath::Square(rng.FRand())*(q>.78?6.7:2.3);
    Tor(rock,{x,y,z-.52*r},1.39*r,r,1.24*r,-.28,rng.RandRange(0,991));
 }
 for(int i=0;i<92;i++){
    const double y=rng.FRandRange(1092.,1193.),x=Rim(y)-rng.FRandRange(0.,13.);
    const double z=Crown(x,y);
    const double edge=Ramp(17.,46.,FMath::Abs(y-1141.));
    double r=rng.FRandRange(.7,2.5)+edge*2.;
    const double tip=z-r*(1.15+.67*edge);
    surface(13,9,[&](double u,double v){
       const double a=2.*UE_DOUBLE_PI*u,groove=.91+.14*FMath::Sin(5.*a+i)+.09*FMath::Cos(3.*a-i);
       double radius=r*groove*(.06+FMath::Pow(v,.61)*1.24);
       return FVector(x+1.41*radius*FMath::Cos(a)+r*.34*v,y+radius*FMath::Sin(a),tip+r*3.1*v+v*.36*FMath::Sin(4.*a));
    });
    if(i%3||FMath::Abs(y-1141.)<11.)continue;
    // Drops from split seams run into the little pool before spilling over.
    const double wide=rng.FRandRange(.06,.35),fall=FMath::Sqrt(FMath::Max(1.,(z-307.)/4.905));
    for(int j=0;j<=39;j++)for(int k=0;k<3;k++){
       double age=j/39.,t=fall*age;
       FVector p(x+.36*age*age,y+(k-1)*wide*(1.+age*.9)+.18*FMath::Sin(5.*age+i),z-4.905*t*t);
       int a=film.Add(p,FVector::ForwardVector,FColor(k==1?171:0,115,i*2,255),y+(k-1)*.47,t);
       if(j&&k)film.Quad(a-4,a-1,a-3,a);
    }
 }
 // A low sill holds the shallow mirror pool. Only the three eroded
 // notches discharge, in the same coordinates as the wetted rock apron.
 for(int i=0;i<92;i++){
    double y=1095.+i+rng.FRandRange(-.29,.29);
    const double notch=FMath::Min3(FMath::Abs(y-1144.)-4.5,FMath::Abs(y-1132.)-2.4,FMath::Abs(y-1163.)-1.7);
    double shoulder=Ramp(0.,4.,notch);
    const double x=Rim(y)-2.3+1.74*T(y,42.,6.);
    double r=rng.FRandRange(1.4,3.7);
    Tor(rock,{x,y,303.4},r*1.42,r*.68,5.34+shoulder*(2.8+1.85*T(y,413.,9.)),.09,i*6);
 }
 for(const FVector2D slot:{FVector2D(1144.,5.7),FVector2D(1132.,3.1),FVector2D(1163.,2.05)}){
    for(int j=0;j<=52;j++)for(int i=0;i<=20;i++){
       const double q=i*.1-1.,t=j*.071-.34,u=FMath::Max(0.,t);
       const double y=slot.X+q*slot.Y;
       double x=Rim(y)-2.+t*(5.8+.64*T(y,814.,5.));
       const double z=309.89-4.905*u*u+.115*T(y,t*9.,2.);
       int a=film.Add({x,y,z},FVector(u*9.81,0.,5.8).GetSafeNormal(),FColor(231*Ramp(1.,.62,FMath::Abs(q)),132,201,255),y,t);
       if(i&&j)film.Quad(a-22,a-1,a-21,a);
    }
 }
 // Irregular hanging mats; leave the central flight slot clear.
 for(int i=0;i<105;i++){
    double y=1141.+(i%2?1.:-1.)*rng.FRandRange(22.,48.);
    double x=Rim(y)-rng.FRandRange(2.,22.),z=Crown(x,y)+.68;
    const double l=2.3+9.*FMath::Square(rng.FRand())+4.*T(x,y,14.);
    const double width=rng.FRandRange(.04,.19);
    for(int j=0;j<=13;j++){
       double u=j/13.;
       FVector a(x+.22*FMath::Sin(i+u*8.),y+.49*FMath::Cos(i+u*3.4),z-u*l);
       for(int k=0;k<=4;k++){
          FVector n=FRotator(0.,k*90.,0.).Vector();
          int v=vines.Add(a+n*width*(1.-.85*u),n,FColor(75,133,18,255),k*.2,u*l);
          if(j&&k)vines.Quad(v-6,v-5,v-1,v);
       }
    }
 }
}

// One continuous body of water, broken up in depth by faster and slower
// threads on both faces. Y is material distance, T is ballistic age.
#include "Torrent.inl"
// Ferns grow back from the splash zone and on the upper edge of the sill.
// Use the island's meshed fronds here because the normal height sampler
// sees the hanging lake nearly 160 m above this second storey.
void GrottoFerns(AExplorer* owner){
 FRandomStream rng(61031);
 TArray<FTransform> plants[3];
 for(double side:{-1.,1.})for(int i=0;i<84;i++){
    double x=rng.FRandRange(6454.,6551.);
    double w=LQ::Grotto::Width(x);
    double y=LQ::Grotto::Centre(x)+side*rng.FRandRange(17.,w-2.);
    if(LQ::Grotto::Bottom(x,y)<309.9||x>LQ::Grotto::Rim(y)-4.)continue;
    for(int k=0;k<6;k++){
       double a=x+rng.FRandRange(-2.,2.),b=y+rng.FRandRange(-2.,2.),z=LQ::Grotto::Bottom(a,b);
       if(z<309.7)continue;
       int kind=k?int(k%2):2;
       double h=rng.FRandRange(1.15,3.2)*(kind==2?.51:1.);
       plants[kind].Emplace(FRotator(rng.FRandRange(-17.,17.),rng.FRandRange(-180.,180.),0.),M(a,b,z-.12),FVector(h,h,h));
    }
 }
 for(int i=0;i<3;i++)if(plants[i].Num()){
    auto* mesh=IslandShape(FString::Printf(TEXT("Thicket_%02d"),i==2?6:i));
    if(!mesh)continue;
    auto* group=NewObject<UInstancedStaticMeshComponent>(owner);
    group->SetupAttachment(owner->GetRootComponent());group->SetStaticMesh(mesh);
    group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    group->SetCanEverAffectNavigation(false);group->InstancingRandomSeed=4672+i;
    group->SetCullDistances(21000,34000);group->RegisterComponent();
    group->AddInstances(plants[i],false,false,false);
 }
}
