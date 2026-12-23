#include "VehicleDesign.h"
#include "VehicleMirrors.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace HistoricGrid {
void Number(FMesh& M,P At,P Normal,P Up,double Radius,int Value,FFinish Ink)
{
    const P Right=Normal^Up;
    M.Rod(White,At-Normal*.006,At+Normal*.004,Radius,24);
    M.Ring(Ink,At+Normal*.007,Normal,Radius*.916,Radius*.029,24,6);
    RaceMark::Paint(M,Normal,Ink,Value,[&](double U,double V,double Lift){
        return At+Normal*(.009+Lift)+Right*(U*Radius)+Up*(V*Radius);});
}
void Seat(FDesign& D,FMesh& M,P Hip,P Helmet,P Wheel,P Foot,double Scale,FFinish Suit)
{
    const P Steering=Wheel*P(1,0,1);
    M.Press(Leather,Hip-Z*(Scale*.089),P(.484,.447,.097)*Scale,.029);
    M.Bar(Leather,Hip-X*.124,Helmet-P(.073,0,.102)*Scale,.423*Scale,.108*Scale);
    M.Rod(Carbon,Steering,Steering+P(.223,0,-.114),.023);
    FMesh& DriverWheel=D.Add(ExternalSteer,Steering);
    DriverWheel.Ring(D.Is(TEXT("silverscreen"))?FFinish(113,51,26):Rubber,O,X,Wheel.Y,.018,24,6);
    DriverWheel.Rod(Alloy,-X*.023,X*.017,.036);
    for (double S:{-1.,1.}) DriverWheel.Bar(Grey,O,P(0,S*Wheel.Y,.019),.032,.023);
    DriverWheel.Bar(Grey,O,-Z*Wheel.Y,.026,.019);
    D.WheelPilot(Suit,Hip,Helmet,Steering,Wheel,Foot,Scale);
    D.Eye=Helmet+P(.127,0,.041)*Scale;
    D.SmallConsole(Wheel);
}
static void Sextant(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(255,195,37);
    const P Hip(-.079,0,.211),Helmet(-.319,0,.803),Steering(.247,.142,.568),Pedal(.929,.133,.239);
    M.Loft(Carbon,{{-1.966,.177,.311,.046},{-1.331,.148,.419,.081},
        {-.929,.112,.741,.044},{.837,.114,.791,.042},{1.019,.149,.389,.076},
        {1.923,.159,.317,.077},{2.284,.149,.264,.035}},.322);
    M.Loft(Paint,{{-1.276,.353,.141,.197},{-.853,.384,.36,.219},{-.471,.438,.34,.289},
        {-.274,.314,.326,.183},{.231,.328,.327,.211},{.433,.374,.349,.267},
        {.971,.348,.316,.221},{1.839,.287,.307,.156},{2.192,.216,.526,.083},
        {2.341,.189,.44,.062},{2.397,.181,.177,.028}},.422,22);
    M.Loft(Paint,{{-1.223,.582,.106,.097},{-.991,.678,.193,.227},
        {-.809,.751,.211,.251},{-.578,.766,.19,.309},{-.494,.786,.16,.277}},.648);
    M.Loft(Carbon,{{-.501,.934,.163,.137},{-.444,.924,.133,.116},{-.433,.919,.12,.094}},.711);
    M.Press(Shadow,P(-.427,0,.93),P(.023,.231,.163),.017,.718);
    for (int K=-2;K<=2;K++)
        M.Bar(Grey,P(-.414,.042*K,.873),P(-.414,.042*K,.989),.007,.011);
    M.Sphere(Leather,P(-.106,0,.513),P(.421,.313,.113),16);
    D.Add(Outside).Loft(Glass,{{.078,.612,.277,.094},{.199,.63,.313,.117},
        {.341,.628,.329,.109},{.616,.603,.277,.043}},.62,20);
    M.Press(Gun,P(-1.546,0,.333),P(.814,.421,.394),.097,.553);
    M.Rod(Carbon,P(-1.938,0,.282),P(-2.144,0,.334),.103,16);
    M.Press(Scarlet,P(-2.119,0,.329),P(.089,.146,.152),.019);
    M.Bar(White,P(-2.391,-.518,1.043),P(-2.391,.518,1.043),.024,.028);
    Stops.Press(RedHot,P(-2.164,0,.329),P(.031,.116,.129),.023);
    M.Bar(Stripe,P(2.379,-.174,.216),P(2.379,.174,.216),.039,.021);
    for (double S:{-1.,1.})
    {
        M.Loft(Paint,{{-1.447,.266,.086,.089,.398*S},{-1.148,.307,.227,.146,.497*S},
            {-.919,.324,.261,.191,.572*S},{-.193,.354,.278,.204,.598*S},
            {.483,.331,.267,.191,.613*S},{.781,.273,.236,.141,.593*S},
            {.919,.244,.177,.103,.539*S}},.386,20);
        M.Loft(Carbon,{{.612,.314,.186,.124,.638*S},{.793,.298,.191,.141,.648*S},
            {.861,.296,.16,.103,.641*S}},.439);
        for (int I=-3;I<=3;I++)
            M.Rod(Grey,P(.858,S*(.639+.039*I),.22),P(.858,S*(.639+.039*I),.372),.008,6);
        M.Bar(Stripe,P(-.914,S*.829,.519),P(.347,S*.831,.508),.096,.053);
        M.Bar(White,P(-.792,S*.875,.229),P(.441,S*.888,.227),.021,.059);
        M.Bar(Carbon,P(-.897,S*.86,.121),P(.569,S*.837,.121),.079,.034);
        Number(M,P(-.284,.886*S,.354),Y*S,Z,.139,6,Carbon);
        for (int I=0;I<6;I++)
            M.Bar(Carbon,P(-.871+I*.061,S*.438,.51),P(-.836+I*.061,S*.707,.543),.026,.023);
        M.Bar(Stripe,P(.481,S*.098,.642),P(.97,S*.087,.575),.094,.019);
        M.Bar(Stripe,P(.968,S*.087,.575),P(1.839,S*.076,.448),.094,.019);
        M.Bar(Stripe,P(1.838,S*.076,.446),P(2.249,S*.124,.289),.103,.019);
        M.Bar(White,P(.841,.32*S,.393),P(1.933,.306*S,.29),.026,.079);
        M.Foil(Paint,P(2.023,.256*S,.202),P(2.347,.278*S,.169),
            P(2.279,S*.941,.123),P(2.041,S*.941,.213),.039);
        M.Foil(Stripe,P(1.961,.307*S,.296),P(2.057,.287*S,.253),
            P(2.184,.906*S,.232),P(2.066,.916*S,.278),.017);
        M.Press(Carbon,P(2.146,.93*S,.181),P(.392,.044,.209),.019,.546);
        M.Press(Stripe,P(2.206,.952*S,.19),P(.281,.021,.064),.019,.493);
        M.Press(Charcoal,P(2.33,.928*S,.199),P(.071,.084,.119),.016,.463);
        M.Rod(Ice,P(2.363,.928*S,.201),P(2.376,.928*S,.201),.031,12);
        WingMirror::Race(D,M,P(.291,.289*S,.577),P(.304,.554*S,.728),Helmet+P(.112,0,.036),P(.119,.186,.097),Paint);
        M.Bar(Black,P(-1.321,.253*S,.319),P(-1.916,S*.257,.864),.042,.111);
        M.Rod(Grey,P(-1.201,.161*S,.591),P(-2.014,.324*S,.904),.019);
        M.Foil(Paint,P(-2.274,0,.964),P(-1.973,0,.892),
            P(-1.947,.861*S,.89),P(-2.261,.857*S,.961),.049);
        M.Foil(Stripe,P(-2.392,0,1.041),P(-2.26,0,.991),
            P(-2.255,.849*S,.988),P(-2.391,.851*S,1.037),.027);
        M.Press(Paint,P(-2.153,S*.842,.923),P(.501,.027,.314),.013,.507);
        Number(M,P(-2.166,S*.859,.937),Y*S,Z,.113,6,Carbon);
        const P Collector(-1.691,.397*S,.441);
        for (int J=0;J<5;J++)
        {
            const P Port(-.923-J*.117,S*.228,.533);
            M.Rod(Grey,Port,Port+P(-.071,.086*S,.084),.036,10);
            M.Rod(Alloy,Port+P(-.071,.086*S,.084),Collector,.031);
        }
        M.Tube(Gun,Collector,P(-2.084,S*.328,.443),.094,.071,14);
        M.Rod(Bright,P(-2.068,S*.329,.443),P(-2.117,S*.329,.443),.073,12);
        M.Rod(Shadow,P(-2.114,S*.329,.443),P(-2.126,S*.329,.443),.061,12);
        for (int I:{0,2,4})
        {
            const int Index=I+(S<0.?0:1);
            const P Wheel=D.LinkedHub(Index);
            const double Z0=Wheel.Z;
            const P Inner(Wheel.X,.217*S,Z0);
            const P Outer=Wheel-Y*S*(I==2?.197:.083);
            FMesh& Links=D.Add(static_cast<EChannel>(LinkFL+Index),Inner);
            for (double R:{-.219,.219})
            {
                Links.Rod(Gun,Inner+P(R,0,-.069),Outer-Z*.078,.023,8);
                Links.Rod(Carbon,Inner+P(R,0,.103),Outer+Z*.078,.016,8);
            }
            Links.Rod(Alloy,Outer-Z*.101,Outer+Z*.109,.026,10);
            Links.Rod(Grey,Outer-X*.082,Inner+P(-.123,0,.024),.012);
            Links.Rod(Amber,Inner+Z*.139,Outer-Z*.066,.026,8);
        }
    }
    Number(M,P(1.411,0,.523),P(.139,0,.99),P(.99,0,-.139),.162,6,Carbon);
    if (D.Kit>=2)
        for (double S:{-1.,1.})
            M.Bar(Stripe,P(-2.382,.857*S,1.059),P(-2.381,.857*S,1.247),.024,.123);
    Seat(D,M,Hip,Helmet,Steering,Pedal,.881,Stripe);
}

