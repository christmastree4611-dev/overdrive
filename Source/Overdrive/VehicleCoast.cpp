#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace Offshore {
// Each vane twists from a steep pitch at the hub to a thin, swept rim.
// Its leading edge faces away from the cavitation pocket at the root.
static void Screw(FMesh& Mesh,double Radius,int Number,double Sign,FFinish Metal)
{
    Mesh.Loft(Gun,{{-.33*Radius,0,.12*Radius,.12*Radius},
        {-.11*Radius,0,.23*Radius,.23*Radius},{.19*Radius,0,.23*Radius,.23*Radius},
        {.39*Radius,0,.14*Radius,.14*Radius}},1.,14);
    for (int K=0;K<Number;K++)
    {
        const FQuat Index(X,Tau*K/Number);
        auto Blade=[&](double U,double V,double Face)
        {
            const double Chord=(V-.5)*(.32+.19*FMath::Sin(U*Half)-.191*U*U)*Radius;
            const double Angle=.877-.614*U;
            return Index.RotateVector(P(-Chord*FMath::Sin(Angle)+Face*(.035-.022*U)*Radius,
                Radius*(.137+.85*U-.069*U*V),
                Sign*(Chord*FMath::Cos(Angle)+U*U*Radius*.287)));
        };
        for (double Side:{-1.,1.})
            Mesh.Surface(Metal,5,3,[&](double U,double V){return Blade(U,V,Side);},[&](double,double){return X*Side;});
        for (double End:{0.,1.})
        {
            const P Normal=Index.RotateVector(Z*(2.*End-1.)*Sign);
            Mesh.Surface(Metal,5,1,[&](double U,double V){return Blade(U,End,2.*V-1.);},
                [&](double,double){return Normal;});
        }
        Mesh.Quad(Bright,Blade(1,0,-1),Blade(1,1,-1),Blade(1,1,1),Blade(1,0,1),Index.RotateVector(Y));
    }
    Mesh.Rod(Alloy,-X*Radius*.334,-X*Radius*.39,.113*Radius,6);
}
static void Seal(FMesh& M,P Center,double Radius,int Count)
{
    M.Ring(Alloy,Center,X,Radius,Radius*.061,28,6);
    M.Ring(Gun,Center+X*.028,X,Radius*.947,Radius*.031,28,6);
    for (int I=0;I<Count;I++)
    {
        const P Bolt=Center+FQuat(X,Tau*I/Count).RotateVector(Z)*Radius;
        M.Rod(Gun,Bolt+X*Radius*.041,Bolt+X*Radius*.078,Radius*.029,6);
    }
}
static void PressureHull(FDesign& D,FMesh& M,FMesh& Glazing)
{
    const FFinish Paint=D.Paint,Accent=D.Livery?D.Accent:Charcoal;
    const double A=D.A;
    M.Loft(Paint,{{-A*.921,.115,.178,.201},{-A*.819,.125,.416,.391},
        {-A*.471,.06,.725,.587},{-.411,.028,.792,.657},{.103,.007,.814,.681},
        {.716,.016,.798,.657}},.864,24);
    M.Loft(Charcoal,{{.716,-.249,.798,.389},{1.416,-.239,.666,.349},
        {1.826,-.231,.53,.266},{2.191,-.197,.31,.141},{2.329,-.166,.143,.091},
        {2.367,-.143,.049,.034}},.815,24);
    // The observation blister lies under both seals. The interior camera sees
    // the instrument binnacle instead of the inner face of the acrylic.
    Glazing.Sphere(Glass,P(1.479,0,.087),P(1.034,.689,.704),32);
    M.Loft(Accent,{{.381,.012,.831,.712},{.447,.016,.83,.707},{.652,.016,.818,.694},
        {.821,.014,.779,.646}},.827,24);
    M.Loft(Paint,{{.718,.043,.746,.635},{.946,.083,.69,.637},{1.192,.087,.688,.686}},1.,24);
    Seal(M,P(1.168,0,.083),.69,20);
    Glazing.Ring(Gun,P(1.727,0,.087),X,.683,.019,32,6);
    for (double Sign:{-1.,1.})
        for (int I=0;I<9;I++)
        {
            const double V0=1.847*(1.-I/9.),V1=1.847*(1.-(I+1.)/9.);
            auto Arc=[&](double V)
            {
                return P(1.479+1.04*FMath::Cos(V),Sign*.461*FMath::Sin(V),.087+.531*FMath::Sin(V));
            };
            Glazing.Rod(Alloy,Arc(V0),Arc(V1),.016,6);
        }
    // Insulated conning tower, hatch, stanchions, sensor mast and lifting eyes.
    M.Loft(Accent,{{-1.433,.476,.119,.144},{-1.147,.581,.319,.243},
        {-.922,.666,.331,.246},{-.276,.688,.323,.231},{-.163,.629,.173,.119}},.491,18);
    M.Rod(Grey,P(-.626,0,.841),P(-.626,0,.939),.311,20);
    M.Rod(Paint,P(-.626,0,.941),P(-.626,0,.976),.254,20);
    M.Ring(Bright,P(-.626,0,.969),Z,.257,.016,22,5);
    M.Ring(Red,P(-.626,0,1.054),Z,.103,.014,14,5);
    M.Rod(Grey,P(-.626,0,.978),P(-.626,0,1.056),.028);
    for (int I=0;I<3;I++) M.Rod(Red,P(-.626,0,1.054),P(-.626,0,1.054)+FQuat(Z,Tau*I/3.).RotateVector(X*.103),.011);
    M.Rod(Gun,P(-1.021,0,.762),P(-1.021,0,1.28),.054,10);
    M.Rod(Alloy,P(-1.021,0,1.111),P(-1.021,0,1.318),.032,10);
    M.Rod(Grey,P(-1.086,0,1.289),P(-.917,0,1.289),.059,10);
    M.Rod(Scarlet,P(-1.082,0,1.289),P(-1.109,0,1.289),.041,10);
    M.Rod(Ice,P(-.938,0,1.289),P(-.909,0,1.289),.043,10);
    const P Tail(-A+.081,0,.091);
    M.Ring(Gun,Tail,X,.502,.096,28,8);
    M.Ring(Accent,Tail-X*.078,X,.515,.037,28,6);
    M.Rod(Carbon,Tail+X*.107,Tail+X*.392,.119,12);
    Screw(D.Add(Prop,Tail),.404,7,1.,Alloy);
    for (int I=0;I<4;I++)
    {
        const P Spoke=FQuat(X,Tau*(I+.5)/4.).RotateVector(Z);
        M.Bar(Grey,Tail+X*.217,Tail+Spoke*.503+X*.061,.059,.041);
    }
    for (double S:{-1.,1.})
    {
        const P Float(0,S*.849,-.143);
        M.Loft(Grey,{{-1.613,Float.Z,.126,.139,Float.Y},{-1.393,Float.Z,.221,.224,Float.Y},
            {1.352,Float.Z,.224,.224,Float.Y},{1.571,Float.Z,.171,.171,Float.Y}},1.,18);
        for (double Loc:{-1.172,.134,1.019})
        {
            const P Center=Float+X*Loc;
            M.Rod(Carbon,Center-X*.052,Center+X*.052,.243,18);
            M.Ring(Alloy,Center,X,.244,.012,18,5);
            M.Bar(Grey,Center+Z*.211,Center-Y*S*.231+Z*.489,.061,.047);
            M.Rod(Gun,Center+P(.017,S*.169,.163),Center+P(-.018,S*.184,.174),.035,6);
        }
        M.Rod(Paint,Float-X*1.141,Float+X*.094,.234,18);
        M.Rod(Paint,Float+X*.176,Float+X*.977,.234,18);
        M.Rod(Gun,Float-X*1.657,Float-X*1.591,.157,14);
        M.Ring(Orange,Float-X*1.661,X,.115,.014,14,5);
        M.Ring(Carbon,Float+X*1.548,X,.171,.033,16,6);
        M.Tube(Bright,Float+X*1.561,Float+X*1.631,.153,.121,16);
        M.Sphere(Ice,Float+X*1.636,P(.047,.113,.113),14);
        M.Rod(Alloy,Float+P(-1.121,S*.234,.037),Float+P(.973,S*.234,.037),.017);
        M.Rod(Gun,P(-1.463,S*.561,-.768),P(1.271,S*.561,-.768),.054);
        M.Rod(Gun,P(1.271,S*.561,-.768),P(1.463,S*.561,-.631),.048);
        for (double Loc:{-.967,.736})
        {
            const P Foot(Loc*1.284,S*.561,-.768);
            M.Bar(Carbon,P(Loc,S*.423,-.361),Foot,.107,.098);
            M.Bar(Bright,P(Loc,S*.791,-.225),Foot,.051,.047);
        }
        M.Foil(Paint,P(-A+.195,0,.161),P(-A*.609,0,.157),P(-A*.759,S*D.B,.191),P(-A*.928,S*D.B,.191),.063);
        M.Bar(Accent,P(-A+.256,S*.919,.19),P(-A*.716,S*.919,.173),.127,.069);
        const P Hinge(-A+.211,S*.653,.184);
        FMesh& DivePlane=D.Add(Elevator,Hinge);
        DivePlane.Foil(Accent,P(-.197,-S*.173,0),P(.012,-S*.187,0),P(-.014,S*.437,.017),P(-.169,S*.43,.017),.038);
        M.Ring(Amber,P(-.233,S*.316,.786),Y,.076,.023,13,6);
    }
    D.Cabin(.543,.096,.353,1.387,1.988,true);
    D.GlazedCabin(.511,.037,.831,true);
}

