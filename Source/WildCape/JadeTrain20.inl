// Copy the original bind vertices at all shared edges. Both halves
// evaluate the same joint and interpolation weight at a segment seam.
namespace {
template<class Key>
TArray<Eastern::FSection> PartitionSurface20(const Eastern::FSection& raw,int count,Key key,bool fixed){
 TArray<Eastern::FSection> parts;parts.SetNum(count);
 TArray<TArray<int32>> groups;groups.SetNum(count);
 for(int i=0;i<raw.Indices.Num();i+=3){
    const auto* tri=raw.Indices.GetData()+i;
    groups[FMath::Clamp(key(tri),0,count-1)].Append(tri,3);
 }
 TArray<int32> remap;
 for(int k=0;k<count;k++){
    auto& g=parts[k];const auto& source=groups[k];
    if(source.Num()==0)continue;
    remap.Init(-1,raw.Bind.Num());g.Indices.Reserve(source.Num());
    for(int v:source){
       int32& ref=remap[v];
       if(ref<0){
          ref=g.Color.Num();g.Color.Add(raw.Color[v]);g.UV.Add(raw.UV[v]);
          if(fixed){
             g.Position.Add(raw.Position[v]);g.Normal.Add(raw.Normal[v]);g.Tangent.Add(raw.Tangent[v]);
          }else{
             const auto& b=raw.Bind[v];g.Bind.Add(b);
             const int j=FMath::Clamp(int(b.Distance),0,591);
             g.LowLink=int16(FMath::Min(int(g.LowLink),j));
             g.HighLink=int16(FMath::Max(int(g.HighLink),j+1));
             g.Radial=FMath::Max(g.Radial,b.Local.Size());
          }
       }
       g.Indices.Add(ref);
    }
    if(!fixed){
       g.Position.SetNumZeroed(g.Bind.Num());g.Normal.SetNumUninitialized(g.Bind.Num());g.Tangent.SetNum(g.Bind.Num());
    }
 }
 return parts;
}
void SplitTrain20(Eastern::FCloudDragon& d,Eastern::FSection& body,Eastern::FSection& mane,UMaterialInterface* material){
 d.Train.Reset();
 d.MobileFaces=(body.Indices.Num()+mane.Indices.Num())/3;
 d.MobileVerts=body.Bind.Num()+mane.Bind.Num();
 int32 total=0;
 for(auto* raw:{&body,&mane}){
    auto segments=PartitionSurface20(*raw,12,[&](const int32* tri){
       const float u=(raw->Bind[tri[0]].Distance+raw->Bind[tri[1]].Distance+raw->Bind[tri[2]].Distance)/3.f;
       return u<14.?0:1+int((u-14.)/54.);
    },false);
    for(auto& g:segments)if(!g.Indices.IsEmpty()){
       total+=g.Indices.Num()/3;
       d.Mesh->SetMaterial(d.Train.Num(),material);
       d.Train.Add(MoveTemp(g));
    }
 }
 check(total==d.MobileFaces);
 d.Scales=Eastern::FSection{};d.Silk=Eastern::FSection{};
 d.MobileVerts=0;
 for(const auto& g:d.Train)d.MobileVerts+=g.Bind.Num();
 UE_LOG(LogTemp,Display,TEXT("XR_SECTIONS20 batches=%d verts=%d faces=%d"),d.Train.Num(),d.MobileVerts,total);
}
}
