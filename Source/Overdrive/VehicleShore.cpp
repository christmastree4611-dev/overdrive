#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace Littoral {
struct FBuilder
{
    FDesign& D;
    FMesh& M;
    FMesh& G;
    const double A,B,H;
    const FFinish Paint,Ink,Cage,Deck,Timber;
    FBuilder(FDesign& In):D(In),M(In.Add()),G(In.Add(Outside)),A(In.A),B(In.B),H(In.H),
        Paint(In.Paint),Ink(In.Livery?In.Accent:White),Cage(In.Kit>1?In.Accent:Carbon),
        Deck(121,135,146,EMat::Metal),Timber(155,88,52,EMat::Matte) {}

    void Fan(P Center,double Radius,int Count,bool Air)
    {
        FMesh& Blades=D.Add(Air?AirFan:Prop,Center);
        Blades.Rod(Gun,-X*Radius*.161,X*Radius*.236,Radius*.126,14);
        for (int I=0;I<Count;I++)
        {
            FQuat Rotation(X,Tau*I/Count);
            auto Point=[&](double U,double V){
                const double Reach=.093+.907*U;
                const double Width=Air?.077+.029*FMath::Sin(U*Half):.231+.161*FMath::Sin(U*Half);
                return Rotation.RotateVector(P(.097*V*(1.-.649*U),.073*U*U+Width*V,Reach)*Radius);};
            Blades.Foil(Air?Carbon:Alloy,Point(0.,-1.),Point(0.,1.),Point(.916,1.),Point(.916,-1.),Radius*.036,X);
            Blades.Foil(Air?Amber:Grey,Point(.916,-1.),Point(.916,1.),Point(1.,1.),Point(1.,-1.),Radius*.041,X);
        }
    }
    void Seat(P Hip,bool Driver)
    {
        const P Head=Hip+P(.011,0,.614);
        const P Grip=Hip+P(.476,.167,.299);
        M.Press(Leather,Hip-Z*.079,P(.514,.494,.173),.057,.476);
        M.Press(Cage,Hip+P(-.229,0,.157),P(.119,.473,.584),.045,.478);
        M.Press(Leather,Hip+P(-.179,0,.191),P(.123,.387,.493),.034,.512);
        M.Press(Cage,Hip+P(-.214,0,.511),P(.157,.284,.193),.053,.41);
        const P Foot=Hip+P(.534,.126,-.327);
        const P Center(Grip.X,Hip.Y,Grip.Z);
        if (!Driver)
        {
            Rider(D.Add(Occupant),Ink,Hip,Head,Grip,Foot,.89);
            M.Rod(Grey,Center-Y*.204,Center+Y*.204,.021);
            for (double S:{-1.,1.})
                M.Rod(Cage,Center+Y*S*.207,Center+P(.177,S*.201,-.267),.019);
            return;
        }
        D.WheelPilot(Paint,Hip,Head,Center,P(Grip.X,.168,Grip.Z),Foot,.89);
        D.OpenHelm(Center,.168);
        G.Rod(Gun,Center,Center+P(.129,0,-.236),.026,10);
        D.Eye=Head+P(.074,0,.019);
        D.SmallConsole(Grip);
    }
    // Shared skiff construction. Each chine runs from the square transom at
    // U=0 to either a rolled-up planing bow or the point of a deep V.
    void Hull(bool Flat)
    {
        auto DeckAt=[&](double U,double V){
            const double Sweep=FMath::Pow(U,Flat?7.:3.611);
            const double Flare=1.-.086*FMath::Square(1.-U)-(Flat?.147:.916)*Sweep;
            return P(A*(2.*U-1.)-.149*Sweep*V*V,B*V*Flare,
                (Flat?.293:.354)+.092*U+Sweep*(Flat?.168:.127));};
        auto Skin=[&](double U,double V,double S){
            const P Edge=DeckAt(U,S);
            const double Keel=Flat?-.196+.071*U+.541*FMath::Pow(U,5.):
                -.394+.087*U+.747*FMath::Pow(U,3.491);
            const double Chord=Flat?.886+.114*V:V<.486?V*1.741:.846+.154*(V-.486)/.514;
            return P(Edge.X-(1.-V)*FMath::Pow(U,3.)*(Flat?.321:.067),
                Edge.Y*Chord,Lerp(Keel,Edge.Z,V));};
        auto Up=[](double,double){return Z;};
        for (double S:{-1.,1.})
        {
            auto Face=[&](double,double){return Y*S-Z*.431;};
            M.Surface(Carbon,34,5,[&](double U,double V){return Skin(U,V*.453,S);},Face);
            M.Surface(Paint,34,6,[&](double U,double V){return Skin(U,.453+V*.547,S);},Face);
            M.Surface(Ink,34,3,[&](double U,double V){
                return Skin(U,.513+V*.139+U*.193,S)+Y*S*.009;},Face);
            M.Surface(Gun,34,2,[&](double U,double V){
                return Skin(U,.931+V*.069,S)+Y*S*.011;},Face);
            if (M.Entry||!Flat)
                RaceMark::Roundel(M,Y*S,Carbon,48,[&](double U,double V,double Lift){
                    const double T=.411+S*U*.117/A;
                    return Skin(T,.783+.159*V,S)+Y*(S*(.019+Lift));});
            M.Surface(Flat?Deck:Paint,34,8,[&](double U,double V){
                return DeckAt(U,S*V);},Up);
            M.Surface(Black,26,6,[&](double U,double V){
                return DeckAt(.126+U*(Flat?.691:.557),S*.741*V)+Z*.014;},Up);
            M.Surface(Flat?Carbon:Paint,1,11,[&](double U,double V){
                return Skin(0.,V,S)*P(1,U,1);},[](double,double){return -X;});
            for (int I=0;I<10;I++)
            {
                const P Start=DeckAt(I*.1,S);
                const P End=DeckAt((I+1)*.1,S);
                M.Rod(Flat?Cage:Grey,Start,End,.034);
            }
            const P Nav=DeckAt(.689,S)+Z*.021;
            M.Sphere(S>0.?FFinish(87,255,169,EMat::Lamp):Scarlet,Nav,P(.077,.049,.047),12);
        }
        M.Surface(Paint,9,4,[&](double U,double V){
            return FMath::Lerp(Skin(1.,V,-1.),Skin(1.,V,1.),U);},[](double,double){return X;});
        if (Flat)
            M.Surface(Carbon,33,7,[&](double U,double V){
                return FMath::Lerp(Skin(U,0.,-1.),Skin(U,0.,1.),V);},[](double,double){return -Z;});
        for (int I=-5;I<=5;I++)
        {
            M.Surface(Flat?Grey:Gun,18,1,[&](double U,double V){
                return DeckAt(.131+U*(Flat?.671:.546),.132*I+.021*V)+Z*.021;},Up);
        }
    }
    void Marsh()
    {
        Hull(true);
        const P Center(-1.563,0,1.348);
        const double Radius=1.029;
        M.Press(Gun,P(-1.079,0,1.004),P(.648,.64,.717),.069,.478);
        for (double S:{-1.,1.})
        {
            M.Rod(Grey,P(-1.444,S*.316,.363),P(-1.169,S*.303,1.218),.057);
            M.Rod(Cage,P(-.496,S*.781,.377),Center+P(.047,S*.716,.727),.034);
            M.Rod(Cage,P(-2.138,S*.836,.332),Center+P(-.161,S*.791,.614),.034);
            M.Press(Paint,P(-1.122,S*.351,1.136),P(.531,.147,.211),.037);
            for (int I=0;I<4;I++)
            {
                const P Port(-1.302+.127*I,S*.429,1.143);
                M.Rod(Alloy,Port,Port+P(.044,S*.143,-.182),.039);
                M.Rod(Grey,Port+P(.044,S*.143,-.182),P(-1.339,S*.571,.689),.037);
            }
            M.Rod(Gun,P(-1.093,S*.571,.693),P(-1.862,S*.576,.619),.063,12);
            for (int I=0;I<4;I++)
            {
                P Point(-2.097+I*.473,S*.749,.377);
                M.Rod(Black,Point,Point+Y*(S*.239),.03);
            }
            M.Ring(Cage,Center+X*(S*.217),X,Radius,.033,36,6);
            M.Ring(Grey,Center+X*(S*.219),X,Radius*.643,.019,26,4);
            M.Ring(Grey,Center+X*(S*.221),X,Radius*.318,.019,24,4);
            M.Rod(Gun,P(-1.993,S*.747,.792),Center+P(-.202,S*.69,-.55),.041);
            M.Rod(Gun,P(-1.976,S*.782,1.839),Center+P(-.171,S*.783,.556),.041);
            for (int I=0;I<2;I++)
            {
                const P RudderBase(-1.997,S*(.177+I*.394),1.316);
                FMesh& Vane=D.Add(Rudder,RudderBase);
                const double Rise=.751-.167*I;
                M.Rod(Grey,RudderBase-Z*Rise,RudderBase+Z*Rise,.023);
                Vane.Foil(Paint,-X*.496-Z*(Rise*.834),-Z*Rise,Z*Rise,-X*.491+Z*(Rise*.839),.043,Y);
                Vane.Bar(Ink,P(-.439,0,-.178),P(-.052,0,.273),.051,.086);
            }
            M.Rod(Carbon,P(.159,S*.46,.376),P(.241,S*.46,.931),.041);
            M.Rod(Grey,P(.241,S*.46,.929),P(.837,S*.46,.381),.033);
            M.Rod(Gun,P(.073,S*.46,.675),P(.587,S*.46,.497),.027);
            M.Press(Carbon,P(1.492,S*.497,.489),P(.691,.512,.207),.053);
            M.Press(Ink,P(1.492,S*.497,.591),P(.679,.503,.046),.026);
        }
        for (int I=0;I<18;I++)
        {
            const P Point=P(0,FMath::Cos(Tau*I/18.),FMath::Sin(Tau*I/18.))*Radius;
            M.Rod(Gun,Center+Point-X*.221,Center+Point+X*.221,.016,6);
            for (double S:{-1.,1.})
                M.Rod(Grey,Center+Point*.124+X*(S*.221),Center+Point+X*(S*.221),.011,5);
        }
        M.Rod(Cage,P(-1.997,-.761,.799),P(-1.997,.761,.799),.031);
        M.Rod(Cage,P(-1.997,-.761,1.837),P(-1.997,.761,1.837),.031);
        Fan(Center,.978,5,true);
        M.Press(Deck,P(.189,0,.91),P(.686,1.002,.071),.021);
        M.Press(Cage,P(.841,0,.667),P(.286,.563,.636),.043);
        M.Press(Paint,P(.847,0,1.16),P(.267,.631,.372),.079,.423);
        G.Press(Glass,P(.889,0,1.426),P(.039,.566,.199),.013);
        Seat(P(.196,0,1.087),true);
        M.Rod(Cage,P(1.96,-.679,.492),P(1.96,.679,.492),.041);
        for (int I=-2;I<=2;I++)
        {
            const P Lamp(2.023,I*.236,.577);
            M.Rod(Carbon,Lamp-X*.14,Lamp,.107,14);
            M.Rod(Ice,Lamp,Lamp+X*.014,.087,16);
        }
    }
    void JetSprint()
    {
        Hull(false);
        M.Loft(Paint,{{-2.107,.481,.694,.129},{-1.504,.607,.719,.249},
            {-.906,.537,.64,.139}},.419,18);
        M.Press(Carbon,P(-1.51,0,.809),P(.761,.618,.137),.044);
        M.Press(Grey,P(-1.51,0,.909),P(.611,.436,.117),.033);
        M.Loft(Black,{{-1.744,.964,.136,.094},{-1.503,1.02,.197,.073},
            {-1.049,1.091,.28,.107}},.494,18);
        for (int I=-1;I<=1;I++)
        {
            const P Air(-1.066,.169*I,1.091);
            M.Rod(Bright,Air,Air+X*.044,.076,14);
            M.Rod(Red,Air+X*.047,Air+X*.051,.059,14);
        }
        for (double S:{-1.,1.})
        {
            const P Back(-.884,S*.651,.381),Top(-.529,S*.521,H-.081);
            const P Front(.881,S*.611,.499),Roof(.331,S*.532,H-.119);
            M.Rod(Cage,Back,Top,.044,10);
            M.Rod(Cage,Top,Roof,.044,10);
            M.Rod(Cage,Roof,Front,.044,10);
            M.Rod(Cage,Top,P(-2.081,S*.783,.428),.038);
            M.Rod(Cage,Top,P(-.788,-S*.534,.463),.033);
            M.Rod(Cage,Back+P(0,0,.173),Front+P(-.019,0,.087),.041);
            M.Rod(Cage,Back+P(.113,0,.533),Front,.029);
            M.Rod(Cage,Top,P(-.529,-S*.521,H-.081),.041);
            M.Rod(Cage,Roof,P(.331,-S*.532,H-.119),.041);
            M.Rod(Ink,Top+X*.227,Top+X*.51,.051);
            M.Press(Carbon,P(-1.771,S*.663,.667),P(.583,.299,.264),.044);
            for (int I=0;I<4;I++)
            {
                const P Port(-1.767+.153*I,S*.351,.776);
                const P Elbow=Port+P(-.061,S*.167,.116);
                M.Rod(Grey,Port,Elbow,.041);
                M.Rod(Alloy,Elbow,Elbow+P(-.433,S*.153,-.031),.043);
            }
            M.Tube(Grey,P(-1.719,S*.671,.867),P(-2.231,S*.683,.627),.089,.113,14);
            M.Rod(Shadow,P(-2.231,S*.683,.627),P(-2.246,S*.683,.626),.086,14);
            M.Press(Carbon,P(-1.928,S*.921,.469),P(.377,.126,.077),.019);
            M.Press(Scarlet,P(-2.119,S*.921,.471),P(.039,.107,.053),.014);
            Seat(P(-.201,S*.286,.69),S<0.);
            M.Bar(Ink,P(.97,S*.476,.491),P(1.981,S*.121,.557),.082,.029);
            M.Press(Black,P(.691,S*.507,.646),P(.221,.323,.187),.043);
            M.Rod(Ice,P(.819,S*.507,.627),P(.862,S*.507,.627),.077,14);
        }
        M.Press(Paint,P(.577,0,.593),P(.587,1.164,.339),.079,.399);
        G.Surface(Glass,16,4,[](double U,double V){
            const double T=U*2.-1.;
            return P(.741-.204*V-.16*T*T,.627*T,.721+.241*V);},[](double,double){return X+Z;});
        M.Press(Black,P(-1.997,0,.237),P(.499,.569,.638),.073);
        M.Rod(Grey,P(-1.961,0,.091),P(-2.293,0,.091),.226,16);
        FMesh& Nozzle=D.Add(Rudder,P(-2.29,0,.091));
        Nozzle.Tube(Carbon,O,-X*.339,.214,.113,18);
        Nozzle.Rod(Shadow,-X*.338,-X*.349,.096,16);
    }
    void Hydroplane()
    {
        M.Loft(Carbon,{{-A+.046,.117,.298,.223},{-2.731,.127,.763,.286},
            {-1.417,.171,1.281,.201},{1.348,.234,1.427,.151},{2.73,.227,1.41,.094}},.371,24);
        M.Loft(Paint,{{-A,.394,.383,.216},{-2.671,.477,.697,.313},
            {-.471,.517,.663,.296},{1.479,.42,.517,.186},{2.816,.273,.318,.116}},.636,24);
        G.Loft(Glass,{{-.586,.689,.427,.194},{.121,.796,.532,.371},
            {.668,.863,.476,.399},{1.321,.691,.469,.279},{1.949,.49,.351,.129}},.831,22);
        M.Loft(Paint,{{-2.481,.658,.473,.163},{-1.291,.834,.497,.326},
            {-.341,.846,.359,.289},{.264,.998,.376,.179}},.717,22);
        M.Rod(Grey,P(-2.167,0,.699),P(-3.809,0,.691),.307,20);
        M.Tube(Gun,P(-3.614,0,.691),P(-A-.026,0,.687),.359,.281,22);
        M.Rod(Shadow,P(-A-.027,0,.687),P(-A-.039,0,.687),.239,20);
        M.Ring(Orange,P(-A-.042,0,.687),X,.198,.017,20,5);
        M.Rod(Alloy,P(-3.081,0,.14),P(-A,0,-.339),.051,10);
        Fan(P(-A+.028,0,-.321),.217,4,false);
        FMesh& Wing=D.Add(PlaningFlap,P(2.976,0,.297));
        M.Press(Cage,P(-3.449,0,1.413),P(.663,3.428,.079),.023);
        M.Press(Ink,P(-3.761,0,1.411),P(.101,3.434,.091),.019);
        for (double S:{-1.,1.})
        {
            const double Side=S*1.449;
            M.Loft(Paint,{{-3.674,.261,.039,.064,Side},{-2.807,.347,.209,.097,Side},
                {-.571,.339,.341,.183,Side},{.277,.159,.437,.319,Side},
                {1.149,.112,.491,.396,Side},{2.411,.143,.466,.387,Side},
                {3.104,.249,.387,.289,Side},{3.609,.323,.296,.162,Side},
                {A,.349,.109,.077,Side}},.469,22);
            M.Loft(Carbon,{{.696,-.193,.279,.117,Side},{1.307,-.261,.341,.087,Side},
                {2.227,-.214,.277,.089,Side},{2.963,-.071,.192,.049,Side}},.386,14);
            M.Foil(Paint,P(-3.649,Side,.237),P(-1.621,Side,.291),
                P(-3.16,Side,1.453),P(-3.769,Side,1.503),.097,Y);
            M.Foil(Ink,P(-3.699,Side,.942),P(-2.499,Side,.911),
                P(-2.746,Side,1.122),P(-3.721,Side,1.171),.103,Y);
            HistoricGrid::Number(M,P(-2.917,Side+S*.063,.711),Y*S,Z,.244,38,Carbon);
            M.Bar(Cage,P(-3.514,Side,.279),P(-2.947,S*.521,.47),.089,.061);
            M.Bar(Cage,P(-2.993,Side,.309),P(-2.206,S*.367,.479),.089,.071);
            M.Press(Scarlet,P(-3.731,Side,1.232),P(.073,.108,.081),.019);
            M.Foil(Ink,P(-1.289,S*.487,.677),P(.311,S*.511,.644),
                P(2.177,S*1.381,.51),P(1.161,S*1.453,.523),.023);
            M.Bar(Paint,P(.539,S*.361,1.107),P(1.723,S*.339,.571),.037,.033);
            M.Bar(Paint,P(.343,S*.424,.867),P(.539,S*.361,1.107),.043,.041);
            M.Rod(Gun,P(1.101,S*.926,.373),P(1.116,S*.939,.511),.026);
            M.Press(Carbon,P(1.13,S*.951,.53),P(.223,.173,.099),.024);
            M.Rod(Ice,P(1.221,S*.944,.521),P(1.241,S*.944,.521),.041,14);
            Wing.Foil(Cage,P(-.241,0,.037),P(.241,0,-.009),P(.181,S*1.343,-.031),
                P(-.236,S*1.346,.037),.041);
            Wing.Foil(Ink,P(-.236,0,.047),P(-.143,0,.041),P(-.147,S*1.331,.031),
                P(-.236,S*1.337,.041),.041);
        }
        D.Cabin(.411,.749,1.079,.627,1.189,true);
        D.GlazedCabin(.413,.692,.183,true);
    }
    void Outrigger()
    {
        const double Port=-1.104,Starboard=1.521;
        M.Loft(Paint,{{-A,.276,.063,.139,Port},{-2.949,.117,.291,.34,Port},
            {-1.167,.087,.467,.483,Port},{1.497,.127,.451,.461,Port},
            {3.071,.177,.237,.423,Port},{A,.358,.031,.303,Port}},.851,22);
        M.Loft(Timber,{{-3.111,.219,.051,.093,Starboard},{-2.328,.076,.191,.166,Starboard},
            {-.209,.031,.267,.266,Starboard},{1.133,.049,.251,.243,Starboard},
            {2.391,.099,.171,.177,Starboard},{3.217,.273,.036,.113,Starboard}},.881,18);
        M.Press(Carbon,P(-.066,Port,.557),P(3.387,.619,.136),.041,.417);
        M.Press(Timber,P(-1.421,Port,.63),P(.558,.654,.091),.018);
        for (double S:{-1.,1.})
        {
            M.Bar(Ink,P(-3.271,Port+S*.169,.243),P(-1.047,Port+S*.469,.213),.043,.084);
            M.Bar(Ink,P(-1.047,Port+S*.469,.213),P(1.476,Port+S*.448,.227),.043,.084);
            M.Bar(Ink,P(1.476,Port+S*.448,.227),P(3.483,Port+S*.073,.411),.043,.084);
            M.Bar(Ink,P(-2.434,Starboard+S*.196,.127),P(.316,Starboard+S*.262,.116),.041,.044);
            M.Bar(Ink,P(.316,Starboard+S*.262,.116),P(2.467,Starboard+S*.172,.164),.041,.044);
            const double At=S*1.187;
            auto Warp=[&](double U){
                return P(At+S*.084*FMath::Sin(U*Half),Lerp(Port-.29,Starboard+.074,U),
                    .529+.207*FMath::Sin(U*Half)-.303*U*U);};
            for (int I=0;I<12;I++)
            {
                const P End=Warp((I+1.)/12.);
                M.Rod(Timber,Warp(I/12.),End,.069,10);
                if (I==0||I==2||I==7||I==10) M.Ring(Ink,End,Y,.069,.014,12,4);
            }
            M.Rod(Timber,Warp(.081),Warp(.526)*P(-1,1,1),.031);
            M.Rod(Carbon,Warp(.081),P(S*2.997,Port,.427),.021);
        }
        for (int I=0;I<13;I++)
        {
            const double Side=-.644+.152*I;
            const double Rise=.563+.092*FMath::Sin(I*.303+.418)-.139*FMath::Square(I/12.);
            M.Bar(I%2?Timber:FFinish(201,132,83),P(-1.437,Side,Rise),P(1.437,Side,Rise),.134,.041);
        }
        const P Foot(.66,-.427,.651);
        const P Head=Foot+P(-.493,0,H-.77);
        M.Rod(Timber,Foot-Z*.184,Head,.077,12);
        M.Rod(Ink,Head-Z*.287,Head+Z*.062,.083,12);
        M.Rod(Grey,Head-Z*.441,P(3.507,Port,.614),.013);
        M.Rod(Grey,Head-Z*.576,P(-3.399,Port,.491),.013);
        M.Rod(Grey,Head-Z*.644,P(.427,Starboard,.213),.014);
        FMesh& Cloth=D.Add(Sailcloth,Foot);
        auto Span=[](double U,double V){
            const P Heel(.369,0,.53);
            const P Peak(-.631,0,5.603);
            const P Clew(-3.847,0,1.393);
            P C=FMath::Lerp(FMath::Lerp(Heel,Peak,U),Clew,V);
            C.Y=.641*FMath::Sin(V*Half)*FMath::Sin((.236+.571*U)*Half);
            C.Z+=.529*U*V;
            return C;};
        for (double S:{-1.,1.})
        {
            for (int I=0;I<10;I++)
            {
                const FFinish Fabric=I==0||I==9?Cage:I==1||I==7||I==8?Ink:Paint;
                Cloth.Surface(Fabric,4,18,[&](double U,double V){
                    return Span((I+U)*.1,V)+Y*S*.006;},[&](double,double){return Y*S;});
            }
            Cloth.Surface(Amber,6,11,[&](double U,double V){
                const double Extent=.167*(1.-FMath::Abs(2.*U-1.));
                return Span(.319+.309*U,.417+Extent*(2.*V-1.))+Y*S*.017;},[&](double,double){return Y*S;});
        }
        for (double Edge:{0.,1.})
            for (int I=0;I<12;I++)
                Cloth.Rod(Timber,Span(Edge,I/12.),Span(Edge,(I+1.)/12.),.036,8);
        Cloth.Rod(Timber,Span(0.,1.),Span(1.,1.),.033);
        Cloth.Rod(Timber,Span(0.,0.),Span(1.,0.),.047);
        Cloth.Rod(Carbon,Span(1.,1.),P(-1.989,0,.231),.017);
        for (int I=0;I<3;I++)
            M.Ring(Carbon,Foot+Z*(.359+I*.083),Z,.081,.019,12,5);
        FMesh& Blade=D.Add(Rudder,P(-3.087,Port,.284));
        Blade.Bar(Timber,P(-.354,0,-.916),P(.326,0,.427),.044,.041);
        Blade.Foil(Paint,P(-.497,0,-.92),P(-.264,0,-.934),
            P(-.013,0,-.359),P(-.249,0,-.359),.061,Y);
        const P Hip(-1.431,Port,.711),Grip(-.953,.199,1.126);
        Rider(D.Add(Occupant),Ink,Hip,Hip+P(.066,0,.621),Grip,Hip+P(.589,.127,-.273),.924);
        M.Rod(Carbon,P(-3.027,Port,.577),P(-1.117,Port+.247,.789),.037);
        M.Rod(Timber,P(-1.117,Port+.247,.789),P(-.966,Port+.219,1.121),.021);
        D.Eye=P(-1.269,Port,1.329);
    }
    void Build()
    {
        if (D.Is(TEXT("airboat"))) Marsh();
        else if (D.Is(TEXT("riverjet"))) JetSprint();
        else if (D.Is(TEXT("outrigger"))) Outrigger();
        else Hydroplane();
    }
};
}
void FDesign::ShoreCraft()
{
    Littoral::FBuilder(*this).Build();
}
}
