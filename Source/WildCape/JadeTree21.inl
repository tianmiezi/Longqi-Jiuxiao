// Local trees on the main island. The immutable bank is read once before
// terrain workers start. No file IO, branch loft or per-tree UObject in flight.
namespace Timber21 {
struct FNode { float X,Y,Z,U,V; FColor Light; };
static_assert(sizeof(FNode)==24);
struct FForm { TArray<FNode> Nodes; TArray<uint16> Index; };
TArray<FForm> Forms;
bool Load(){
 if(Forms.Num()==56)return true;
 TArray<uint8> bytes;
 if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("XRAtlas/Branches21.lqh")))||bytes.Num()<12)return false;
 const auto* h=reinterpret_cast<const uint32*>(bytes.GetData());
 if(h[0]!=0x31514c42u||h[1]!=56||FCrc::MemCrc32(bytes.GetData()+12,bytes.Num()-12)!=h[2])return false;
 TArray<FForm> parsed;parsed.SetNum(56);
 int off=12;
 for(auto& mesh:parsed){
    if(off+8>bytes.Num())return false;
    int32 counts[2];FMemory::Memcpy(counts,bytes.GetData()+off,8);off+=8;
    const int nv=counts[0],ni=counts[1];
    if(nv<3||nv>512||ni<3||ni>1800||ni%3||off+24*nv+2*ni>bytes.Num())return false;
    mesh.Nodes.SetNumUninitialized(nv);mesh.Index.SetNumUninitialized(ni);
    FMemory::Memcpy(mesh.Nodes.GetData(),bytes.GetData()+off,24*nv);off+=24*nv;
    FMemory::Memcpy(mesh.Index.GetData(),bytes.GetData()+off,2*ni);off+=2*ni;
    for(auto i:mesh.Index)if(i>=nv)return false;
 }
 if(off!=bytes.Num())return false;
 Forms=MoveTemp(parsed);
 UE_LOG(LogTemp,Display,TEXT("XR_BRANCHES21 variants=%d bytes=%d"),Forms.Num(),off);
 return true;
}
void Instance(FBrush& b,const FVector& p,double h,int k,double sun,double spin,FRandomStream& g){
 const int choice=FMath::Clamp(int(spin*(4./UE_DOUBLE_PI)),0,7);
 const auto& mesh=Forms[k*8+choice];
 const double angle=ArcRand(g)*.398;
 const double reach=h*(k==2||k==5?.81:1.08)*(.888+.195*g.FRand());
 const double ax=FMath::Cos(angle)*reach,ay=FMath::Sin(angle)*reach;
 const int gain=int((.56+.54*sun)*(.94+.12*g.FRand())*256.);
 const int first=b.P.Num(),count=mesh.Nodes.Num();
 b.P.AddUninitialized(count);b.C.AddUninitialized(count);b.UV.AddUninitialized(count);
 for(int i=0;i<count;i++){
    const auto& n=mesh.Nodes[i];
    b.P[first+i]=FVector(p.X+ax*n.X-ay*n.Y,p.Y+ax*n.Y+ay*n.X,p.Z+h*n.Z)*100.;
    b.UV[first+i]=FVector2D(n.U,n.V);
    const auto& c=n.Light;
    b.C[first+i]=FColor(uint8(FMath::Min(255,(gain*c.R)>>8)),uint8(FMath::Min(255,(gain*c.G)>>8)),uint8(FMath::Min(255,(gain*c.B)>>8)),255);
 }
 const int at=b.I.AddUninitialized(mesh.Index.Num());
 for(int i=0;i<mesh.Index.Num();i++)b.I[at+i]=first+mesh.Index[i];
}
}