static void Slipstream(FDesign& D,FMesh& M,FMesh& Glazing)
{
    const FFinish Paint=D.Paint,Accent=D.Livery?D.Accent:White;
    const double A=D.A;
    M.Loft(Paint,{{-A+.16,.016,.697,.273},{-A*.812,.051,.762,.364},
        {-A*.569,.133,.768,.403},{-.601,.046,.846,.391},{-.088,.017,.829,.374},
        {A*.481,-.014,.744,.313},{A*.812,-.047,.431,.207},{A*.959,-.113,.241,.089},
        {A,-.107,.126,.041}},.47,24);
    M.Loft(Carbon,{{-A+.172,-.243,.642,.064},{-.991,-.268,.816,.133},
        {.839,-.266,.754,.117},{2.324,-.169,.343,.031},{A-.048,-.141,.154,.027}},.419,20);
    M.Loft(Accent,{{-2.261,.342,.231,.069},{-1.746,.429,.451,.136},{-1.297,.516,.526,.146},
        {-.864,.534,.483,.197},{-.611,.489,.391,.171}},.627,20);
    M.Press(Gun,P(-2.504,0,.067),P(.139,1.016,.162),.043);
    M.Press(Shadow,P(-2.577,0,.067),P(.027,.976,.131),.013);
    for(int I=-5;I<=5;I++)
        M.Bar(I==0?Plasma:Scarlet,P(-2.595,I*.082-.023,.034),P(-2.595,I*.082+.017,.097),.029,.031);
    for (int I=0;I<6;I++)
    {
        const double T=I*.157;
        const P Slot(-2.202+.934*T,0,.451+.246*T);
        M.Block(Shadow,Slot,P(.104,.459+.319*T,.029),FRotator(14,0,0));
        M.Block(Alloy,Slot+P(-.037,0,.02),P(.024,.428+.316*T,.018),FRotator(14,0,0));
    }
    // A continuous windscreen with a thin perimeter gasket and one spine.
    auto Surface=[](double U,double V)
    {
        const double T=(U-.5)*Half*1.914;
        const double Angle=V*Half;
        return P(.154+1.47*FMath::Sin(T),.591*FMath::Cos(T)*FMath::Cos(Angle),
            .268+(.603-.124*U)*FMath::Cos(T)*FMath::Sin(Angle));
    };
    Glazing.Surface(Glass,26,16,Surface,[](double U,double V){return P(U*2.-1.,FMath::Cos(V*Half),FMath::Sin(V*Half));});
    for (int K=0;K<18;K++)
        M.Rod(Gun,Surface(.281,K/18.),Surface(.281,(K+1.)/18.),.028,7);
    for (double S:{-1.,1.})
    {
        M.Loft(Carbon,{{-A,.031,.316,.308,S*.941},{-A*.843,.056,.367,.371,S*.923},
            {-A*.516,.064,.326,.394,S*.899},{-A*.112,.041,.291,.266,S*.895},
            {A*.418,-.029,.258,.226,S*.899},{A*.736,-.102,.198,.154,S*.967},
            {A*.948,-.158,.086,.069,S*1.053}},.716,20);
        M.Loft(Paint,{{-A+.166,.178,.192,.158,S*.949},{-A*.772,.211,.364,.249,S*.924},
            {-A*.562,.238,.344,.197,S*.889},{-A*.174,.173,.324,.179,S*.893},
            {A*.391,.077,.251,.146,S*.922},{A*.792,-.065,.199,.134,S*.961},
            {A*.898,-.113,.121,.061,S*1.024}},.581,18);
        const P Rear(-A-.016,S*.941,.031);
        M.Ring(Alloy,Rear,X,.296,.036,24,6);
        M.Ring(Carbon,Rear-X*.03,X,.274,.027,24,6);
        M.Ring(Plasma,Rear-X*.053,X,.239,.018,24,6);
        M.Rod(Shadow,Rear+X*.019,Rear-X*.019,.256,24);
        Screw(D.Add(S<0.?Prop:PropOther,Rear-X*.069),.221,13,S,Grey);
        M.Sphere(Ice,Rear-X*.126,P(.034,.046,.046),10);
        FMesh& Boost=D.Add(Flame,Rear-X*.127);
        Boost.Loft(Plasma,{{-.879,0,.056,.056},{-.341,0,.223,.223},{0,0,.197,.197}},1.,14);
        Boost.Loft(Ice,{{-.993,0,.014,.014},{-.513,0,.211,.211},{-.169,0,.063,.063}},1.,12);
        const P Pivot(-.439,S*.941,.351);
        M.Ring(Carbon,Pivot,Z,.273,.058,24,6);
        M.Ring(Accent,Pivot+Z*.058,Z,.259,.014,24,6);
        M.Rod(Shadow,Pivot-Z*.041,Pivot+Z*.021,.228,24);
        FMesh& Lift=D.Add(S<0.?MainRotor:CounterRotor,Pivot+Z*.047);
        for (int I=0;I<8;I++)
        {
            const FQuat Q(Z,Tau*I/8.);
            auto Vanes=[&](double U,double V)
            {
                return Q.RotateVector(P(.043+.153*U,.017+.036*U+(.059+.013*U)*(V-.5),.032*(V-.5)));
            };
            Lift.Foil(Grey,Vanes(0,0),Vanes(0,1),Vanes(1,1),Vanes(1,0),.013);
            Lift.Bar(Plasma,Vanes(.81,.03),Vanes(.81,.97),.018,.021);
        }
        Lift.Rod(Accent,-Z*.036,Z*.037,.066,12);
        Lift.Rod(Carbon,Z*.034,Z*.047,.047,12);
        M.Tube(Gun,P(-.439,S*.941,-.321),P(-.439,S*.941,-.127),.274,.293,18);
        M.Rod(Shadow,P(-.439,S*.941,-.314),P(-.439,S*.941,-.346),.24,18);
        M.Ring(Plasma,P(-.439,S*.941,-.357),Z,.231,.023,18,6);
        M.Ring(Grey,P(-.439,S*.941,-.344),Z,.263,.042,18,6);
        for (int I=0;I<5;I++)
        {
            const P Vent(.069+I*.124,S*(1.141-.011*I),.289-.014*I);
            M.Bar(Gun,Vent,Vent+P(.166,-S*.337,-.023),.073,.052);
            M.Bar(Accent,Vent+Z*.031,Vent+P(.141,-S*.334,.014),.031,.021);
        }
        M.Foil(Paint,P(-A+.115,S*.813,.214),P(-A*.448,S*.736,.207),
            P(-A*.817,S*1.083,.719),P(-A+.137,S*1.096,.776),.064,Y);
        if (M.Entry)
        {
            const P Fairing(-A*.738,S*1.301,.189);
            M.Tube(Grey,Fairing-Y*S*.142,Fairing-Y*S*.009,.236,.187,24);
            M.Rod(Carbon,Fairing-Y*S*.012,Fairing,.192,24);
            HistoricGrid::Number(M,Fairing,Y*S,Z,.181,M.Entry,Carbon);
        }
        M.Foil(Accent,P(-A+.137,S*1.096,.776),P(-A*.817,S*1.083,.719),
            P(-A*.857,S*1.136,.793),P(-A+.173,S*1.162,.883),.077,Y);
        M.Bar(Scarlet,P(-A+.109,S*.915,.363),P(-A+.132,S*1.161,.878),.043,.022);
        M.Bar(Plasma,P(-A*.736,S*1.241,-.098),P(.677,S*1.181,-.141),.026,.036);
        M.Bar(Plasma,P(.729,S*1.173,-.146),P(2.211,S*1.152,-.182),.024,.039);
        M.Bar(Ice,P(2.094,S*1.123,-.069),P(2.528,S*1.039,-.117),.041,.057);
        M.Press(Ice,P(A*.942,S*1.053,-.158),P(.092,.157,.091),.019,.749);
        M.Foil(Paint,P(1.11,S*.553,-.013),P(2.585,S*.149,-.109),
            P(2.117,S*.991,-.137),P(1.036,S*.843,-.063),.061);
        M.Bar(Plasma,P(2.015,S*.873,-.081),P(2.556,S*.145,-.056),.027,.033);
        for (int I=0;I<13;I++) M.Rod(Accent,Surface(.323+I*.035,S<0?.927:.073),
            Surface(.358+I*.035,S<0?.927:.073),.018,6);
    }
    D.Cabin(.495,.371,.631,.061,.719,true);
    D.GlazedCabin(.481,.349,-.514,true);
}

