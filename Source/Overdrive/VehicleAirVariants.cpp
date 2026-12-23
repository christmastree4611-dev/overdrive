#include "VehicleFlightRig.h"

namespace OD::Coachwork {
namespace Lofted {
static void Aster(FDesign& D)
{
    FMesh& M=D.Add();
    const FFinish Linen(252,237,206,EMat::Matte),Wicker(185,109,53,EMat::Matte);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(20,61,79);
    // A real throat under a lobed, tensioned envelope, with the ribbons sewn
    // along the bias. The profile gives a fuller crown than a mirrored sphere.
    struct FStation { double Radius,Height; };
    static constexpr FStation Steps[]={{.936,3.341},{1.314,4.181},{2.079,5.024},
        {2.969,5.941},{3.973,7.023},{4.831,8.191},{5.417,9.463},
        {5.714,10.579},{5.766,11.421},{5.629,12.574},{5.309,13.489},
        {4.823,14.261},{4.191,14.983},{3.412,15.609},{2.589,16.034},
        {1.619,16.432},{.664,16.659},{.287,16.704}};
    constexpr int Count=18;
    for (int J=0;J<Count;J++)
    {
        auto Skin=[&](double Level,double V,double Gap=0.){
            const int K=FMath::Clamp(int(Level),0,16);
            const double T=Level-K;
            const double Shape=.978+.022*FMath::Sin(Half*V);
            const double R0=(Lerp(Steps[K].Radius,Steps[K+1].Radius,T)+Gap)*Shape;
            const double Theta=Tau*(J+V)/Count;
            return P(R0*FMath::Cos(Theta),R0*FMath::Sin(Theta),Lerp(Steps[K].Height,Steps[K+1].Height,T));};
        auto Facing=[&](double U,double V){
            const double Theta=Tau*(J+V)/Count;
            return P(FMath::Cos(Theta),FMath::Sin(Theta),U-.47);};
        const auto Cloth=J%3==0?Linen:J%3==1?Paint:D.Livery==3?Band:Paint;
        M.Surface(Cloth,17,6,[&](double U,double V){return Skin(U*17.,V);},Facing);
        M.Surface(Band,2,6,[&](double U,double V){return Skin(U*1.906,V,-.026);},
            [&](double U,double V){return -Facing(U,V);});
        for (double Height:{1.167,11.421})
        {
            const double Sign=J%2?1.:-1.;
            auto Ribbon=[&](FFinish Color,double Base,double Width){
                M.Surface(Color,3,6,[&](double U,double V){
                    return Skin(Height+Base+.619*(V-.5)*Sign+Width*U,V,.069);},Facing);};
            Ribbon(Band,.391,1.029);
            Ribbon(Linen,1.481,.209);
        }
        M.Surface(Band,2,6,[&](double U,double V){return Skin(15.161+1.839*U,V,.024);},Facing);
        for (int K=0;K<17;K+=2)
            M.Bar(Band,Skin(K,0.,.023),Skin(FMath::Min(K+2,17),0.,.023),.024,.024);
        const P Root=Skin(0.,0.);
        M.Rod(Gun,P(Root.X*.549,Root.Y*.549,2.514),Root,.011,5);
    }
    M.Rod(Band,Z*16.66,Z*16.737,.314,22);
    M.Ring(Band,Z*3.341,Z,.929,.053,36);
    M.Ring(Carbon,Z*2.511,Z,.533,.033,28);
    M.Rod(Grey,Z*2.134,Z*2.461,.241,16);
    M.Tube(Carbon,Z*2.379,Z*2.511,.217,.302,16);
    M.Ring(Gold,Z*2.476,Z,.29,.036,18);
    FMesh& Heat=D.Add(Burner,Z*2.521);
    Heat.Tube(Orange,O,Z*.546,.197,.237,12);
    Heat.Tube(Orange,Z*.543,Z*1.441,.237,.009,12);
    Heat.Tube(Ice,O,Z*.343,.216,.244,12);
    Heat.Tube(RedHot,Z*.331,Z*.78,.249,.041,12);
    M.Press(Leather,Z*.137,P(1.627,1.514,.217),.091);
    M.Press(Wicker,Z*.573,P(1.701,1.589,.877),.133,.436);
    M.Press(Band,Z*1.014,P(1.811,1.661,.119),.071);
    M.Press(Shadow,Z*1.081,P(1.637,1.549,.039),.047);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        for (double J:{-1.,1.})
        {
            const P Foot=V(J*.76,.726,.889),Cap=V(J*.381,.371,2.511);
            M.Rod(Gun,Foot,Cap,.033,10);
            M.Bar(Gold,Foot,FMath::Lerp(Foot,Cap,.291),.069,.061);
            M.Rod(Carbon,Cap,P(0,0,2.397),.037,8);
        }
        for (int K=0;K<7;K++)
        {
            const double Level=.319+.087*K;
            M.Bar(Leather,V(-.707,.791,Level),V(.707,.791,Level),.031,.016);
            M.Bar(Leather,V(.847*S,-.654,Level),V(.847*S,.654,Level),.031,.016);
        }
        M.Bar(Grey,V(-.837,.477,.054),V(.849,.477,.054),.074,.081);
        M.Bar(Paint,V(-.839,.614,.84),V(-.497,1.191,.874),.119,.096);
        M.Bar(Band,V(.331,.601,.483),V(-.469,1.204,.854),.071,.083);
        const P Hub=V(-.539,1.201,.887);
        M.Ring(Band,Hub,X,.473,.06,28);
        M.Ring(Paint,Hub-X*.053,X,.474,.039,28);
        M.Tube(Grey,Hub+X*.214,Hub+X*.424,.151,.073,14);
        M.Rod(Carbon,Hub-X*.113,Hub+X*.219,.107,14);
        for (int J=0;J<4;J++)
            M.Rod(Grey,Hub+X*.164,Hub+FQuat(X,Half*.5*J).RotateVector(Z*.459),.017);
        Flight::Propeller(D,Hub,.396,5,S<0.);
        M.Sphere(S<0.?Scarlet:Ice,Hub+Z*.524,P(.063),8);
        if (D.Kit) M.Sphere(Paint,V(.477,.853,.611),P(.216,.179,.294),12);
    }
    M.Block(Gun,P(-.366,0,1.093),P(.437,.501,.347));
    M.Press(Band,P(.464,0,1.08),P(.676,.683,.246),.064);
    M.Rod(Ice,P(.783,0,1.104),P(.851,0,1.104),.069,12);
    M.Bar(Scarlet,P(-.883,-.331,.797),P(-.883,.331,.797),.054,.031);
    Rider(D.Add(Occupant),Paint,P(-.196,0,1.026),P(-.217,0,1.652),P(.294,.179,1.271),P(.211,.146,.359));
    D.Eye=P(-.077,0,1.677);
    D.SmallConsole(P(.343,.159,1.317));
}

static void Rook(FDesign& D)
{
    // The paramotor shares the parafoil's risers, cascade and steering toggles.
    // It remains attached to a separately modelled tricycle and guarded fan.
    D.Parafoil();
    FMesh& M=D.Add();
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(27,59,89);
    M.Loft(Carbon,{{-1.339,.261,.11,.084},{-.414,.351,.261,.109},
        {.37,.293,.234,.126},{1.097,.353,.091,.054}},.583);
    M.Loft(Paint,{{-.741,.641,.131,.156},{-.398,.621,.274,.243},
        {-.039,.507,.299,.186},{.487,.447,.296,.197},{.886,.403,.211,.149},
        {1.331,.374,.071,.074}},.593);
    M.Loft(Leather,{{-.374,.666,.149,.116},{-.211,.71,.219,.091},
        {.319,.616,.166,.071}},.397);
    M.Loft(Band,{{.333,.511,.217,.081},{.619,.507,.287,.124},
        {.961,.489,.18,.107},{1.28,.413,.071,.026}},.693);
    M.Rod(Carbon,P(.117,-.153,.521),P(.131,.146,.527),.037);
    M.Rod(Ice,P(1.291,0,.383),P(1.333,0,.383),.056,10);
    const P Hub(-1.193,0,1.011);
    M.Ring(Band,Hub+X*.079,X,.874,.031,46,8);
    M.Ring(Paint,Hub-X*.083,X,.876,.043,46,8);
    M.Rod(Grey,Hub-X*.166,P(-.689,0,1.011),.097,14);
    M.Press(Gun,P(-.746,0,.959),P(.443,.471,.404),.079,.361);
    M.Press(Paint,P(-.76,0,.696),P(.399,.536,.277),.069,.477);
    M.Bar(Alloy,P(-.531,0,.971),P(-.409,0,.604),.14,.087);
    M.Rod(Scarlet,Hub-X*.191,Hub-X*.157,.053,12);
    for (int K=0;K<14;K++)
    {
        const P Out=FQuat(X,Tau*K/14.).RotateVector(Z);
        M.Rod(Grey,Hub+Out*.874-X*.091,Hub+Out*.874+X*.079,.013);
        M.Rod(Gun,Hub+Out*.873+X*.079,Hub+X*.241,.009,5);
        if (K%2==0)
            M.Rod(Paint,Hub+Out*.874+X*.069,Hub+Out*.069+X*.261,.024);
    }
    Flight::Propeller(D,Hub,.827,3,true);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Bar(Gun,V(-.637,.203,.696),V(-.367,.214,1.006),.051,.073);
        M.Rod(Grey,V(-.586,.219,1.034),V(-.096,.251,1.574),.031,10);
        M.Rod(Carbon,V(-.121,.251,1.554),V(.117,.246,.617),.029);
        M.Rod(Paint,V(-.671,.253,.667),V(-.797,.611,.161),.043);
        M.Rod(Band,V(-.797,.607,.163),V(.146,.226,.364),.034);
        M.Rod(Grey,V(-.829,.146,.211),V(-.857,.671,.146),.031);
        M.Rod(Grey,V(.213,.219,.449),V(.694,.227,.413),.041);
        M.Bar(Charcoal,V(.449,.226,.419),V(.714,.223,.427),.142,.037);
        M.Bar(Gun,V(.846,.077,.467),V(.958,.072,.151),.034,.051);
        M.Rod(Gun,V(.953,.037,.146),V(1.017,.079,.331),.024);
        M.Rod(Grey,V(-.851,.217,1.177),V(-.781,.217,1.313),.074,10);
        M.Rod(Band,V(-.784,.173,1.311),V(-.767,.293,1.347),.047);
        M.Rod(Grey,V(-.699,.21,.959),V(-.927,.337,.741),.039);
        M.Bar(Scarlet,V(-.836,.234,.656),V(-.832,.474,.329),.023,.029);
        if (D.Kit) M.Press(Paint,V(-.781,.659,.324),P(.476,.181,.094),.041,.553);
    }
    auto Wheel=[&](P At){
        M.Ring(Rubber,At,Y,.113,.041,20,8);
        M.Rod(Gun,At-Y*.044,At+Y*.044,.079,16);
        M.Rod(Bright,At-Y*.049,At+Y*.049,.047,12);
        M.Rod(Band,At-Y*.054,At+Y*.054,.024,10);};
    Wheel(P(.953,0,.151));
    Wheel(P(-.848,.667,.151));
    Wheel(P(-.848,-.667,.151));
    D.SmallConsole(P(.363,.161,1.09));
}

