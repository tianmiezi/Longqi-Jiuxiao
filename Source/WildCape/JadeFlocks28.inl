// Per-habitat ranges include the whole path. Keep the same timebase
// through a stop, so following an animal does not restart its swim.
 if(!Remote&&!SkipSurface&&eye.Z<104.&&eye.Z> -106.){
    static const FVector2D gardens[]={{18090.,-3870.},{17920.,-3390.},{16050.,1100.},{18200.,-3600.},
       {-14000.,-14225.},{17400.,0.},{-1221.,15150.},{14325.,12750.}};
    for(auto p:gardens){
       if(!nearby(p,113.))continue;
       for(int j=0;j<2;++j){
          const double a=.157*sec-.647-.481*j;
          double r=13.+j*4.,s=10.2+j*3.8;
          double f=.261*sec+.51*j;
          double x=p.X+r*FMath::Cos(a),y=p.Y+s*FMath::Sin(a);
          double z=-17.91+3.72*FMath::Sin(f)-2.404*j;
          FVector velocity(-.157*r*FMath::Sin(a),.157*s*FMath::Cos(a),.971*FMath::Cos(f));
          auto heading=velocity.Rotation();heading.Roll=-8.3+3.*FMath::Sin(f*3.1);
          place(10+j,{x,y,z},heading,j?.703:1.);
       }
       break;
    }
    static const FVector2D shelf[]={{18275.,-3600.},{18425.,-3750.},{18106.,-3440.},{16050.,1100.},
       {17400.,0.},{-18580.,10867.},{13150.,-12850.},{19278.,-3634.},{14325.,12750.}};
    for(auto p:shelf){
       if(!nearby(p,186.))continue;
       for(int j=0;j<2;++j){
          double a=.133*sec-.477-.485*j;
          double r=33.+6.*j,s=25.8+2.6*j,t=.356*sec+.57*j;
          double x=p.X+r*FMath::Cos(a),y=p.Y+s*FMath::Sin(a);
          double z=-21.5+3.2*FMath::Cos(t)+1.34*FMath::Sin(a*2.)-2.94*j;
          if(z<JadeField::Bed(x,y)+3.4)continue;
          FVector velocity(-.133*r*FMath::Sin(a),.133*s*FMath::Cos(a),-1.139*FMath::Sin(t)+.356*FMath::Cos(a*2.));
          auto heading=velocity.Rotation();heading.Roll=-13.8+7.35*FMath::Cos(t*1.221);
          place(12+j,{x,y,z},heading,j?.73:1.);
       }
       break;
    }
 }
 if(!Remote&&!SkipFoliage&&!Submerged&&eye.Z<720.){
    // Long necks folded, legs extended. Wings don't all beat in lockstep.
    // Fly low across open water, gain clearance before the reed margins.
    static const FVector flights[]={{10209.,10116.,14.75},{10385.,10126.,14.75},{850.,800.,540.},
       {1072.,421.,540.},{16020.,1087.,0.},{17955.,-3510.,0.}};
    for(const auto& p:flights){
       if(!nearby({p.X,p.Y},281.)||FMath::Abs(eye.Z-p.Z)>153.)continue;
       for(int j=0;j<5;++j){
          double a=.147*sec-.599-.126*j;
          double offset=(j==0?.0:(j&1?1.:-1.)*(2.8+1.21*j));
          double r=46.+offset,s=35.6+.65*offset;
          double t=sec*.971+.76*j;
          double x=p.X+r*FMath::Cos(a),y=p.Y+s*FMath::Sin(a);
          double z=p.Z+9.22+.571*FMath::Sin(t)+.681*j+2.447*FMath::Sin(2.*a+.52);
          const double ground=JadeField::Bed(x,y);
          z=FMath::Max(z,ground+4.36);
          FVector velocity(-.147*r*FMath::Sin(a),.147*s*FMath::Cos(a),.554*FMath::Cos(t)+.719*FMath::Cos(2.*a+.52));
          FRotator heading=velocity.Rotation();heading.Roll=7.1+4.6*FMath::Cos(t*.78);
          place(14+j,{x,y,z},heading,1.384-.063*j);
       }
       break;
    }
 }
