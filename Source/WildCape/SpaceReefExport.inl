// Editor only. Gather the actual static opaque triangles from the same
// page builders used on device. Dynamic swimmers and soft vegetation should
// never leave permanent silhouettes on the sand.
static void ExportSpaceReef(){
 TArray<FVector3f> points;
 points.Reserve(3300000);
 int groundCount=0,nearCount=0,farCount=0;
 auto add=[&](const FBrush& b,bool soil,int& count){
    for(int i=0;i+2<b.I.Num();i+=3){
       const int a=b.I[i],c=b.I[i+1],e=b.I[i+2];
       if(!soil){
          if(!b.UV.IsValidIndex(a)||b.UV[a].X<.0||b.UV[a].X>.48)continue;
       }
       const FVector p=b.P[a]*.01;
       if(p.X<17590.||p.X>18380.||p.Y< -3665.||p.Y> -3240.||p.Z>1.||p.Z< -61.)continue;
       points.Emplace(p);points.Emplace(b.P[c]*.01);points.Emplace(b.P[e]*.01);
       ++count;
    }
 };
 for(int y=-13;y<=-12;++y)for(int x=61;x<=63;++x){
    auto root=MakeCell({x,y},true,true,false);
    add(root->Soil,true,groundCount);
    Shoals23::Range(*root,{x,y});
    add(root->Reef[0],false,farCount);
 }
 for(int y=-39;y<=-34;++y)for(int x=183;x<=191;++x){
    const auto site=Pools21::Pool({x,y},false);add(site->Batch,false,nearCount);
 }
 const auto path=FPaths::ProjectSavedDir()/TEXT("CoralShelf.f32");
 const bool saved=FFileHelper::SaveArrayToFile(TArrayView<const uint8>(
    reinterpret_cast<const uint8*>(points.GetData()),points.Num()*sizeof(FVector3f)),*path);
 UE_LOG(LogTemp,Display,TEXT("XR_BAKE_REEF terrain=%d far=%d near=%d saved=%d %s"),
    groundCount,farCount,nearCount,saved,*path);
}