static void PersonalWatercraft(FDesign& D,FMesh& M,FMesh& Glazing)
{
    const FFinish Paint=D.Paint,Accent=D.Livery?D.Accent:White;
    const double A=D.A;
    M.Loft(Charcoal,{{-A+.153,.329,.421,.067},{-1.188,.397,.293,.117},
        {-.681,.404,.266,.171},{-.052,.459,.201,.241},{.526,.497,.321,.224},
        {1.097,.421,.342,.151},{1.418,.409,.139,.063}},.563,18);
    M.Loft(Leather,{{-1.163,.512,.183,.063},{-.949,.593,.236,.119},
        {-.814,.596,.231,.117},{-.557,.576,.192,.102},{-.236,.616,.169,.111},
        {-.106,.662,.171,.136},{.073,.693,.127,.114},{.121,.684,.099,.092}},.629,20);
    M.Loft(Paint,{{-.041,.643,.121,.109},{.203,.718,.206,.102},
        {.422,.747,.342,.181},{.661,.711,.424,.201},{.943,.617,.413,.146},
        {1.372,.503,.273,.101},{1.493,.484,.143,.039}},.634,18);
    M.Loft(Accent,{{.475,.921,.153,.032},{.651,.889,.184,.051},
        {.944,.754,.148,.047},{1.38,.591,.084,.027}},.524,16);
    M.Loft(Carbon,{{.994,.755,.076,.062},{1.297,.638,.091,.051},
        {1.41,.581,.081,.041},{1.549,.497,.048,.022}},.612,14);
    const P Grip(.247,.351,1.019),Pin(.414,0,.839),Head(-.097,0,1.427);
    FMesh& Bars=D.Handlebar(Pin);
    Bars.Rod(Gun,Pin,P(.306,0,1.031),.061,12);
    Bars.Press(Leather,P(.309,0,1.019),P(.157,.271,.114),.043,.541);
    Bars.Press(Accent,P(.246,0,1.059),P(.049,.177,.049),.019,.361);
    Glazing.Loft(Carbon,{{.339,.861,.211,.117},{.553,.913,.261,.102},{.689,.871,.211,.063}},.677,16);
    auto Shield=[](double U,double V)
    {
        return P(.636-.149*U-.149*V*V,V*(.231+.033*U),.934+.187*U-.061*V*V);
    };
    Glazing.Surface(Glass,4,12,[&](double U,double V){return Shield(U,2.*V-1.);},
        [&](double,double V){return P(1.,V*2.-1.,.647);});
    D.Laminate=true;
    for (int I=0;I<10;I++) Glazing.Rod(Carbon,Shield(1.,I*.2-1.),Shield(1.,I*.2-.8),.009,6);
    for (double S:{-1.,1.})
    {
        const P Hand=Grip*P(1,S,1);
        Bars.Rod(Alloy,P(.296,S*.094,1.03),Hand,.021);
        Bars.Rod(Rubber,Hand-Y*S*.083,Hand+Y*S*.074,.029,10);
        Bars.Rod(Accent,Hand+Y*S*.069,Hand+Y*S*.091,.029,10);
        Bars.Rod(Bright,Hand+P(.011,-S*.067,-.009),Hand+P(.061,S*.073,-.037),.009);
        Bars.Press(Orange,Hand+P(-.016,-S*.096,.006),P(.042,.031,.026),.012);
        M.Loft(Paint,{{-1.311,.419,.047,.042,S*.242},{-.997,.483,.06,.074,S*.23},
            {-.719,.483,.063,.063,S*.227},{-.539,.444,.044,.101,S*.209}},.619,12);
        M.Rod(Gun,P(-1.123,S*.233,.447),P(-1.266,S*.22,.573),.024);
        M.Bar(Accent,P(-1.266,S*.22,.573),P(-1.169,S*.196,.604),.041,.051);
        M.Bar(Ice,P(.676,S*.407,.742),P(1.011,S*.386,.628),.046,.029);
        M.Bar(Ice,P(1.011,S*.386,.628),P(1.314,S*.286,.559),.026,.031);
        M.Bar(Accent,P(.576,S*.369,.822),P(.751,S*.423,.741),.091,.033);
        M.Bar(Shadow,P(.206,S*.239,.637),P(.612,S*.387,.669),.063,.141);
        for(int I=0;I<4;I++)
        {
            const P Slat(.274+.071*I,S*(.263+.026*I),.596);
            M.Bar(Grey,Slat,Slat+P(.061,S*.027,.139),.024,.018);
        }
        const P Mirror(.464,S*.386,.936);
        Bars.Rod(Carbon,Pin+P(.067,S*.193,.038),Mirror,.019);
        Bars.Press(Paint,Mirror,P(.097,.154,.074),.037,.589);
        Bars.Press(Glass,Mirror-X*.048,P(.013,.119,.051),.006,.677);
        M.Bar(Black,P(-1.372,S*.44,.319),P(.417,S*.446,.359),.166,.062);
        for (int I=0;I<11;I++)
        {
            const P Foot(-1.306+I*.143,S*.438,.349+.003*I);
            M.Rod(Grey,Foot+P(-.031,-S*.057,0),Foot+P(.031,S*.057,0),.011,6);
        }
        M.Bar(Rubber,P(-1.269,S*.533,.313),P(.761,S*.536,.357),.052,.081);
        M.Rod(Alloy,P(-A,S*.32,.17),P(-A-.107,S*.32,.191),.014);
        M.Bar(Scarlet,P(-A-.024,S*.174,.201),P(-A-.024,S*.424,.234),.021,.027);
        M.Press(Carbon,P(-1.444,S*.146,.351),P(.322,.257,.047),.019);
        for (int I=0;I<4;I++) M.Block(Grey,P(-1.543+.069*I,S*.146,.379),P(.024,.181,.011));
    }
    M.Bar(Alloy,P(-A-.107,.32,.191),P(-A-.107,-.32,.191),.022,.032);
    M.Rod(Gun,P(-A+.156,0,-.017),P(-A-.027,0,-.017),.174,16);
    FMesh& Nozzle=D.Add(Rudder,P(-A-.026,0,-.017));
    Nozzle.Tube(Alloy,-X*.19,O,.111,.156,16,false);
    Nozzle.Ring(Carbon,-X*.18,X,.117,.017,16,5);
    Nozzle.Rod(Shadow,-X*.167,-X*.116,.118,16);
    Nozzle.Rod(Grey,-X*.189,-X*.123,.047,12);
    D.BikeRider(D.Livery?D.Accent:Amber,P(-.381,0,.831),Head,Grip,P(-.143,.37,.424),.997);
    D.BikeRig.Quad=true;
    D.Eye=Head+P(.126,0,.046);
    D.SmallConsole(Grip);
}
static void Outboards(FDesign& D,FMesh& M)
{
    for (double S:{-1.,1.})
    {
        const P Engine(-D.A-.041,S*.523,.309);
        M.Press(Gun,Engine+P(.169,0,-.11),P(.412,.363,.633),.076);
        M.Press(Carbon,Engine+P(0,0,-.041),P(.435,.483,.497),.071,.466);
        M.Loft(D.Trim,{{Engine.X-.343,.54,.206,.123,Engine.Y},{Engine.X-.276,.541,.269,.194,Engine.Y},
            {Engine.X+.123,.521,.263,.176,Engine.Y},{Engine.X+.264,.527,.209,.113,Engine.Y}},.511,18);
        M.Press(Carbon,Engine+P(-.047,0,.403),P(.451,.411,.097),.036,.513);
        M.Press(Gun,Engine+P(-.334,0,.217),P(.058,.36,.193),.021);
        for (int I=0;I<4;I++) M.Block(I==0?Scarlet:Shadow,Engine+P(-.367,0,.277-.04*I),P(.023,.321,.023));
        M.Tube(Grey,Engine-Z*.199,Engine-Z*.678,.154,.069,12);
        M.Press(Carbon,Engine+P(-.036,0,-.533),P(.454,.217,.048),.018);
        M.Tube(Gun,Engine+P(-.261,0,-.697),Engine+P(.164,0,-.697),.104,.067,14);
        M.Bar(Alloy,Engine+P(-.117,0,-.697),Engine+P(-.184,0,-.931),.034,.156);
        Screw(D.Add(S<0.?Prop:PropOther,Engine+P(-.334,0,-.697)),.213,5,S,Bright);
        for (double L:{-1.,1.})
        {
            const P Loom=Engine+P(-.043,L*.173,.141);
            const P Bracket=Engine+P(.423,L*.237,-.043);
            M.Rod(Alloy,Bracket,Engine+P(.061,L*.184,-.272),.036);
            M.Rod(Charcoal,Loom,Loom+P(.236,L*.153,.026),.033);
            M.Rod(Charcoal,Loom+P(.236,L*.153,.026),Bracket+Z*.261,.033);
            M.Rod(Charcoal,Bracket+Z*.261,Bracket,.033);
            M.Bar(D.Paint,Engine+P(-.264,L*.267,.147),Engine+P(.101,L*.264,.221),.026,.063);
        }
    }
}