static void Omen(FDesign& D)
{
    FMesh& M=D.Add(),&Wind=D.Add(Outside);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:White;
    // Low compound fuselage with a tail pusher, winglets and coaxial disks.
    M.Loft(Carbon,{{-3.573,1.123,.184,.161},{-1.523,.961,.437,.429},
        {.093,.697,.579,.486},{1.926,.617,.669,.444},
        {3.649,.681,.43,.231},{4.224,.759,.129,.093}},.81);
    M.Loft(Paint,{{-3.897,1.161,.141,.143},{-3.236,1.201,.231,.267},
        {-1.373,1.313,.454,.437},{.017,1.161,.579,.689},
        {1.193,.891,.687,.379},{1.839,.741,.721,.296},{2.897,.766,.629,.291},
        {3.707,.791,.479,.174},{4.347,.769,.064,.037}},.84);
    M.Loft(Band,{{-2.989,1.407,.169,.086},{-2.176,1.414,.321,.219},
        {-.483,1.691,.401,.247},{.791,1.669,.361,.246},{1.117,1.437,.301,.114}},.698);
    M.Loft(Carbon,{{-2.737,1.524,.144,.099},{-1.084,1.716,.343,.276},
        {.117,1.781,.361,.266},{.677,1.734,.303,.164}},.781);
    Wind.Loft(Glass,{{.486,1.237,.311,.519},{1.167,1.321,.539,.547},
        {1.919,1.224,.616,.559},{2.524,1.163,.64,.476},
        {3.407,1.011,.493,.223},{3.819,.91,.261,.101}},.79,24);
    M.Loft(Carbon,{{.571,1.737,.277,.118},{1.369,1.784,.289,.117},
        {1.939,1.739,.151,.056}},.731);
    M.Rod(Grey,P(-.143,0,1.897),P(-.143,0,2.867),.117,14);
    M.Rod(Gun,P(-.143,0,2.039),P(-.143,0,2.251),.256,16);
    for (int I=0;I<2;I++)
    {
        const double Side=I?1.:-1.,Altitude=I?2.801:2.387;
        const P Pin(-.143,0,Altitude);
        FMesh& Disk=D.Add(I?MainRotor:CounterRotor,Pin);
        Disk.Rod(Alloy,-Z*.089,Z*.079,.201,18);
        Disk.Rod(Carbon,Z*.071,Z*.103,.191,18);
        Disk.Ring(Paint,O,Z,.196,.033,22);
        for (int K=0;K<3;K++)
        {
            const FQuat Q(Z,(K+.5*I)*Tau/3.);
            auto Span=[&](double U,double Across,double Up=0.){return Q.RotateVector(P(U,Side*Across,Up));};
            Disk.Bar(Gun,O,Span(.819,0),.107,.076);
            Disk.Bar(Alloy,Span(.119,-.137,-.039),Span(.687,-.073,-.04),.041,.047);
            Disk.Foil(Carbon,Span(.611,-.117),Span(.611,.161),
                Span(3.519,.136,.029),Span(3.453,-.113,.036),.037);
            Disk.Foil(Band,Span(3.433,-.113,.036),Span(3.497,.135,.027),
                Span(3.741,.069,.026),Span(3.674,-.171,.037),.039);
            Disk.Foil(Paint,Span(3.669,-.171,.037),Span(3.736,.069,.026),
                Span(4.119,-.121,.059),Span(4.097,-.284,.079),.037);
        }
    }
    M.Sphere(Scarlet,P(-.143,0,2.919),P(.089,.089,.051),10);
    const P Hub(-4.079,0,1.133);
    M.Rod(Grey,Hub-X*.163,Hub+X*.246,.119,16);
    M.Ring(Carbon,Hub,X,.717,.096,36);
    M.Ring(Band,Hub-X*.083,X,.721,.039,36);
    M.Ring(Paint,Hub+X*.078,X,.717,.071,36);
    M.Rod(Scarlet,Hub-X*.179,Hub-X*.161,.081,14);
    Flight::Propeller(D,Hub,.603,7,true);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Foil(Paint,V(-3.791,.061,.904),V(-2.911,.173,1.151),
            V(-3.473,.826,1.416),V(-3.894,.796,1.131),.053);
        M.Foil(Carbon,V(-3.914,.751,1.207),V(-3.307,.733,1.161),
            V(-3.714,.889,2.079),V(-4.043,.876,2.114),.047,Y);
        M.Bar(Band,V(-3.971,.877,2.011),V(-3.636,.876,1.984),.069,.067);
        M.Rod(Gun,Hub+V(.113,.703,.019),Hub+V(.497,.137,.017),.051);
        M.Loft(Carbon,{{-1.91,1.399,.117,.116,.414*S},{-.464,1.459,.219,.293,.501*S},
            {.291,1.371,.236,.256,.523*S},{.599,1.319,.181,.159,.524*S}},.547);
        M.Rod(Grey,V(.449,.523,1.321),V(.607,.529,1.321),.167,14);
        M.Rod(Shadow,V(.604,.526,1.321),V(.627,.53,1.321),.141,14);
        M.Bar(Band,V(-1.933,.399,1.116),V(.791,.669,.961),.071,.096);
        M.Bar(Band,V(.791,.669,.961),V(2.37,.674,.831),.074,.093);
        M.Bar(Band,V(2.37,.674,.831),V(4.031,.261,.794),.071,.096);
        M.Bar(Carbon,V(1.227,.583,1.186),V(1.387,.401,1.686),.079,.071);
        M.Bar(Carbon,V(1.387,.401,1.686),V(1.403,0,1.854),.081,.039);
        M.Bar(Paint,V(2.484,.636,.971),V(3.814,.313,.897),.066,.071);
        M.Bar(Ice,V(3.713,.407,.789),V(4.191,.176,.77),.039,.061);
        M.Foil(Paint,V(-1.441,.323,.899),V(.737,.57,.917),
            V(-.323,1.034,.69),V(-1.431,1.031,.671),.089);
        M.Foil(Band,V(-1.46,.983,.709),V(-.477,1.017,.687),
            V(-.738,1.079,.971),V(-1.444,1.076,.979),.041,Y);
        M.Sphere(S<0.?Scarlet:Ice,V(-1.426,1.069,.944),P(.061),8);
        M.Rod(Grey,V(-1.094,.269,.691),V(-1.221,.641,.051),.039);
        M.Rod(Alloy,V(1.697,.376,.427),V(1.599,.641,.051),.041);
        M.Rod(Carbon,V(-1.873,.641,.051),V(2.08,.641,.051),.056,10);
        M.Rod(Grey,V(2.079,.641,.051),V(2.51,.589,.163),.057,10);
        M.Bar(Paint,V(.661,.683,.057),V(1.684,.684,.057),.031,.041);
        if (D.Kit) M.Rod(Band,V(-2.401,.311,1.217),V(-3.771,.711,1.813),.029);
    }
    D.Cabin(.484,.943,1.374,2.123,3.074,true);
    D.GlazedCabin(.484,.967,1.423,true);
}
}

void FDesign::AirVariants()
{
    if (Is(TEXT("skyballoon"))) Lofted::Aster(*this);
    else if (Is(TEXT("paramotor"))) Lofted::Rook(*this);
    else Lofted::Omen(*this);
}
}
