#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Voyage {
static void Marguerite(FDesign& D)
{
    FMesh& M=D.Add(),&Windows=D.Add(Outside);
    const auto Paint=D.Paint,Trim=D.Livery?D.Accent:FFinish(25,43,59);
    const FFinish Cream(249,233,191),Pine(190,118,67),Mahogany(100,51,33);
    M.Loft(Trim,{{-6.971,.214,1.169,.347},{-6.531,.127,1.544,.489},
        {-4.107,.049,1.676,.531},{3.886,.067,1.669,.549},
        {5.614,.141,1.277,.491},{6.73,.273,.429,.387},{7.054,.41,.029,.283}},.433);
    M.Loft(Cream,{{-6.998,.503,1.221,.094},{-6.573,.504,1.621,.103},
        {-4.071,.493,1.733,.101},{3.861,.493,1.737,.102},
        {5.771,.571,1.297,.167},{6.819,.61,.424,.119},{7.047,.64,.051,.133}},.246);
    M.Press(Pine,P(-.721,0,.641),P(12.07,3.416,.106),.051);
    M.Press(Cream,P(-.731,0,1.472),P(9.841,2.761,1.559),.117);
    M.Press(Trim,P(-.494,0,2.327),P(10.835,3.612,.191),.083);
    M.Press(Cream,P(-.494,0,2.419),P(10.939,3.625,.139),.066);
    M.Press(Paint,P(-.494,0,2.511),P(10.871,3.544,.075),.031);
    M.Press(Pine,P(-.494,0,2.573),P(10.529,3.381,.069),.031);
    M.Press(Cream,P(2.333,0,3.029),P(2.346,2.341,.864),.093);
    Windows.Press(Glass,P(2.333,0,3.822),P(2.314,2.252,.826),.089);
    M.Press(Trim,P(2.331,0,4.289),P(2.596,2.62,.147),.071);
    M.Press(Paint,P(2.331,0,4.394),P(2.484,2.489,.093),.043);
    M.Rod(Gold,P(2.333,0,4.421),P(2.333,0,5.59),.042);
    M.Sphere(Ice,P(2.333,0,5.594),P(.076),8);
    M.Foil(Paint,P(.916,0,5.517),P(2.333,0,5.511),P(2.333,0,5.131),P(1.374,0,5.174),.023,Y);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,Out*S,Up);};
        const P Axis=V(-1.03,2.242,.711);
        // Differential paddle shafts use the independent left/right drives.
        FMesh& Wheel=D.Add(S<0?TankRollL:TankRollR,Axis);
        M.Rod(Grey,Axis-Y*S*.891,Axis+Y*S*.487,.131,14);
        Wheel.Rod(Paint,Y*-.41,Y*.41,.311,16);
        Wheel.Rod(Gold,Y*S*.424,Y*S*.494,.179,14);
        Wheel.Rod(Trim,Y*S*.489,Y*S*.534,.096,14);
        for (double Side:{-1.,1.})
        {
            Wheel.Ring(Paint,Y*Side*.356,Y,1.029,.061,32,6);
            Wheel.Ring(Cream,Y*Side*.407,Y,1.013,.029,32,6);
            Wheel.Ring(Paint,Y*Side*.351,Y,.547,.039,22,6);
        }
        for (int I=0;I<12;I++)
        {
            const double T=I*Tau/12.;
            const P Radial=FQuat(Y,T).RotateVector(X);
            for (double Side:{-1.,1.})
                Wheel.Bar(Paint,Y*Side*.351+Radial*.173,Y*Side*.351+Radial*1.194,.059,.084);
            Wheel.Block(Mahogany,Radial*1.097,P(.291,.947,.087),FRotator(-30.*I,0,0));
            Wheel.Block(Pine,Radial*1.221,P(.043,.943,.089),FRotator(-30.*I,0,0));
        }
        auto Arc=[&](double U,double R0,double Side){return Axis+V(FMath::Cos(U*Half)*R0,Side,FMath::Sin(U*Half)*R0);};
        M.Surface(Cream,24,1,[&](double U,double T){return Arc(U,1.344,Lerp(-.571,.519,T));},
            [&](double U,double){return Arc(U,1.,0.)-Axis;});
        M.Surface(Paint,24,1,[&](double U,double T){return Arc(U,Lerp(1.181,1.346,T),.521);},
            [&](double,double){return Y*S;});
        for (int I=0;I<16;I++) M.Rod(Gold,Arc(I/16.,1.337,.526),Arc((I+1)/16.,1.337,.526),.034,6);
        for (int I=0;I<10;I++)
        {
            const double T=-5.041+.968*I;
            M.Block(Mahogany,V(T,1.389,1.594),P(.718,.096,.904));
            M.Block(Glass,V(T,1.443,1.602),P(.597,.037,.761));
            M.Block(Gold,V(T,1.467,1.603),P(.611,.021,.037));
            M.Rod(Gold,V(T-.469,1.599,.634),V(T-.469,1.599,2.319),.047);
        }
        M.Bar(Cream,V(-5.621,1.646,.984),V(4.391,1.646,.984),.069,.066);
        M.Bar(Cream,V(-5.653,1.638,2.657),V(4.659,1.638,2.657),.083,.063);
        for (int J=0;J<=13;J++)
        {
            const double T=Lerp(-5.599,4.619,J/13.);
            M.Rod(Cream,V(T,1.639,2.599),V(T,1.639,3.267),.034,6);
            if (J<13) M.Bar(Cream,V(T,1.639,2.68),V(T+.79,1.639,3.17),.031,.037);
        }
        M.Bar(Mahogany,V(-5.669,1.639,3.267),V(4.674,1.639,3.267),.081,.087);
        M.Bar(Cream,V(-5.627,1.639,3.159),V(4.659,1.639,3.159),.074,.063);
        for (int I=0;I<4;I++)
        {
            const P Seat=V(-4.739+I*1.326,1.107,2.847);
            M.Block(Pine,Seat,P(.901,.474,.12));
            M.Block(Trim,Seat+Y*S*.219+Z*.211,P(.901,.08,.357));
            for (double Side:{-1.,1.})
                M.Block(Trim,Seat+X*.31*Side-Z*.134,P(.079,.293,.259));
        }
        for (double T:{1.203,2.331,3.467})
            M.Bar(Cream,V(T,1.117,3.339),V(T,1.117,4.287),.087,.109);
        M.Sphere(S<0.?Scarlet:Ice,V(3.397,1.283,4.259),P(.079),8);
        const P Stack=V(-.734,.737,2.511);
        M.Rod(Trim,Stack,Stack+Z*2.811,.246,16);
        M.Rod(Paint,Stack+Z*2.304,Stack+Z*2.554,.256,16);
        for (double Height:{.171,1.889,2.571}) M.Ring(Gold,Stack+Z*Height,Z,.247,.036,16);
        M.Tube(Trim,Stack+Z*2.701,Stack+Z*2.987,.247,.346,16);
        M.Ring(Gold,Stack+Z*2.989,Z,.346,.025,16);
        M.Rod(Shadow,Stack+Z*2.981,Stack+Z*3.,.301,16);
        M.Rod(Gold,V(-2.067,1.419,2.586),Stack+Z*2.704,.019,6);
        for (double T:{-5.04,3.638})
        {
            M.Ring(Red,V(T,1.738,1.379),Y,.241,.069,20,6);
            for (double Side:{-1.,1.}) M.Block(White,V(T+Side*.243,1.741,1.379),P(.143,.143,.087));
        }
        if (D.Kit) M.Rod(Trim,V(-6.418,.959,.641),V(-6.418,.959,2.717),.037);
    }
    for (double Side:{-1.,1.})
    {
        const P Door(Side<0.?-5.651:4.189,0,1.438);
        M.Block(Mahogany,Door,P(.119,.879,1.456));
        M.Block(Pine,Door+X*Side*.066,P(.024,.739,1.311));
        M.Block(Glass,Door+P(.091*Side,0,.283),P(.031,.607,.619));
        M.Block(Gold,Door+P(.109*Side,0,.283),P(.019,.639,.026));
        M.Sphere(Gold,Door+P(.116*Side,.303,-.119),P(.066),8);
        for (double J:{-1.,1.})
        {
            const P Port=Door+P(.046*Side,.871*J,.14);
            M.Rod(Glass,Port-X*.057,Port+X*.057,.231,16);
            M.Ring(Gold,Port+X*.056*Side,X,.244,.041,16);
            M.Bar(Trim,Door+P(.096*Side,.916*J,.746),Door+P(.371*Side,.916*J,.746),.061,.063);
            M.Sphere(Orange,Door+P(.336*Side,.916*J,.657),P(.066,.069,.089),8);
        }
    }
    M.Bar(Cream,P(-5.598,-1.689,3.26),P(-5.598,1.689,3.26),.073,.084);
    M.Bar(Cream,P(4.619,-1.689,3.26),P(4.619,1.689,3.26),.073,.084);
    M.Rod(Cream,P(3.49,0,3.419),P(3.49,0,4.302),.033);
    M.Rod(Gold,P(2.331,-.373,4.564),P(2.331,.373,4.564),.051);
    M.Bar(Scarlet,P(-7.017,-.671,.499),P(-7.017,.671,.499),.053,.054);
    M.Rod(Carbon,P(6.47,0,.593),P(6.47,0,1.171),.081);
    M.Rod(Ice,P(6.477,0,1.173),P(6.612,0,1.173),.131,12);
    D.Cabin(1.104,3.421,3.863,2.447,3.429);
    D.GlazedCabin(1.091,3.421,1.274);
    for (double Sign:{-1.,1.})
    {
        M.Rod(Gold,P(3.484,Sign*.711,3.429),P(3.484,Sign*.711,4.231),.021);
        Windows.Block(Mahogany,P(2.339,Sign*.987,3.471),P(2.026,.193,.107));
        Windows.Rod(Gold,P(1.417,Sign*.931,3.636),P(3.274,Sign*.931,3.636),.017);
    }
}

