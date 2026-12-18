// Ridge coordinates use the local long and short axes of each mountain.
// Height and drainage are baked once and shared by Nanite and flight.
struct FDividePoint { float X,Y,H; };
constexpr FDividePoint Ranges[RangeCount][9]={
 {{-.98f,.13f,.03f},{-.69f,-.08f,.42f},{-.5f,.11f,.73f},{-.24f,.22f,.54f},{-.05f,.07f,1.f},{.21f,-.17f,.68f},{.46f,-.07f,.82f},{.63f,.2f,.35f},{.9f,.36f,.09f}},
 {{-.91f,-.25f,.16f},{-.77f,-.16f,.47f},{-.54f,.18f,.37f},{-.25f,.33f,.89f},{.02f,.19f,.65f},{.22f,.13f,.46f},{.46f,-.13f,1.f},{.73f,-.27f,.32f},{1.f,-.4f,.06f}},
 {{-.94f,-.4f,.07f},{-.8f,-.29f,.3f},{-.63f,-.12f,.62f},{-.41f,-.08f,.54f},{-.18f,.14f,.84f},{.12f,.16f,.6f},{.33f,.28f,1.f},{.59f,.16f,.59f},{.94f,-.16f,.12f}},
 {{-.83f,-.17f,.11f},{-.68f,-.39f,.72f},{-.47f,-.29f,.81f},{-.28f,-.02f,.66f},{-.08f,.27f,.86f},{.15f,.34f,1.f},{.39f,.21f,.74f},{.55f,.05f,.33f},{.93f,-.26f,.13f}},
 {{-1.f,.14f,.04f},{-.66f,-.15f,.47f},{-.48f,-.23f,.88f},{-.26f,.01f,.65f},{-.08f,.15f,.91f},{.14f,.05f,1.f},{.29f,-.16f,.54f},{.59f,-.24f,.74f},{.97f,.27f,.08f}},
 {{-.98f,.23f,.09f},{-.73f,.27f,.36f},{-.48f,.2f,.56f},{-.23f,.11f,.79f},{.02f,-.12f,.45f},{.23f,-.16f,.77f},{.39f,-.21f,1.f},{.64f,.07f,.63f},{1.f,.17f,.04f}}
};
void BakeWatersheds(){
 constexpr int size=NX*NY;
 Watersheds.SetNumUninitialized(size*RangeCount);
 ParallelFor(RangeCount,[=](int id){
    const auto& a=Isles[id+2];
    struct FRun{float X,Y,U,V,Inv,Alt,Drop,Grad;};
    TArray<FRun> lines;
    auto divide=[&](FDividePoint p,FDividePoint q,float width){
       float u=(q.X-p.X)*a.L,v=(q.Y-p.Y)*a.W;
       lines.Add({p.X*a.L,p.Y*a.W,u,v,1.f/(u*u+v*v),p.H*a.H,(q.H-p.H)*a.H,a.H/(a.W*width)});
    };
    const auto& nodes=Ranges[id];
    for(int k=0;k<8;++k)divide(nodes[k],nodes[k+1],1.03f+.105f*FMath::Sin(2.f*k+id));
    FRandomStream rng(9313+id*4737);
    for(int k=1;k<=7;k++)for(float sign:{-1.f,1.f}){
       const auto node=nodes[k];
       float dx=(node.X<0?-.14f:.14f)+rng.FRandRange(-.154f,.154f);
       float y=sign*rng.FRandRange(.51f,1.09f);
       if((node.Y-y)*sign>-.39f)continue;
       FDividePoint mid{node.X+dx*.52f,FMath::Lerp(node.Y,y,rng.FRandRange(.35f,.65f)),node.H*rng.FRandRange(.44f,.85f)};
       FDividePoint end{mid.X+dx*.62f+rng.FRandRange(-.13f,.13f),y,rng.FRandRange(.019f,.15f)};
       divide(node,mid,.902f);divide(mid,end,.79f);
       if(k%2)divide(mid,{mid.X-dx*.43f,end.Y*.87f,.085f},.71f);
    }
    TArray<float> level,firmness,rain,change;
    for(auto* p:{&level,&firmness,&rain,&change})p->SetNumUninitialized(size);
    TArray<int> order;order.Reserve(size/2);rain.Init(1.f,size);
    for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){
       const int k=j*NX+i;
       float x=(i-NX/2)*Cell,y=(j-NY/2)*Cell;
       float m=x+id*1315,n=y-id*789;
       float u=x+133*T(m,n,611)+46*T(n,m,229)+11*T(m,n,87);
       float v=y+144*T(n,m,654)+54*T(m,-n,235)+15*T(n,m,79)+4*T(m,n,36);
       float z=-540.f;
       for(const auto& line:lines){
          float dx=u-line.X,dy=v-line.Y;
          float t=S((dx*line.U+dy*line.V)*line.Inv);
          float du=dx-line.U*t,dv=dy-line.V*t;
          float dist=FMath::Sqrt(du*du+dv*dv+961.f)-31.f;
          float h=line.Alt+line.Drop*t;
          float run=dist*line.Grad;
          // Slopes flatten as they leave the crest. The lee side has a
          // longer, forested runout and the exposed side a steeper face.
          float exposed=S(.47f+.64f*FMath::Sin((v+.23f*u)/790.f+id*2.41f));
          float d=run*(.92f+.24f*exposed);
          float cross=h-d+.245f*FMath::Min(d,1.36f*h)*FMath::Min(d/(h+1.f),1.36f);
          cross-=.29f*FMath::Max(0.f,d-1.18f*h);
          // Cliff-foot fans join into a tapered coastal shelf.
          float foot=.295f*h+31.f-.154f*run-.101f*dist;
          z=Join(z,Join(cross,foot,77.f),66.f);
       }
       float alt=Ramp(16.f,496.f,z);
       float band=.41f*m-.74f*n+31*T(m,n,133);
       float stratum=FMath::Sin((z+band)*.125f+1.4f*T(n,m,43));
       firmness[k]=S(.56f+.165f*stratum+.53f*T(n,m*.53f,126)+.36f*T(m,-n,241));
       float crags=101*(.285f-FMath::Abs(T(u*.64f,n,157)))+62*T(n,m,262)+36*(.28f-FMath::Abs(T(m*.47f,n,71)));
       z+=alt*(crags+11*T(m,n,36)+3.9f*stratum);
       z+=16*T(n,m,115)+7*T(m,n,58)+2.77f*T(m,n,18)+1.1f*T(n,m,9);
       float beach=Ramp(-31,62,z);
       z=FMath::Lerp(z*.70f,z,beach);
       float border=FMath::Min((NX/2)*Cell-FMath::Abs(x),(NY/2)*Cell-FMath::Abs(y));
       // Keep all exposed rock clear of the rectangular storage boundary.
       // Cut deep, asymmetric inlets between low headlands. A shallow shelf
       // steepens inland, then disappears beneath the original divides.
       const float side=(y>0.f?1.f:-1.f);
       const float gouge=FMath::Sin(.00293f*m+1.26f*side+1.53f*T(m,n,580.f));
       const float notch=FMath::Cos(.00695f*n+.00892f*m+2.83f*T(n,m,394.f));
       const float bay=FMath::Clamp(482.f+226.f*gouge+119.f*notch+
            346.f*T(m+77.f,n,507.f)+117.f*T(n,m,174.f)+45.f*T(n,m,72.f),142.f,967.f);
       const float reach=border-bay;
       const float bank=FMath::Max(0.f,reach);
       const float fan=reach*(.274f+.051f*gouge+.21f*T(n,m,215.f))+.00069f*bank*bank
          +14.f*T(n+153.f,m,101.f)+7.f*T(m,n,52.f)+2.81f*T(n,m,19.f);
       z=FMath::Lerp(-Join(-z,-fan,63.f),z,Ramp(1070.f,1550.f,border));
       level[k]=FMath::Lerp(-124.f,FMath::Max(-124.f,z),Ramp(0,121,border));
       if(level[k]>7.f)order.Add(k);
    }
    const int step[]={-1,1,NX,-NX,-NX-1,NX-1,NX+1,1-NX};
    for(int iter=0;iter<9;iter++){
       order.Sort([&](int left,int right){return level[left]>level[right];});
       for(int k:order){rain[k]=1.f;change[k]=0.f;}
       for(int k:order){
          float fall[8],sum=0,grade=0;
          for(int b=0;b<8;++b){
             float slope=FMath::Max(0.f,level[k]-level[k+step[b]])*(b<4?1.f:.7071f)/Cell;
             grade=FMath::Max(grade,slope);
             fall[b]=slope*slope*slope;sum+=fall[b];
          }
          if(sum<.00001f)continue;
          for(int b=0;b<8;++b){
             int dst=k+step[b];
             if(level[dst]>7.f)rain[dst]+=.992f*rain[k]*fall[b]/sum;
          }
          float flow=FMath::Min(12.f,FMath::Pow(rain[k],.418f)-.72f);
          change[k]=-Cell*.285f*flow*Ramp(16,164,level[k])*(1.24f-.64f*firmness[k])*FMath::Min(1.54f,grade);
       }
       for(int k:order)level[k]+=change[k];
       for(int r=0;r<2;r++)for(int k:order){
          float repose=Cell*(.62f+.74f*firmness[k]+.36f*Ramp(433,1120,level[k]));
          float damage=0;int low=k;
          for(int b=0;b<8;b++){
             int y=k+step[b];
             float d=level[k]-level[y]-repose*(b<4?1.f:1.4142f);
             if(d>damage){damage=d;low=y;}
          }
          level[k]-=.4f*damage;level[low]+=.14f*damage;
       }
    }
    float summit=0.f;int dry=0;
    for(int k=0;k<size;++k){
       Watersheds[size*id+k]=int16(FMath::RoundToInt(level[k]*8));
       summit=FMath::Max(summit,level[k]);dry+=int(level[k]>0.f);
    }
    UE_LOG(LogTemp,Display,TEXT("DIVIDE id=%d top=%.1f land=%.3f"),id,summit,dry*Cell*Cell*1.e-6);
 });
 TArrayView<const uint8> data(reinterpret_cast<const uint8*>(Watersheds.GetData()),Watersheds.Num()*2);
 if(!FFileHelper::SaveArrayToFile(data,*RangeFile()))UE_LOG(LogTemp,Fatal,TEXT("Cannot save relief"));
}
