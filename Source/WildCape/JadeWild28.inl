// Local anatomy for the river mouth, reef and shelf. A single material
// reads joint and rest pose, so the same pose works in both stereo eyes.
 void Chelonia(){
    const Hue leaf=Paint(0x55613d),brown=Paint(0x795334),olive=Paint(0x697346);
    const Hue ochre=Paint(0xb79055),ivory=Paint(0xf2dcab),ink=Paint(0x242e28);
    Joint=30;
    // The dorsal and ventral plates are continuous along the margin.
    Loft({{{-1.16,0.,-.025},.073,.037},{{-.993,0.,.016},.414,.116},{{-.701,0.,.079},.696,.242},
       {{-.338,0.,.114},.812,.318},{{.148,0.,.132},.865,.367},{{.56,0.,.091},.739,.303},
       {{.844,0.,.058},.546,.247},{{.986,0.,.043},.282,.157},{{1.027,0.,.041},.07,.087}},
       26,Lateral,[&](Pt p,double w,double h){
          Hue c=Blend(leaf,brown,.46+.3*FMath::Cos(p.X*5.77+2.4*w));
          c=Blend(c,ochre,.24*FMath::Abs(w)+.36*FMath::SmoothStep(.81,.984,FMath::Abs(w)));
          return Blend(c,ivory,.92*FMath::SmoothStep(.12,.51,-h));
       },3);
    Joint=32;
    Loft({{{.684,0.,.017},.204,.136},{{1.01,0.,.034},.19,.166},{{1.17,0.,.084},.177,.184},
           {{1.364,0.,.105},.229,.201},{{1.51,0.,.11},.187,.164},{{1.635,0.,.091},.123,.114},
           {{1.686,0.,.048},.062,.074}},16,Lateral,[&](Pt,double w,double h){
       return Blend(olive,ivory,.93*FMath::SmoothStep(.03,.445,-h)+.06*FMath::Abs(w));
    },2);
    for(int sign:{-1,1}){
       Joint=32;
       Ball({1.461,.183*sign,.157},{.071,.041,.06},ochre,9);
       Ball({1.471,.209*sign,.169},{.052,.026,.047},ink);
       if(!Simple){
          Ball({1.488,.231*sign,.187},{.012,.007,.012},ivory,5);
          Ball({1.631,.057*sign,.168},{.019,.013,.012},ink,6);
          Spike({1.476,.185*sign,.055},{1.607,.135*sign,.028},.009,.007,brown);
          Spike({1.607,.135*sign,.028},{1.684,.048*sign,.031},.007,.006,brown);
       }
       // Long swept flippers with a leading cuff. Shorter feet steer aft.
       auto hide=[&](Pt p,double w,double h){
          return Blend(Blend(leaf,olive,.25+.37*w),ivory,.71*FMath::SmoothStep(-.21,.47,h*sign)+.235*FMath::SmoothStep(.67,1.,FMath::Abs(w)));
       };
       Joint=31;
       Loft({{{.769,.331*sign,.008},.192,.112},{{.767,.619*sign,-.036},.24,.132},
          {{.752,.878*sign,-.089},.257,.104},{{.536,1.163*sign,-.104},.223,.062},
          {{.251,1.413*sign,-.133},.162,.044},{{-.077,1.575*sign,-.194},.054,.019},
          {{-.163,1.58*sign,-.209},.008,.004}},11,Pt::ForwardVector,hide,2);
       Joint=33;
       Loft({{{-.674,.406*sign,-.071},.168,.103},{{-.885,.605*sign,-.107},.193,.072},
          {{-1.169,.741*sign,-.155},.152,.049},{{-1.317,.791*sign,-.127},.019,.018}},9,Up,
          [&](Pt,double w,double h){return Blend(olive,ivory,.54*FMath::SmoothStep(-.4,.7,-w)+.24*FMath::Abs(h));},2);
    }
    Spike({-.95,.0,-.042},{-1.321,.0,-.157},.082,.01,olive,7);
 }
 void Manta(){
    Joint=40;
    const Hue ink=Paint(0x172638),blue=Paint(0x283e51),gray=Paint(0x577486);
    const Hue silver=Paint(0xc4d5d5),pearl=Paint(0xece8ce);
    Loft({{{-1.692,0.,.037},.061,.059},{{-1.055,0.,.01},.345,.14},{{-.577,0.,.02},.64,.224},
         {{.075,.0,.035},.876,.309},{{.832,.0,.035},.852,.341},{{1.144,0.,.024},.821,.284},
         {{1.373,0.,-.021},.723,.184},{{1.506,0.,-.038},.584,.091}},20,Lateral,
         [&](Pt p,double w,double h){return Blend(Blend(ink,blue,.25+.31*h),silver,FMath::SmoothStep(-.03,.423,-h));},3);
    Loft({{{1.278,.0,-.02},.539,.173},{{1.507,0.,-.058},.577,.146},{{1.54,0.,-.035},.482,.088}},
         14,Lateral,[&](Pt p,double w,double h){return Blend(Paint(0x0c1722),gray,.61*FMath::SmoothStep(.51,.91,FMath::Abs(h)));},2);
    for(int sign:{-1,1}){
       Joint=40;
       Loft({{{1.026,.62*sign,.013},.187,.171},{{1.42,.733*sign,.001},.16,.128},
             {{1.643,.694*sign,-.138},.146,.074},{{1.809,.587*sign,-.219},.124,.049},
             {{1.871,.472*sign,-.171},.025,.028}},10,Lateral,[&](Pt,double w,double h){
            return Blend(blue,silver,.36*FMath::SmoothStep(.01,.45,-h)+.56*FMath::SmoothStep(-.27,.72,-sign*w));
       },3);
       Ball({1.191,.805*sign,.051},{.142,.133,.107},gray,10);
       Ball({1.251,.886*sign,.074},{.072,.065,.068},ink,8);
       if(!Simple)Ball({1.28,.938*sign,.087},{.021,.011,.018},pearl,6);
       Joint=41;
       Loft({{{-.068,.29*sign,.012},1.15,.218},{{.046,.77*sign,.012},1.25,.23},
          {{.172,1.23*sign,.052},1.091,.181},{{.123,1.782*sign,.063},.849,.139},
          {{-.034,2.55*sign,.044},.557,.092},{{-.231,3.03*sign,.135},.358,.065},
          {{-.581,3.655*sign,.256},.119,.034},{{-.715,3.811*sign,.301},.026,.014}},
           13,Pt::ForwardVector,[&](Pt p,double w,double h){
              double trail=FMath::SmoothStep(.58,1.,-w);
              Hue v=Blend(blue,ink,.54+.385*trail);
              return Blend(v,silver,(1.-.51*trail)*FMath::SmoothStep(.08,.43,h*sign));
           },3);
    }
    Joint=42;
    Loft({{{-1.269,.0,.033},.103,.075},{{-1.81,.0,.027},.087,.055},{{-2.468,.0,.001},.052,.035},
          {{-3.424,.0,-.074},.031,.018},{{-4.214,.0,-.09},.007,.007}},7,Lateral,[&](Pt,double,double){return blue;},3);
    Loft({{{-1.1,.0,.114},.33,.083},{{-1.225,.0,.292},.196,.047},{{-1.398,.0,.52},.008,.009}},
        7,Pt::ForwardVector,[&](Pt,double,double){return ink;},2);
 }
 void Egret(){
    const Hue pearl=Paint(0xf9f6eb),azure=Paint(0xb7ced4),down=Paint(0xe1e6de),ink=Paint(0x293a3b),sun=Paint(0xe7ac39);
    auto feather=[&](Pt p,double w,double h){return Blend(Blend(azure,down,.44+.44*h),pearl,.32+.22*FMath::Abs(w)+.12*p.Z);};
    Joint=50;
    Loft({{{-.686,0.,.012},.044,.032},{{-.44,.0,.019},.109,.096},{{-.139,.0,.0},.168,.165},
       {{.127,.0,.0},.176,.191},{{.338,.0,.04},.128,.158},{{.439,.0,.094},.07,.058}},12,Lateral,feather,2);
    // Gather the long neck on the breast in flight, tuck both feet behind.
    Loft({{{.226,.0,-.056},.121,.074},{{.398,.0,-.079},.111,.118},{{.491,.0,.022},.081,.091},
          {{.458,.0,.138},.069,.078},{{.329,.0,.216},.066,.066},{{.287,.0,.294},.06,.065},
          {{.379,.0,.382},.061,.06},{{.603,.0,.378},.052,.051}},10,Lateral,feather,3);
    Loft({{{.47,0.,.366},.024,.045},{{.61,0.,.411},.092,.084},{{.741,0.,.432},.087,.078},{{.827,0.,.416},.037,.045}},10,Lateral,feather,2);
    Spike({.774,.0,.416},{1.119,.0,.382},.041,.004,sun,7);
    Loft({{{-.439,.0,.01},.095,.077},{{-.659,.0,.014},.182,.049},{{-.829,.0,.008},.171,.008}},9,Lateral,feather,2);
    for(int sign:{-1,1}){
       Joint=50;
       Ball({.747,.069*sign,.438},{.028,.018,.025},sun,7);
       Ball({.756,.084*sign,.438},{.015,.008,.014},ink,5);
       Spike({-.199,.091*sign,-.083},{-.731,.082*sign,-.136},.035,.017,ink,6);
       Spike({-.731,.082*sign,-.136},{-1.057,.112*sign,-.103},.019,.011,ink);
       Spike({-1.051,.114*sign,-.102},{-1.179,.137*sign,-.138},.018,.003,sun);
       if(!Simple)Spike({.59,.043*sign,.462},{.159,.031*sign,.439},.014,.001,pearl);
       Joint=51;
       Loft({{{-.018,.083*sign,.074},.265,.094},{{.021,.432*sign,.163},.306,.084},
           {{-.024,.735*sign,.183},.347,.064},{{.028,1.024*sign,.151},.271,.048},
           {{.061,1.361*sign,.099},.182,.034},{{-.021,1.613*sign,.039},.032,.009}},
           9,Pt::ForwardVector,[&](Pt,double w,double h){return Blend(azure,pearl,.67+.19*w-.086*h*sign);},3);
       // Individual primaries fan from the wrist with staggered trailing tips.
       const int count=Simple?5:12;
       for(int j=0;j<count;++j){
          double t=(j+.19)/count;
          double x=.052-.44*t,y=1.782-.649*t;
          double start=.202-.46*t;
          double w=Simple?.108:.056;
          Loft({{{start,1.11*sign,.124},w,.025},
              {{.55*x+.45*start,(.5*y+.575)*sign,.088},w*1.14,.019},
              {{x,y*sign,.027-.022*FMath::Sin(4.*t)},w*.31,.007}},5,Pt::ForwardVector,
                [&](Pt,double a,double){return Blend(azure,pearl,.6+.22*a+.087*(j%2));});
       }
       if(!Simple)for(int j=0;j<9;++j){
          double t=j/9.;double side=.216+t*.791;
          Loft({{{-.104,side*sign,.142},.083,.018},{{-.309,side*sign,.113},.076,.019},
             {{-.481+.036*FMath::Cos(6.*t),(side+.079)*sign,.063},.03,.006}},5,Lateral,feather);
       }
    }
 }