static void Marlin(FDesign& D)
{
    FMesh& M=D.Add(),&Windows=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(255,179,13);
    M.Loft(Carbon,{{-4.382,.044,.241,.166},{-2.671,.016,.459,.231},
        {-.357,.067,.517,.334},{2.217,.119,.464,.284},
        {3.797,.263,.314,.199},{4.747,.429,.029,.037}},.593);
    M.Loft(Paint,{{-4.431,.287,.316,.193},{-3.169,.364,.509,.317},
        {.07,.393,.563,.299},{1.471,.44,.441,.274},
        {2.643,.471,.439,.229},{4.173,.423,.261,.139},{4.76,.444,.037,.046}},.721);
    M.Loft(White,{{-1.412,.644,.411,.173},{.37,.66,.343,.277},
        {1.046,.519,.379,.106},{1.659,.631,.389,.219},{3.836,.476,.211,.089}},.816);
    M.Loft(Paint,{{-4.333,.617,.246,.286},{-3.517,.713,.414,.411},
        {-1.013,.729,.471,.51},{-.293,.601,.429,.424},{.467,.513,.339,.216}},.932);
    M.Loft(Carbon,{{-2.941,1.066,.219,.064},{-1.691,1.194,.324,.183},
        {-1.007,1.219,.34,.201},{-.59,1.186,.269,.167}},.739);
    M.Rod(Grey,P(-.66,0,1.173),P(-.54,0,1.173),.216,18);
    M.Press(Black,P(-.544,0,1.169),P(.183,.564,.303),.047,.683);
    M.Press(Shadow,P(-.452,0,1.179),P(.041,.507,.244),.017,.704);
    for (int I=-3;I<=3;I++)
        M.Bar(Alloy,P(-.426,I*.061,1.073),P(-.426,I*.061,1.278),.013,.017);
    const P Thruster(-4.584,0,.641);
    M.Tube(Grey,Thruster,Thruster+X*.487,.294,.351,28);
    M.Rod(Black,Thruster-X*.027,Thruster+X*.014,.273,24);
    M.Ring(Alloy,Thruster-X*.019,X,.291,.033,28);
    M.Ring(Orange,Thruster-X*.033,X,.211,.034,28);
    M.Ring(RedHot,Thruster-X*.034,X,.12,.024,22);
    M.Tube(Carbon,Thruster-X*.053,Thruster-X*.127,.119,.041,18);
    FMesh& Plume=D.Add(Flame,Thruster-X*.054);
    Plume.Tube(Ice,O,-X*1.217,.246,.163,16);
    Plume.Tube(Plasma,-X*1.199,-X*3.728,.169,.004,16);
    Windows.Loft(Glass,{{1.264,.877,.357,.191},{1.723,.786,.341,.231},
        {2.147,.727,.267,.126},{2.721,.663,.116,.01}},.789);
    M.Bar(Ice,P(4.661,-.061,.444),P(4.661,.061,.444),.079,.027);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const double Rail=.973*S;
        M.Loft(Carbon,{{-.791,.031,.161,.137,Rail},{.407,.016,.194,.181,Rail},
            {2.613,.113,.163,.199,.921*S},{3.77,.303,.071,.076,.816*S}},.461);
        M.Loft(Paint,{{-.929,.146,.103,.101,Rail},{-.24,.184,.221,.244,Rail},
            {2.179,.253,.237,.247,Rail},{3.481,.316,.179,.177,.846*S},
            {4.013,.411,.026,.041,.786*S}},.59);
        M.Loft(Band,{{-.79,.276,.027,.033,Rail},{-.037,.367,.109,.094,Rail},
            {2.44,.434,.094,.081,.951*S},{3.841,.439,.033,.02,.807*S}},.54);
        M.Foil(Paint,V(-2.111,.379,.327),V(3.969,.206,.424),
            V(3.716,.829,.37),V(-.51,1.044,.246),.149);
        M.Foil(White,V(-1.513,.497,.399),V(.174,.509,.451),
            V(1.76,.946,.399),V(.076,.946,.371),.052);
        M.Foil(Band,V(-1.423,.504,.429),V(-.861,.517,.449),
            V(.751,.887,.403),V(.349,.904,.413),.044);
        M.Foil(Band,V(-4.631,.229,.543),V(-2.139,.346,.649),
            V(-3.694,.449,1.733),V(-4.401,.406,1.816),.089,Y);
        M.Foil(Carbon,V(-4.747,.403,1.469),V(-4.131,.396,1.389),
            V(-4.097,.981,1.409),V(-4.667,.961,1.506),.049);
        M.Bar(Scarlet,V(-4.747,.431,1.461),V(-4.678,.911,1.503),.027,.031);
        Stop.Bar(RedHot,V(-4.762,.437,1.469),V(-4.697,.91,1.511),.033,.021);
        M.Foil(Carbon,V(-2.879,.391,.511),V(-1.674,.509,.573),
            V(-1.419,.517,.826),V(-2.573,.404,.791),.067,Y);
        for (int J=0;J<4;J++)
        {
            const double U=-2.647+.223*J;
            M.Bar(Alloy,V(U,.451+.022*J,.564),V(U+.131,.471+.023*J,.763),.044,.021);
        }
        M.Bar(White,V(-.471,.419,.53),V(.131,.431,.711),.073,.05);
        M.Bar(White,V(.131,.431,.711),V(1.729,.386,.71),.073,.05);
        M.Rod(Band,V(-.27,.341,.713),V(-.27,.529,.713),.214,18);
        HistoricGrid::Number(M,V(-.27,.535,.713),Y*S,Z,.197,94,Band);
        M.Bar(White,V(-4.429,.419,1.516),V(-3.407,.427,1.54),.087,.047);
        M.Bar(Carbon,V(-4.479,.413,1.44),V(-3.299,.42,1.471),.083,.071);
        M.Bar(Ice,V(2.953,1.087,.347),V(3.416,1.019,.383),.034,.031);
        if (D.Kit)
            M.Foil(Band,V(.881,1.113,.279),V(2.316,1.093,.316),V(1.719,1.229,.777),V(1.211,1.247,.753),.047,Y);
    }
    HistoricGrid::Seat(D,M,P(.753,0,.577),P(.471,0,1.09),P(1.057,.168,.917),P(1.493,.119,.476),.921,Paint);
}

