    // Fine, irregular hummocks remain underneath the tall flowers. At
    // speed the tile budget and turn-ahead logic are shared with the verge.
    if(extend&&GrassClumps.Num()==2&&WetBankLeaf){
       FList tussocks[2];
       FRandomStream seq(GetTypeHash(tile)^0x33471f);
       const float west=tile.X*PatchSide,north=tile.Y*PatchSide;
       const bool inner=west>-6560&&west<5650&&north>1520&&north<12830;
       const int density=inner?10:7;
       for(int sy=0;sy<density;sy++)for(int sx=0;sx<density;sx++){
          const float x=west+(sx+seq.FRand())*(PatchSide/density);
          const float y=north+(sy+seq.FRand())*(PatchSide/density);
          const float h=Height(x,y);
          if(h<1.31||h>2380.f||h<LQ::Water(x,y)+.31)continue;
          const FVector biome=LQ::Habitat(x,y);
          if(LQ::Icefield::Has(x,y)&&(h>1910.f||biome.Z>.183))continue;
          const float open=inner?Ramp(.014f,.266f,biome.Z):0.f;
          const float grain=T(x,y,31.f)+.47f*T(y,x,12.f);
          const double chance=.51+.36*open-.36*biome.Y+grain*.52;
          if(seq.FRand()>chance)continue;
          const FVector normal=Face(x,y,4.);
          if(normal.Z<.859)continue;
          if(LQ::Rimstone::Has(x,y)&&LQ::Rimstone::Deposits[3*LQ::Rimstone::Nearest(x,y)]>81)continue;
          const FQuat tilt=FQuat::FindBetweenNormals(FVector::UpVector,normal);
          const double scale=seq.FRandRange(.79,1.39);
          const double tall=FMath::Clamp(.81+.21*grain+.16*open-.33*biome.Y,.44,1.06)*seq.FRandRange(.77,1.19);
          int sort=grain>.19||seq.FRand()<.146;
          tussocks[sort].Emplace(tilt*FQuat(FVector::UpVector,seq.FRand()*UE_TWO_PI),M(x,y,h-.017),FVector(scale,scale*seq.FRandRange(.76,1.13),tall));
       }
       for(int kind=0;kind<2;kind++)if(auto* q=Stand(this,GrassClumps[kind],tussocks[kind],23500,true)){
          q->SetMaterial(0,WetBankLeaf);
          q->SetCastShadow(false);q->SetWorldPositionOffsetDisableDistance(12500);
          components.Add(q);
       }
    }
