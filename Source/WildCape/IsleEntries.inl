// Explicit destinations rather than rails. The same location is used by
// the launch argument, the in-game shortcuts and the traversal test.
void AExplorer::IslandStart(int site){
    using M=Eastern::ETravel;
    struct FEntry{int Light;double X,Y,Z,Azimuth,Pitch,V;M Mode=M::Air;};
    static constexpr FEntry ports[]={
        {4,731.,722.,614.,152.,-2.62,35.},             // Mianlong lake
        {3,8513.,1981.,199.,-157.,1.,44.},           // East gorge, facing the falls
        {4,12397.,-3191.,263.,-133.,4.7,32.},       // Bamboo reach
        {3,-5677.,-8315.,3407.,-149.,-1.2,37.},       // Glacial source
        {4,-19320.,-3850.,1380.,-162.,-1.,54.},     // Old pines on the pass
        {3,-10200.,10630.,959.,-87.,1.1,31.},       // Rain court
        {4,-5010.,5455.,903.,162.,-10.5,34.},       // Spring overlook
        {3,13599.,12156.,29.,99.,.6,41.},           // Marine arch
        {3,10120.,10480.,30.,-166.,-.7,27.},        // Reed channels
        {4,13397.,13645.,-20.,101.,-1.,18.,M::Dive},// Coral ledge
        {4,-5408.,5590.,745.,178.,0.,12.,M::Swim},  // Thermal pool
        {4,29600.,-7731.,47.,18.,.5,51.},           // Moon gate
        {4,-11017.,10602.,970.,157.,-.5,31.},       // Karst galleries
        {4,-1270.,1230.,516.,6.,0.,15.,M::Dive},     // Sunken wood
        {4,-5360.,5552.,774.,166.,-1.,20.}          // Spring weirs
    };
    if(site<1||site>int(UE_ARRAY_COUNT(ports)))return;
    const auto& point=ports[site-1];
    auto& d=*Spirit;
    GotoView(point.Light);
    d.Place({point.X,point.Y,point.Z},point.Azimuth,point.Pitch);
    if(point.Mode!=M::Air){
        const double level=LQ::Datum(d.Head);
        d.Travel(point.Mode);
        d.Swim=1.;d.Sub=point.Mode==M::Dive?1.:0.;
        d.Head.Z=point.Mode==M::Dive?FMath::Max(double(Cape::Height(point.X,point.Y))+3.1,point.Z):level+1.14;
        d.DiveDepth=FMath::Max(0.,level-d.Head.Z);
        d.SeekingDepth=false;
    }
    d.Desired=d.Speed=d.SightSpeed=point.V;
    d.Prime();d.Cut(0);
    UE_LOG(LogTemp,Display,TEXT("ISLAND_DEPART %d x=%.1f y=%.1f z=%.1f mode=%d"),site,d.Head.X,d.Head.Y,d.Head.Z,int(d.Mode));
}