static void Pearl(FDesign& D)
{
    const auto Paint=D.Paint,Highlight=D.Livery?D.Accent:FFinish(26,212,188);
    FMesh& M=D.Add(),&Crew=D.Add(Occupant);
    const P Hip(-.239,0,-.063),Head(.347,0,.083),Grip(.722,.267,-.129);
    M.Loft(Paint,{{.394,-.281,.149,.114},{.591,-.269,.257,.126},
        {1.014,-.21,.217,.147},{1.306,-.186,.171,.131},
        {1.417,-.173,.047,.047}},.634);
    M.Loft(Carbon,{{.734,-.184,.116,.049},{.974,-.149,.219,.123},
        {1.251,-.143,.201,.107},{1.411,-.173,.051,.041}},.679);
    M.Rod(Grey,P(1.361,0,-.171),P(1.417,0,-.171),.071,14);
    M.Rod(Ice,P(1.413,0,-.171),P(1.429,0,-.171),.053,14);
    M.Press(Glass,P(1.042,0,-.036),P(.247,.233,.067),.029,.767);
    auto Suit=Paint; Suit.Mat=EMat::Rubber;
    Rider(Crew,Suit,Hip,Head,Grip,O,1.,false,true);
    Crew.Rod(Grey,P(.381,0,.041),P(.527,0,-.013),.044,12);
    Crew.Ring(Highlight,P(.517,0,-.011),X,.034,.011,12);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Palm=Grip*P(1,S,1),Pod=V(.534,.311,-.253);
        M.Rod(Alloy,Palm+Y*S*.061,V(.896,.119,-.159),.027);
        M.Rod(Rubber,Palm-Y*S*.073,Palm+Y*S*.049,.031);
        M.Bar(Highlight,V(.977,.179,-.054),V(1.234,.151,-.073),.027,.041);
        M.Bar(Paint,Pod+X*.074,V(.898,.16,-.241),.127,.071);
        M.Tube(Grey,Pod-X*.103,Pod+X*.134,.141,.149,24,false);
        M.Tube(Black,Pod+X*.127,Pod-X*.092,.131,.129,24,false);
        M.Ring(Highlight,Pod-X*.103,X,.133,.016,24);
        M.Ring(Paint,Pod+X*.136,X,.137,.019,24);
        M.Ring(Scarlet,Pod-X*.116,X,.121,.006,24);
        FMesh& Blade=D.Add(S<0?Prop:PropOther,Pod-X*.061);
        Blade.Rod(Gun,-X*.041,X*.139,.034,12);
        for (int I=0;I<5;I++)
        {
            const P Out=FQuat(X,I*Tau/5.).RotateVector(Y);
            const P Across=(X^Out)*S;
            Blade.Foil(Carbon,Out*.029-Across*.013,Out*.117-Across*.009,
                Out*.124+Across*.043+X*.021,Out*.017+Across*.021+X*.024,.011,X);
        }
        const P Bottle=V(-.249,.079,.114);
        Crew.Rod(Alloy,Bottle,Bottle+X*.411,.073,12);
        Crew.Sphere(Grey,Bottle+X*.411,P(.057,.073,.073),12);
        Crew.Rod(Gold,Bottle+X*.459,Bottle+X*.489,.034);
        Crew.Rod(Carbon,Bottle-X*.033,Bottle+X*.047,.079,12);
        Crew.Rod(Rubber,Bottle+X*.216,Bottle+X*.267,.079,12);
        Crew.Rod(Paint,Bottle+X*.301,Bottle+X*.37,.076,12);
        Crew.Rod(Charcoal,Bottle+X*.487,V(.23,.204,.079),.014,8);
        Crew.Rod(Charcoal,V(.23,.204,.079),V(.401,.163,-.011),.014,8);
        Crew.Rod(Charcoal,V(.401,.163,-.011),V(.497,.01,-.017),.014,8);
        FMesh& Leg=D.Add(S<0?KickL:KickR,DiverHip(S));
        FMesh& Fin=D.Add(S<0?FinL:FinR,DiverHip(S)+DiverShin(S));
        const P Knee=DiverShin(S),Ankle=V(-.366,.009,-.054);
        Leg.Tube(Leather,O,Knee,.093,.069,12);
        Leg.Tube(Highlight,Knee*.106,Knee*.216,.094,.091,12);
        Leg.Bar(Paint,V(-.097,.073,.004),V(-.354,.094,.017),.034,.069);
        Leg.Sphere(Charcoal,Knee,P(.082),10);
        Fin.Tube(Leather,O,Ankle,.069,.041,12);
        Fin.Tube(Highlight,Ankle*.659,Ankle*.771,.057,.054,12);
        Fin.Sphere(Carbon,Ankle-X*.039,P(.114,.074,.053),12);
        Fin.Foil(Paint,Ankle+V(-.446,-.127,-.023),Ankle+V(-.013,-.059,.014),
            Ankle+V(-.013,.059,.014),Ankle+V(-.466,.136,-.019),.027);
        for (double J:{-1.,1.}) Fin.Bar(Charcoal,Ankle+V(-.049,.054*J,.016),
            Ankle+V(-.421,.117*J,-.009),.021,.017);
        if (D.Kit) M.Foil(Highlight,V(.716,.241,-.261),V(1.206,.163,-.231),
            V(1.099,.387,-.216),V(.791,.429,-.281),.031);
    }
    D.Eye=Head+P(.121,0,.033);
    D.SmallConsole(Grip);
}
}
void FDesign::VoyageCraft()
{
    if (Is(TEXT("riversteam"))) Voyage::Marguerite(*this);
    else if (Is(TEXT("jetstream"))) Voyage::Marlin(*this);
    else Voyage::Pearl(*this);
}
}