static void Ravenna(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(169,28,39);
    const FFinish Padded(107,46,26),Shell(236,213,165);
    const P Hip(-.667,0,.463),Helmet(-.773,0,1.132),Wheel(-.213,.189,.837),Foot(.204,.143,.418);
    M.Loft(Gun,{{-2.113,.574,.083,.067},{-1.388,.396,.261,.101},
        {-.284,.336,.384,.092},{1.416,.339,.317,.099},{2.166,.357,.217,.079}},.617,20);
    M.Loft(Paint,{{-2.267,.739,.03,.057},{-2.121,.667,.137,.177},
        {-1.799,.648,.257,.257},{-1.422,.677,.344,.331},{-1.101,.69,.387,.377},
        {-.908,.647,.391,.326},{-.673,.541,.413,.219},
        {-.311,.548,.419,.227},{-.079,.597,.431,.303},{.109,.65,.427,.413},
        {.441,.681,.404,.399},{1.151,.668,.379,.384},
        {1.772,.637,.342,.348},{2.008,.624,.311,.311},{2.141,.613,.267,.244}},.863,28);
    M.Loft(Paint,{{-1.906,.873,.047,.046},{-1.622,.963,.106,.134},
        {-1.309,1.037,.161,.173},{-1.083,1.037,.176,.167},{-.948,.966,.141,.136}},.837);
    M.Press(Padded,P(-.914,0,.908),P(.131,.306,.327),.046,.712);
    M.Sphere(Padded,P(-.56,0,.679),P(.517,.388,.131),20);
    M.Sphere(Leather,P(-.549,0,.701),P(.469,.334,.153),20);
    M.Loft(Bright,{{2.021,.621,.313,.322},{2.088,.619,.307,.302},
        {2.161,.616,.284,.293},{2.174,.611,.244,.269}},.746,24);
    M.Loft(Black,{{2.169,.611,.252,.272},{2.182,.611,.242,.264}},.732,26);
    for (int I=-7;I<=7;I++)
    {
        const double Top=.25*FMath::Sqrt(1.-FMath::Square(I/8.));
        M.Rod(Grey,P(2.185,I*.031,.611-Top),P(2.185,I*.031,.611+Top),.008,6);
    }
    M.Rod(Ink,P(2.191,0,.722),P(2.21,0,.722),.063,16);
    M.Bar(Bright,P(2.212,-.049,.727),P(2.212,0,.697),.009,.011);
    M.Bar(Bright,P(2.212,.049,.727),P(2.212,0,.697),.009,.011);
    M.Bar(Ink,P(.093,0,1.066),P(.481,0,1.093),.143,.017);
    M.Bar(Ink,P(.479,0,1.093),P(1.157,0,1.06),.144,.017);
    M.Bar(Ink,P(1.158,0,1.06),P(1.806,0,.991),.146,.017);
    M.Bar(Alloy,P(-2.141,0,.834),P(-1.48,0,1.121),.041,.037);
    M.Press(Scarlet,P(-2.26,0,.731),P(.047,.123,.077),.014,.722);
    Stops.Press(RedHot,P(-2.284,0,.731),P(.024,.087,.057),.007);
    M.Rod(Grey,P(.219,0,1.062),P(.219,0,1.104),.062,18);
    M.Bar(Bright,P(.18,0,1.106),P(.284,0,1.106),.033,.017);
    FMesh& Glasswork=D.Add(Outside);
    Glasswork.Surface(Glass,16,4,[](double U,double V){
        const double Edge=U*2.-1.;
        return P(.071-.066*V-.127*Edge*Edge,.306*Edge,1.014+.157*V-.089*Edge*Edge);},
        [](double,double){return X+Z*.3;});
    for (double S:{-1.,1.})
    {
        const P Joint(-.133,.331*S,.924);
        M.Rod(Alloy,Joint,P(-.141,.363*S,.714),.016);
        M.Rod(Alloy,Joint,Joint+P(-.016,0,.167),.013);
        WingMirror::Race(D,M,Joint,Joint+P(-.061,.189*S,.043),Helmet+P(.119,0,.038),P(.076,.161,.154),Alloy,true);
        Number(M,P(-.479,.421*S,.608),Y*S,Z,.134,39,Ink);
        M.Bar(Ink,P(-.817,.396*S,.414),P(-.234,.407*S,.402),.019,.034);
        M.Bar(Padded,P(-.886,.293*S,.806),P(-.261,.294*S,.726),.036,.044);
        for (int I=0;I<13;I++)
        {
            const double At=.356+I*.069;
            const double Outer=S*(.419-.033*(At-.356));
            M.Bar(Gun,P(At,Outer,.668),P(At-.056,Outer-.037*S,.819),.034,.016);
            M.Bar(Paint,P(At+.007,Outer+.006*S,.677),P(At-.049,Outer-.032*S,.809),.021,.019);
        }
        for (double From:{.259,1.352})
        {
            const P Pin(From,S*(From>.5?.359:.426),.583);
            M.Bar(Padded,Pin,Pin+P(.007,-.044*S,.221),.031,.027);
            M.Press(Bright,Pin+P(0,.009*S,.031),P(.066,.019,.061),.007);
        }
        for (int K=0;K<6;K++)
        {
            const P Port(.486+.153*K,.362*S,.532);
            M.Rod(Gun,Port,Port+Y*.138*S,.036,12);
            M.Rod(Grey,Port+Y*.137*S,P(.118,.507*S,.301+.017*K),.031,10);
        }
        const P Tail(-1.727,.499*S,.393);
        M.Tube(Gun,P(.246,.504*S,.343),Tail,.083,.052,14);
        M.Rod(Alloy,Tail,Tail-X*.131,.059,14);
        M.Rod(Black,Tail-X*.121,Tail-X*.137,.043,14);
        for (int J=0;J<12;J++)
            M.Rod(Grey,P(.061-J*.118,.515*S,.35+.003*J),P(.043-J*.118,.515*S,.35+.003*J),.082-.002*J,12);
        for (int Index:{0,2})
        {
            const int N=Index+(S<0.?0:1);
            const P Hub=D.Hub(N);
            const P Center(Hub.X,.219*S,.406);
            const P Drum=Hub-Y*.089*S;
            FMesh& Axle=D.Add(static_cast<EChannel>(LinkFL+N),Center);
            Axle.Rod(Gun,Center,Drum,.053,10);
            Axle.Rod(Alloy,Center+Z*.177,Drum+Z*.051,.019,8);
            Axle.Rod(Carbon,Center-X*.346,Drum-Z*.029,.026);
            Axle.Rod(Grey,Drum+Y*.017*S,Drum-Y*.033*S,.174,18);
            Axle.Rod(Gun,Drum-Y*.019*S,Drum-Y*.048*S,.124,16);
            for (int K=0;K<5;K++)
            {
                const double Drop=.017*K;
                const P End=Drum-P(0,S*(.06+.042*K),.117+Drop);
                Axle.Bar(Grey,Center-P(0,0,.104+Drop),End,.056,.014);
            }
        }
        if (D.Kit)
        {
            const P Light(1.781,.561*S,.682);
            M.Rod(Grey,P(1.619,.296*S,.426),Light,.026);
            M.Tube(Paint,Light-X*.121,Light,.047,.134,16);
            M.Rod(Alloy,Light,Light+X*.047,.133,18);
            M.Rod(Ice,Light+X*.046,Light+X*.056,.111,20);
        }
        else
        {
            const P Light(1.851,.392*S,.527);
            M.Rod(Grey,P(1.742,.246*S,.396),Light,.021);
            M.Tube(Paint,Light-X*.123,Light,.036,.084,14);
            M.Ring(Alloy,Light,X,.081,.013,16,6);
            M.Rod(FFinish(255,231,161,EMat::Lamp),Light,Light+X*.012,.069,14);
        }
    }
    Seat(D,M,Hip,Helmet,Wheel,Foot,.935,Shell);
}