static void OffshoreHull(FDesign& D,FMesh& M,FMesh& Glazing)
{
    const bool Ski=D.Is(TEXT("jetski"));
    const double A=D.A,B=D.B,Depth=Ski?.273:.494,DeckH=Ski?.326:.624;
    // The chine separates the V-shaped planing surface from the painted topsides.
    auto Radius=[&](double T){return B*(.881+.119*FMath::Sin(T*Half)-.84*FMath::Pow(T,4.));};
    auto Height=[&](double T){return DeckH*(.773+.227*T+.228*FMath::Pow(T,4.));};
    auto Bottom=[&](double T){return -Depth+.964*FMath::Pow(T,4.)*DeckH*1.514;};
    auto Edge=[&](double T,double V,double S){return P(Lerp(-A,A,T),S*Radius(T)*(.947+.053*V),
        Lerp(Bottom(T)*.463+Height(T)*.348,Height(T),V));};
    auto Top=[&](double T,double V){return P(Lerp(-A,A,T),Radius(T)*V,Height(T)+.068*(1.-V*V));};
    auto Up=[](double,double){return Z;};
    M.Surface(D.Paint,32,12,[&](double T,double V){return Top(T,V*2.-1.);},Up);
    for (double S:{-1.,1.})
    {
        auto HullDir=[&](double,double){return Y*S-Z;};
        auto Side=[&](double,double){return Y*S;};
        M.Surface(Carbon,32,4,[&](double T,double V){return FMath::Lerp(P(Lerp(-A,A,T),0,Bottom(T)),Edge(T,0,S),V);},HullDir);
        M.Surface(D.Paint,32,4,[&](double T,double V){return Edge(T,V,S);},Side);
        M.Surface(D.Accent,32,3,[&](double T,double V){return Edge(T,.318+.186*V+.308*T,S)+Y*.006*S;},Side);
        M.Surface(Carbon,32,1,[&](double T,double V){return Edge(T,.57+.039*V+.241*T,S)+Y*.006*S;},Side);
        M.Surface(Rubber,32,1,[&](double T,double V){return Edge(T,.882+.118*V,S)+Y*.006*S;},Side);
        if (M.Entry)
        {
            const double MarkRadius=Ski?.103:.197;
            RaceMark::Roundel(M,Y*S,Carbon,M.Entry,[&](double U,double V,double Lift){
                const double T=.548+S*U*MarkRadius/(2.*A);
                return Edge(T,.534+V*.347,S)+Y*(S*(.014+Lift));});
        }
        M.Tri(Carbon,Edge(0,0,S),P(-A,0,Bottom(0)),P(-A,0,Edge(0,0,S).Z),-X);
        M.Quad(Black,Edge(0,0,S),Edge(0,1,S),P(-A,0,Height(0)),P(-A,0,Edge(0,0,S).Z),-X);
        M.Surface(D.Accent,24,2,[&](double T,double V){return Top(T,S*(.061+.196*V))+Z*.007;},Up);
        if (Ski) continue;
        M.Surface(Carbon,24,1,[&](double T,double V){return Top(T,S*(.319+.039*V))+Z*.008;},Up);
        for (double T:{.121,.346,.612,.879})
        {
            const P Cleat=Top(T,S*.876)+Z*.036;
            M.Rod(Grey,Cleat-Z*.039,Cleat+Z*.016,.037);
            M.Bar(Bright,Cleat-X*.114+Z*.021,Cleat+X*.114+Z*.021,.039,.036);
        }
        for (int I=0;I<9;I++)
        {
            const double T=.613+.034*I;
            const P Railing=Top(T,S*.939)+Z*.141;
            M.Rod(Alloy,Railing,Top(T+.034,S*.939)+Z*.141,.016,7);
            if (I%2==0) M.Rod(Alloy,Railing,Top(T-.01,S*.939),.016,7);
        }
    }
    if (Ski)
    {
        PersonalWatercraft(D,M,Glazing);
        return;
    }
    Outboards(D,M);
    M.Press(Carbon,P(-.647,0,.654),P(3.271,1.819,.234),.074);
    M.Press(D.Paint,P(-.527,0,.712),P(3.131,1.964,.113),.046);
    M.Press(Rubber,P(-.511,0,.778),P(2.754,1.792,.052),.021);
    M.Press(Leather,P(-1.696,0,.893),P(.414,1.611,.178),.061);
    M.Press(D.Trim,P(-1.913,0,1.034),P(.176,1.713,.376),.064);
    for (int I=0;I<9;I++)
        M.Press(I==4?Charcoal:White,P(-1.818,(I-4)*.173,1.076),P(.121,.157,.237),.037,.637);
    for (double S:{-1.,1.})
    {
        M.Loft(D.Paint,{{-2.432,.664,.139,.087,S*.837},{-2.036,.776,.121,.191,S*.879},
            {-.721,.846,.091,.123,S*.874},{.754,.81,.117,.143,S*.812},{1.149,.681,.084,.074,S*.762}},.57,16);
        M.Press(Grey,P(-2.954,S*.407,.614),P(1.033,.546,.121),.046);
        for (int I=0;I<7;I++) M.Block(Carbon,P(-3.374+.136*I,S*.407,.681),P(.077,.429,.019));
        M.Press(D.Trim,P(-2.279,S*.386,.729),P(.317,.666,.183),.074,.576);
        M.Press(Rubber,P(-2.377,S*.386,.763),P(.176,.527,.149),.057,.394);
        M.Press(Carbon,P(-3.769,S*.937,.604),P(.496,.149,.097),.034);
        M.Rod(Bright,P(-3.881,S*.937,.634),P(-3.599,S*.937,.757),.027);
        Glazing.Quad(Glass,P(-1.714,S*.897,.913),P(1.047,S*.741,.873),
            P(.382,S*.661,1.373),P(-1.261,S*.904,1.071),Y*S);
        M.Rod(Alloy,P(-1.261,S*.904,1.071),P(.382,S*.661,1.373),.021);
        M.Rod(Carbon,P(1.047,S*.741,.873),P(.382,S*.661,1.373),.033);
        M.Rod(Carbon,P(-1.261,S*.904,1.071),P(-1.714,S*.897,.913),.017);
        M.Sphere(Carbon,P(.924,S*.823,.884),P(.144,.069,.064),10);
        M.Sphere(S>0?FFinish(44,253,149,EMat::Lamp):Scarlet,P(.961,S*.864,.894),P(.112,.046,.039),10);
        M.Bar(Ice,P(1.579,S*.846,.651),P(1.991,S*.761,.684),.034,.034);
        if (D.Kit)
        {
            const P Beam(-1.579,S*.792,1.894);
            M.Rod(Bright,P(-2.153,S*.914,.816),Beam,.045,10);
            M.Rod(Alloy,P(-.806,S*.893,.941),Beam,.033,10);
            M.Rod(Carbon,P(-2.073,S*.886,1.004),Beam,.049,10);
            M.Press(Carbon,Beam+P(.057,-S*.166,-.076),P(.177,.213,.146),.039);
            M.Press(Ice,Beam+P(.141,-S*.166,-.076),P(.022,.191,.096),.011);
        }
    }
    if (D.Kit)
    {
        M.Rod(Bright,P(-1.579,-.794,1.894),P(-1.579,.794,1.894),.051,12);
        M.Rod(Alloy,P(-1.579,0,1.894),P(-1.579,0,2.017),.037,10);
        M.Rod(Gun,P(-1.579,0,1.994),P(-1.579,0,2.029),.071,10);
    }
    auto Wind=[](double U,double V)
    {
        return P(1.047-.665*U+.081*(1.-V*V),V*(.741-.08*U),.873+.5*U);
    };
    Glazing.Surface(Glass,5,16,[&](double U,double V){return Wind(U,2.*V-1.);},
        [](double,double V){return P(1.,(V-.5)*.331,1.324);});
    for (int I=0;I<12;++I)
        M.Rod(Alloy,Wind(1.,I/6.-1.),Wind(1.,(I+1.)/6.-1.),.013,8);
    M.Press(D.Paint,P(.823,0,.762),P(.674,1.492,.243),.081,.543);
    D.Cabin(.806,.923,1.291,-.716,.209);
    D.GlazedCabin(.821,.777,-1.36);
}
}

void FDesign::Marine()
{
    FMesh& M=Add();
    FMesh& Glazing=Add(Outside);
    if (Spec.Kind==EKind::Sub) Offshore::PressureHull(*this,M,Glazing);
    else if (Spec.Kind==EKind::Hover) Offshore::Slipstream(*this,M,Glazing);
    else Offshore::OffshoreHull(*this,M,Glazing);
}
}