static void Temper(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(64,240,229);
    const P Hip(-.189,0,.193),Head(-.227,0,.774),Wheel(.179,.119,.528),Foot(.429,.174,.127);
    M.Loft(Black,{{-.764,.123,.316,.049},{-.53,.107,.404,.071},
        {.429,.107,.347,.06},{.736,.126,.283,.041}},.332);
    M.Block(Gun,P(-.492,0,.171),P(.361,.714,.173));
    M.Rod(Grey,P(-.513,-.496,.152),P(-.513,.496,.152),.049,12);
    M.Press(Paint,P(-.659,0,.251),P(.229,.661,.211),.051);
    M.Press(Carbon,P(-.763,0,.261),P(.043,.58,.156),.013);
    M.Press(Stripe,P(-.786,0,.304),P(.021,.539,.033),.007);
    M.Press(Scarlet,P(-.793,0,.253),P(.017,.432,.026),.009);
    Stops.Press(RedHot,P(-.803,0,.232),P(.021,.469,.029),.007);
    M.Rod(Grey,P(.194,0,.154),P(.161,0,.471),.031);
    M.Loft(Paint,{{.216,.418,.131,.036},{.289,.363,.161,.094},
        {.538,.214,.169,.109},{.719,.166,.134,.046}},.516);
    M.Bar(Carbon,P(.263,0,.451),P(.586,0,.294),.144,.043);
    M.Bar(Stripe,P(.266,0,.474),P(.58,0,.317),.046,.019);
    M.Loft(Paint,{{.636,.141,.331,.061},{.719,.156,.541,.089},
        {.811,.14,.457,.061},{.867,.117,.27,.036}},.427,20);
    M.Loft(Carbon,{{.657,.079,.457,.023},{.749,.069,.573,.024},{.861,.061,.377,.017}},.437,18);
    M.Press(Black,P(.841,0,.154),P(.074,.491,.086),.029);
    for (int I=-3;I<=3;I++)
    {
        M.Bar(Grey,P(.881,.053*I,.132),P(.881,.053*I,.168),.016,.007);
        M.Block(Black,P(-.699,.077*I,.366),P(.103,.037,.021),FRotator(-9.,0,0));
    }
    M.Rod(Alloy,P(-.849,-.437,.123),P(-.849,.437,.123),.029,12);
    M.Press(Carbon,P(-.418,0,.496),P(.089,.419,.413),.026,.641);
    M.Press(Paint,P(-.459,0,.491),P(.06,.373,.389),.029,.591);
    Number(M,P(-.494,0,.499),-X,Z,.134,28,Black);
    for (double S:{-1.,1.})
    {
        const P Rail(-.084,.574*S,.171);
        M.Loft(Paint,{{-.341,.131,.119,.076,.419*S},{-.236,.194,.117,.121,.466*S},
            {.124,.214,.134,.129,.457*S},{.299,.133,.113,.067,.423*S}},.383);
        M.Bar(Stripe,P(-.284,.583*S,.16),P(.183,.591*S,.201),.034,.036);
        M.Bar(Carbon,P(-.231,.583*S,.228),P(.131,.598*S,.25),.033,.063);
        M.Rod(Grey,Rail,P(-.083,.221*S,.147),.026);
        M.Rod(Gun,P(-.318,.579*S,.118),P(.196,.593*S,.086),.027,10);
        M.Bar(Carbon,P(.391,.441*S,.156),P(.173,.214*S,.106),.046,.073);
        M.Rod(Alloy,P(.511,.103*S,.159),P(.511,.503*S,.15),.024);
        M.Rod(Gun,P(.311,.117*S,.111),P(.491,.498*S,.157),.019);
        M.Rod(Alloy,P(-.854,.433*S,.123),P(-.611,.341*S,.117),.029);
        M.Bar(Stripe,P(-.853,.417*S,.129),P(-.817,.319*S,.129),.047,.069);
        M.Bar(Ice,P(.837,.259*S,.157),P(.786,.493*S,.177),.029,.034);
        M.Bar(Carbon,P(-.404,.216*S,.241),P(-.389,.249*S,.662),.023,.037);
        if (D.Kit)
        {
            M.Bar(Carbon,P(-.647,.261*S,.237),P(-.747,.299*S,.438),.061,.034);
            M.Foil(Stripe,P(-.862,0,.47),P(-.721,0,.423),P(-.708,.53*S,.414),P(-.843,.536*S,.477),.019);
            M.Press(Carbon,P(-.773,.534*S,.449),P(.161,.019,.129),.009,.476);
        }
    }
    Seat(D,M,Hip,Head,Wheel,Foot,.791,Stripe);
}
}
void FDesign::HeritageRacer()
{
    if (Is(TEXT("compactcart"))) HistoricGrid::Temper(*this);
    else if (Is(TEXT("silverscreen"))) HistoricGrid::Ravenna(*this);
    else HistoricGrid::Sextant(*this);
}
}
