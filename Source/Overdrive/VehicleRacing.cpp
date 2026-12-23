#include "VehicleDesign.h"
#include "VehicleMirrors.h"

namespace OD::Coachwork {
namespace Specials {
struct FChassis
{
    FDesign& D;
    FMesh& M;
    const double A,B,H,W,R;
    const FFinish Paint,Trim,Stripe;
    FChassis(FDesign& In):D(In),M(In.Add()),A(D.A),B(D.B),H(D.H),W(D.W),R(D.R),
        Paint(D.Paint),Trim(D.Trim),Stripe(D.Livery?D.Accent:D.Is(TEXT("ecircuit"))?FFinish(154,238,251,EMat::Metal):D.Is(TEXT("vintageGP"))?FFinish(246,226,177):White){}

    void Driver(double Seat,double Floor,double Scale=1.,double Slouch=.066)
    {
        const P Hip(Seat,0,Floor+.137*Scale);
        const P Head=Hip+P(-Slouch,0,.536)*Scale;
        const P Grip=Hip+P(.369,.161,.246)*Scale;
        const P Pedal=Hip+P(.739,.116,-.046)*Scale;
        D.Eye=Head+P(.117,0,D.Is(TEXT("ecircuit"))?.147:D.Is(TEXT("rockbug"))?.074:.021);
        D.SmallConsole(Grip);
        M.Press(Carbon,Hip+P(-.12,0,.124),P(.181,.407,.461)*Scale,.036,.57);
        M.Press(Leather,Hip+P(-.084,0,.131),P(.123,.342,.386)*Scale,.026,.59);
        const P Hub0=Grip*P(1,0,1);
        D.WheelPilot(D.Livery?D.Accent:Paint,Hip,Head,Hub0,Grip,Pedal,Scale);
        M.Rod(Gun,Hub0,Hub0+P(.22,0,-.119),.021);
        FMesh& Wheel=D.Add(ExternalSteer,Hub0);
        Wheel.Ring(Rubber,O,X,Grip.Y,.017,22,5);
        Wheel.Rod(Gun,-Y*Grip.Y,Y*Grip.Y,.021,6);
        Wheel.Block(Carbon,O,P(.045,.124,.071));
        Wheel.Block(Paint,-X*.024,P(.012,.067,.027));
        Wheel.Block(Orange,Z*Grip.Y,P(.031,.028,.024));
        for (int I=-2;I<=2;I++)
            M.Block(I>=1?Orange:Ice,Hub0+P(.131,.031*I,.067),P(.018,.024,.018));
    }
    void Axles(double Floor,double Width,bool LongTravel=false)
    {
        const double Gauge=LongTravel?.042:.023;
        for (int I=0;I<4;I++)
        {
            const double Sign=I%2?1.:-1.;
            const double Axle=I<2?W:-W;
            const P Spindle=D.Hub(I)-Y*(D.TireWidth(I<2)*Sign*.482);
            const P Socket(Axle,Sign*Width,Floor);
            const auto Channel=static_cast<EChannel>(LinkFL+I);
            FMesh& Arms=D.Add(Channel,Socket);
            Arms.Rod(Gun,Spindle,D.Hub(I),Gauge*1.63,9);
            Arms.Rod(Grey,Spindle-Z*Gauge*1.73,Spindle+Z*Gauge*1.73,Gauge*1.5);
            for (double EndX:{-1.,1.})
            {
                const double Reach=FMath::Min(W*.36,A-W-.047);
                Arms.Rod(Carbon,Spindle-Z*Gauge,Socket+X*EndX*Reach,Gauge,7);
                Arms.Rod(Gun,Spindle+Z*Gauge,Socket+X*(EndX*Reach*.81)+Z*.142,Gauge*.71,7);
            }
            const bool ShortTower=LongTravel&&I<2&&D.Is(TEXT("rockbug"));
            P End=Socket+Z*(LongTravel?R*(ShortTower?1.19:1.63):.231);
            FMesh& Damper=D.Add(Channel,End);
            Damper.Rod(Grey,Spindle,End,Gauge*.673);
            const P Lower=FMath::Lerp(Spindle,End,.379);
            Damper.Rod(LongTravel?Amber:Grey,Lower,End,Gauge*.977);
            if (LongTravel)
            {
                const P Axis=(End-Lower).GetSafeNormal();
                const P Cross=End*P(1,0,1);
                M.Rod(Carbon,End,Cross,.034);
                M.Rod(Carbon,End,Socket,.038);
                M.Rod(Carbon,End,P(Axle*.446,Sign*Width*1.694,Floor+.386),.032);
                M.Rod(Grey,End-Y*.046,End+Y*.046,.05,8);
                for (int I0=0;I0<6;I0++)
                    Damper.Ring(Black,FMath::Lerp(Lower,End,.056+.174*I0),Axis,.047,.009,8,4);
            }
            Arms.Rod(Alloy,Socket+Z*Gauge,Spindle,.018);
        }
    }
    void Aero(P Center,double Span,double Length,double Angle,double Thickness,FFinish Finish,bool Plates)
    {
        const FQuat Rot=FRotator(Angle,0,0).Quaternion();
        auto Profile=[&](double U,double V)
        {
            return Center+Rot.RotateVector(P((U-.5)*Length+.044*V*V,V*Span,Length*.064*FMath::Sin(Half*U)));
        };
        for (int I=0;I<4;I++)
        {
            const double U=I*.25;
            M.Foil(I==0&&D.Livery?Stripe:Finish,Profile(U,-1.),Profile(U+.25,-1.),Profile(U+.25,1.),Profile(U,1.),Thickness);
        }
        if (!Plates) return;
        for (double Sign:{-1.,1.})
        {
            const P Tip=Center+Y*Sign*Span;
            M.Foil(Paint,Tip+P(-Length*.521,0,-.069),Tip+P(Length*.59,0,-.106),
                Tip+P(Length*.387,0,.067),Tip+P(-Length*.528,0,.156),.027,Y);
            M.Bar(Stripe,Tip+P(-Length*.487,Sign*.018,.068),Tip+P(Length*.32,Sign*.018,.022),.013,.031);
            if (Center.X<0.&&Length>.317)
                HistoricGrid::Number(M,Tip+P(-.036,Sign*.035,.009),Y*Sign,Z,.084,18,Carbon);
        }
    }
    void Lights(double Rear,double Height,double Width,double Offset=.132)
    {
        FMesh& Stop=D.Add(BrakeLamp);
        for (double Sign:{-1.,1.})
        {
            const P Edge(Rear,Sign*Offset,Height);
            M.Press(Carbon,Edge,P(.087,Width+.031,.082),.019);
            M.Press(Scarlet,Edge-X*.049,P(.021,Width,.047),.009);
            Stop.Block(RedHot,Edge-X*.061,P(.011,Width,.059));
        }
    }
    void Engine(double At,double Height,int Cylinders,double Spread=.19)
    {
        const P Block(At,0,Height);
        M.Press(Gun,Block,P(.631,.386,.363),.045);
        for (double Sign:{-1.,1.})
        {
            const P Cover=Block+P(0,Spread*Sign,.141);
            M.Block(Alloy,Cover,P(.624,.172,.133),FRotator(0,0,Sign*24.));
            M.Block(Carbon,Cover+Z*.062,P(.494,.08,.061),FRotator(0,0,Sign*24.));
            for (int I=0;I<Cylinders;I++)
            {
                double T=(double(I)/(Cylinders-1)-.5)*.469;
                const P Start=Cover+X*T;
                const P Tip=Start+P(-.037,Sign*.083,.199);
                M.Tube(Bright,Start,Tip,.031,.049,10);
                M.Rod(Black,Tip,Tip+Z*.01,.039,10);
                const P Bend=Start+P(-.013,Sign*.172,-.091);
                const P Header=Block+P(-.412,Sign*.301,-.106);
                M.Rod(Grey,Start-Y*Sign*.033,Bend,.031);
                M.Rod(Alloy,Bend,Header,.027);
            }
            const P Exit=Block+P(-.611,Sign*.346,-.022);
            M.Tube(Gun,Block+P(-.406,Sign*.301,-.106),Exit,.068,.081,16);
            M.Rod(Black,Exit,Exit-X*.017,.069,12);
            auto& FlameJet=D.Add(Flame,Exit-X*.02);
            FlameJet.Tube(Orange,-X*.748,O,.004,.059,8);
            FlameJet.Tube(Ice,-X*.245,O,.005,.072,8);
        }
    }
    void ClassicGP()
    {
        const double Seat=-.368,Base=.107;
        Axles(Base+.064,.192);
        Driver(Seat,Base,.983,.067);
        M.Loft(Paint,{{-A,.357,.061,.068},{-A+.119,.361,.183,.137},{-W,.363,.289,.211},
            {-.94,.373,.352,.254},{-.667,.337,.368,.204},{-.514,.314,.387,.182},
            {-.121,.319,.381,.203},{.102,.353,.329,.253},{.367,.37,.344,.284},
            {W-.103,.337,.291,.241},{A-.263,.313,.231,.191},{A-.031,.294,.172,.149}},.841,28);
        M.Loft(Stripe,{{A-.16,.301,.217,.183},{A-.052,.294,.186,.162},{A,.294,.161,.141}},.83,20);
        M.Sphere(Shadow,P(A-.003,0,.297),P(.031,.143,.114),14);
        M.Sphere(Black,P(Seat,0,.501),P(.369,.327,.074),18);
        M.Bar(Stripe,P(.139,0,.596),P(.383,0,.652),.076,.012);
        M.Bar(Stripe,P(.383,0,.652),P(W,0,.586),.076,.012);
        for (double Sign:{-1.,1.})
        {
            const P A0(Seat-.283,Sign*.164,.468),B0(Seat-.334,Sign*.103,.933);
            M.Rod(Alloy,A0,B0,.027);
            M.Rod(Alloy,B0,B0*P(1,0,1)+Z*.023,.027);
            M.Rod(Grey,B0,P(-1.219,Sign*.187,.471),.021);
            M.Bar(Stripe,P(.447,Sign*.349,.356),P(1.01,Sign*.311,.353),.022,.093);
            const P Pod(A-.353,Sign*.327,.461);
            M.Rod(Gun,Pod,P(A-.373,Sign*.19,.341),.021);
            M.Tube(Paint,Pod-X*.096,Pod,.032,.077,14);
            M.Ring(Alloy,Pod,X,.073,.009,16,6);
            M.Rod(FFinish(255,231,166,EMat::Lamp),Pod,Pod+X*.009,.062,14);
            WingMirror::Race(D,M,P(.062,Sign*.269,.532),P(Seat+.379,Sign*.412,.676),D.Eye,P(.106,.15,.111),Bright,true);
            HistoricGrid::Number(M,P(-.312,Sign*.389,.309),Y*Sign,Z,.131,18,Carbon);
        }
        Engine(-1.143,.429,6);
        M.Rod(Grey,P(-A,0,.314),P(-W,0,.338),.073);
        Lights(-A,.343,.077,.05);
        if (D.Kit)
        {
            Aero(P(-A+.186,0,.839),B*.819,.357,-17.,.039,Paint,true);
            for (double Sign:{-1.,1.})
                M.Bar(Grey,P(-A+.161,Sign*.309,.809),P(-W,Sign*.305,.311),.032,.046);
        }
    }
    void EFormula()
    {
        const double Seat=-.441;
        FMesh& Halo=D.Add(Outside);
        Axles(.144,.216);
        Driver(Seat,.088,1.,.073);
        M.Press(Carbon,P(-.163,0,.108),P(W*1.637,B*1.384,.073),.026);
        M.Loft(Paint,{{-A+.027,.319,.186,.107},{-W,.429,.303,.314},
            {-1.008,.504,.391,.408},{-.643,.444,.362,.33},{-.421,.314,.349,.236},
            {.07,.344,.367,.274},{.412,.411,.312,.331},{W-.238,.429,.191,.228},
            {W,.389,.164,.187},{A-.173,.225,.172,.091},{A-.062,.216,.121,.074}},.604,24);
        M.Sphere(Leather,P(Seat,0,.567),P(.479,.301,.083),16);
        for (double Sign:{-1.,1.})
        {
            M.Loft(Paint,{{-A+.103,.43,.149,.11,Sign*B*.705},
                {-W-.124,.535,.237,.287,Sign*B*.693},{-W+.073,.534,.277,.312,Sign*B*.694},
                {-.802,.361,.274,.263,Sign*B*.54},{-.164,.312,.392,.214,Sign*B*.532},
                {.579,.307,.323,.231,Sign*B*.469},{.737,.292,.243,.183,Sign*B*.457}},.548,18);
            M.Block(Black,P(.746,Sign*B*.451,.31),P(.022,.351,.231));
            M.Bar(Stripe,P(-.778,Sign*B*.845,.309),P(-.161,Sign*B*.958,.315),.044,.081);
            M.Bar(Stripe,P(-.161,Sign*B*.958,.315),P(.559,Sign*B*.849,.321),.044,.081);
            HistoricGrid::Number(M,P(-.386,Sign*(B*.928+.027),.311),Y*Sign,Z,.161,41,Carbon);
            for (int I=0;I<3;I++)
                M.Bar(Carbon,P(-.063+I*.139,Sign*B*.958,.275),P(.042+I*.139,Sign*B*.929,.36),.041,.031);
            Halo.Bar(Carbon,P(-.113,Sign*.175,.611),P(-.302,Sign*.247,.865),.039,.049);
            Halo.Rod(Carbon,P(-.302,Sign*.247,.867),P(-.814,Sign*.231,.78),.028);
            Halo.Rod(Carbon,P(-.302,Sign*.247,.867),P(-.258,0,.856),.028);
            M.Foil(Paint,P(W-.182,Sign*B*.503,.187),P(A-.056,Sign*B*.722,.239),
                P(A-.293,Sign*B*.891,.472),P(W-.162,Sign*B*.706,.539),.052,Y);
            const P Root(A-.046,Sign*B*.722,.241),Tip(A-.287,Sign*B*.891,.473);
            M.Bar(Carbon,Root,Tip,.068,.056);
            M.Bar(Ice,Root+X*.03,Tip+X*.03,.044,.029);
            M.Rod(Ice,Tip+X*.019,Tip+X*.048,.024,10);
            M.Foil(Stripe,P(-A+.071,Sign*B*.319,.451),P(-W-.147,Sign*B*.419,.584),
                P(-W-.233,Sign*B*.836,.97),P(-A+.081,Sign*B*.801,.861),.044,Y);
            M.Bar(Plasma,P(-A+.057,Sign*B*.793,.839),P(-A+.022,Sign*B*.288,.437),.027,.027);
            WingMirror::Race(D,M,P(-.031,Sign*.29,.572),P(.078,Sign*.469,.746),D.Eye,P(.129,.193,.096),D.Trim);
        }
        Aero(P(A-.257,0,.147),B*.948,.396,-9.,.052,Carbon,true);
        Aero(P(A-.325,0,.237),B*.904,.147,-17.,.034,Paint,false);
        Aero(P(-A+.208,0,.556),B*.651,.258,-11.,.04,Carbon,false);
        Lights(-A,.347,.154,.108);
    }
    void DragRail()
    {
        const double Seat=-W*.517;
        Axles(.182,.125);
        Driver(Seat,.103,1.,.074);
        M.Loft(Paint,{{-A,.299,.166,.115},{-W,.326,.232,.193},{-W+.473,.284,.241,.193},
            {Seat-.297,.362,.293,.258},{Seat+.224,.318,.321,.216},{Seat+.472,.357,.267,.225},
            {-.281,.247,.186,.149},{W,.181,.118,.102},{A-.062,.144,.088,.043}},.599,18);
        M.Loft(Stripe,{{Seat+.514,.571,.071,.017},{-.172,.397,.049,.02},{W,.265,.041,.021},{A-.069,.181,.031,.016}},.393,12);
        M.Press(Carbon,P(A-.053,0,.144),P(.053,.137,.049),.011);
        M.Block(Ice,P(A-.024,0,.144),P(.014,.113,.028));
        for (double Sign:{-1.,1.})
        {
            const P High(Seat-.206,Sign*.164,.983);
            M.Rod(Gun,P(Seat-.421,Sign*.194,.408),High,.031);
            M.Rod(Gun,P(Seat+.127,Sign*.269,.426),High,.032);
            M.Rod(Gun,High,High*P(1,0,1),.032);
            M.Rod(Grey,P(-W,Sign*.366,R),High,.028);
            M.Rod(Paint,P(-A+.111,Sign*.474,H-.144),P(-W,Sign*.442,.383),.044);
            M.Rod(Rubber,P(-A+.111,Sign*.474,H-.174),P(-A+.174,Sign*.268,.318),.031);
            M.Rod(Alloy,P(-A+.021,Sign*.161,.342),P(-A+.033,Sign*.193,.699),.027);
            M.Rod(Grey,P(-A+.013,Sign*.162,.686),P(-W,Sign*.238,.426),.033);
            M.Rod(Grey,P(-A+.067,Sign*.188,.319),P(-A-.419,Sign*.267,.088),.021);
            M.Rod(Grey,P(-A+.041,Sign*.186,.209),P(-A-.418,Sign*.267,.089),.021);
            M.Rod(Rubber,P(-A-.417,Sign*.234,.079),P(-A-.417,Sign*.299,.079),.071,12);
        }
        Engine(-W+.531,.604,4,.173);
        M.Press(Carbon,P(-W+.527,0,.983),P(.61,.391,.167),.039);
        for (int I=-1;I<=1;I++)
        {
            const P Throat(-W+.845,I*.121,.984);
            M.Ring(Bright,Throat,X,.049,.008,14,5);
            M.Rod(Red,Throat-X*.019,Throat,.041,12);
        }
        Aero(P(-A+.213,0,H-.157),B*.889,.533,-9.,.063,Carbon,true);
        Aero(P(A-.131,0,.117),B*.739,.223,-9.,.029,Paint,false);
        Lights(-A,.322,.148,.092);
        D.DragCanopy();
    }
    void CageRace()
    {
        const bool Sprint=D.Is(TEXT("sprintcar"));
        const bool Crawl=D.Is(TEXT("rockbug"));
        const double Floor=Crawl?.414:Sprint?.218:.261;
        const double Seat=Crawl?-.187:Sprint?-.226:-.247;
        const double RoofZ=Sprint?H-.574:H-.047;
        const double Width=Crawl?.548:Sprint?.417:.439;
        const double Base=Floor+.071;
        const double Hoop=Floor+.431;
        Driver(Seat,Floor+(Sprint?.197:.105),1.,.046);
        Axles(Base,Width*.467,true);
        M.Press(Carbon,P(0,0,Base),P(W*2.117,Width*1.761,.154),.041);
        M.Loft(Paint,{{.267,Hoop-.122,Width*.766,.13},
            {.601,Hoop-.067,Width,.191},{W,Hoop-.109,Width*.898,.156},
            {A-.043,Hoop-.224,Width*.699,.098}},.56,18);
        M.Press(Shadow,P(A-.036,0,Hoop-.229),P(.069,Width*1.251,.147),.029);
        for (int I=-3;I<=3;I++)
            M.Bar(Grey,P(A,Width*.149*I,Hoop-.262),P(A,Width*.149*I,Hoop-.183),.016,.025);
        for (double Sign:{-1.,1.})
        {
            P Back(-.713,Sign*Width,Base),Front(.566,Sign*Width,Base);
            P High(-.591,Sign*Width*.872,RoofZ),Visor(.172,Sign*Width*.916,RoofZ-.032);
            P Dash(.499,Sign*Width,Hoop),Chair(-.641,Sign*Width,Hoop+.073);
            P Tail(-A+.121,Sign*Width*.649,Hoop-.092);
            for (const auto& Rod:TArray<TPair<P,P>>{{Back,High},{Front,Dash},{Dash,Visor},{Visor,High},
                {High,Tail},{Tail,Back},{Back,Front},{Chair,Dash},{Dash,Back},{Front,Chair}})
                M.Rod(Sprint?Grey:Carbon,Rod.Key,Rod.Value,Crawl?.039:.026);
            M.Rod(Paint,Back,Tail,.036);
            M.Rod(Paint,High,High*P(1,0,1),.033);
            M.Rod(Trim,Visor,Visor*P(1,0,1),.033);
            M.Rod(Gun,Chair,Chair*P(1,0,1),.031);
            M.Foil(Paint,Back,Front,Dash,Chair,.037,Y);
            M.Bar(Stripe,Back+P(.103,Sign*.034,.093),Dash+P(-.079,Sign*.034,-.074),.021,.051);
            HistoricGrid::Number(M,P(-.176,Sign*(Width+.056),Base+.196),Y*Sign,Z,.153,Sprint?16:Crawl?66:4,Carbon);
            M.Bar(Carbon,Front+P(.012,Sign*.047,-.067),Back+P(-.061,Sign*.047,-.067),.096,.068);
            if (!Sprint)
            {
                WingMirror::Race(D,M,Dash,P(.511,Sign*(Width+.183),D.Eye.Z-.073),
                    D.Eye,P(.133,.181,.113),Carbon,false,Crawl?1.326:1.565);
                M.Press(Black,Visor+P(-.019,0,.046),P(.141,.152,.116),.026);
                M.Rod(Ice,Visor+P(.046,0,.046),Visor+P(.074,0,.046),.043,12);
                M.Rod(Grey,Tail,Tail+P(-.181,0,.677),.008);
                M.Block(Orange,Tail+P(-.186,0,.666),P(.068,.013,.049));
            }
            if (Sprint)
            {
                M.Rod(Alloy,High,High+P(.086,0,.461),.021);
                M.Rod(Alloy,Visor,Visor+P(.084,0,.409),.021);
                M.Rod(Carbon,High,Visor+P(.084,0,.409),.024);
            }
        }
        if (Sprint)
        {
            Engine(.813,Hoop-.014,4);
            Aero(P(A-.282,0,Hoop-.053),B*.568,.519,-16.,.043,Stripe,true);
            Aero(P(-.081,0,H-.223),B*.786,1.526,-11.,.082,Paint,false);
            for (double Sign:{-1.,1.})
            {
                const P Panel(-.092,Sign*B*.79,H-.231);
                HistoricGrid::Number(M,Panel+P(.349,Sign*.023,-.094),Y*Sign,Z,.196,16,Carbon);
                M.Foil(Paint,Panel+P(-.814,0,-.22),Panel+P(.813,0,-.387),
                    Panel+P(.699,0,.119),Panel+P(-.802,0,.331),.034,Y);
                for (int I=0;I<3;I++)
                {
                    P Slot=Panel+P(-.527+.217*I,Sign*.021,.083);
                    M.Foil(I==2?Carbon:Stripe,Slot-P(.18,0,.297),Slot-P(.048,0,.297),
                        Slot+P(.212,0,.119),Slot+P(.079,0,.119),.022,Y);
                }
            }
            M.Press(Carbon,P(-W,0,Hoop-.127),P(.507,.617,.412),.106,.631);
        }
        else
        {
            M.Press(Paint,P(-.203,0,RoofZ-.009),P(.781,Width*1.843,.059),.029);
            M.Press(Carbon,P(-W,0,Hoop-.158),P(.634,.581,.287),.049);
            if (Crawl)
            {
                const P Wheel(-W-.054,0,Hoop+.018);
                M.Ring(Rubber,Wheel,Z,R*.744,R*.259,24,8);
                M.Rod(Grey,Wheel-Z*.099,Wheel+Z*.113,R*.487,18);
                M.Rod(Carbon,Wheel+Z*.113,Wheel+Z*.121,R*.319,16);
                M.Bar(Stripe,Wheel-Y*R,Wheel+Y*R,.043,.052);
                M.Rod(Gun,P(A,-.502,Floor+.126),P(A,.502,Floor+.126),.078);
            }
            else
            {
                M.Rod(Grey,P(-W,0,Hoop-.181),P(-A,0,Hoop-.17),.061,10);
                Aero(P(-A+.126,0,Hoop+.267),B*.548,.226,-14.,.038,Paint,true);
                for (double Sign:{-1.,1.})
                    M.Rod(Carbon,P(-A+.126,Sign*.293,Hoop+.267),P(-W,Sign*.291,Hoop-.096),.024);
            }
        }
        Lights(-A+.096,Hoop-.091,.103,Width*.601);
    }
    void BatteryKart()
    {
        const double Floor=.066,Width=B*.669;
        Driver(-.149,Floor,.941,.063);
        M.Block(Carbon,P(0,0,Floor),P(W*2.20,B*1.367,.057));
        for (int I=0;I<4;I++)
        {
            const P Center=D.Hub(I)*P(1,0,1);
            FMesh& HalfAxle=D.Add(static_cast<EChannel>(LinkFL+I),Center);
            HalfAxle.Rod(I<2?Alloy:Grey,Center,D.Hub(I),I<2?.024:.029);
        }
        M.Press(Gun,P(-.472,0,.19),P(.259,.647,.296),.045);
        M.Rod(Carbon,P(-W,-.31,.152),P(-W,.31,.152),.103,16);
        for (int I=-4;I<=4;I++)
            M.Bar(Grey,P(-.619,I*.053,.121),P(-.619,I*.053,.311),.026,.031);
        for (double Sign:{-1.,1.})
        {
            const double SideY=Sign*Width;
            M.Press(Paint,P(-.028,SideY,.199),P(.805,.284,.226),.067,.421);
            M.Press(Carbon,P(-.028,SideY+Sign*.101,.199),P(.763,.133,.171),.047,.46);
            for (int I=0;I<5;I++)
            {
                P Center(-.304+I*.111,SideY+Sign*.171,.194);
                M.Bar(Ice,Center-P(.034,0,.041),Center+P(.034,0,.041),.023,.034);
            }
            M.Rod(Gun,P(.293,Sign*.123,.416),P(.711,Sign*.227,.107),.019);
            M.Rod(Carbon,P(-A+.14,Sign*.423,.148),P(-W,Sign*.307,.116),.036);
            M.Press(Ice,P(A-.066,Sign*.391,.2),P(.041,.263,.036),.009);
        }
        M.Block(Paint,P(.524,0,.317),P(.503,.328,.087),FRotator(-32,0,0));
        HistoricGrid::Number(M,P(.543,0,.366),P(.53,0,.848),P(-.848,0,.53),.131,12,Carbon);
        M.Press(Paint,P(A-.16,0,.17),P(.206,B*1.763,.171),.044,.482);
        M.Press(Carbon,P(A-.124,0,.141),P(.167,B*1.81,.072),.021);
        M.Press(Gun,P(-A+.121,0,.152),P(.091,B*1.516,.124),.036);
        Lights(-A+.052,.163,.197,.303);
        if (D.Kit>=2) Aero(P(-.749,0,.363),B*.598,.223,-11.,.031,D.Trim,true);
    }
    void Prototype()
    {
        const double Floor=.079;
        const double Top=H*.718;
        Axles(Floor+.071,.167);
        D.Cabin(.364,.586,H*.807,-.172,.481,true);
        D.GlazedCabin(.364,.586,-.738,true);
        M.Press(Carbon,P(0,0,Floor),P(A*1.934,B*1.683,.066),.029);
        M.Loft(Paint,{{-A+.047,.302,.401,.201},{-W,.371,.554,.319},
            {-.786,.385,.589,.334},{-.123,.384,.566,.349},
            {.568,.319,.492,.258},{1.182,.283,.329,.219},{A-.267,.219,.351,.139},{A-.043,.152,.204,.062}},.592,24);
        D.Add(Outside).Loft(Glass,{{-1.122,.593,.171,.099},{-.789,.683,.329,.226},
            {-.467,.831,.351,.251},{-.148,.848,.363,.239},{.133,.818,.374,.232},
            {.472,.743,.351,.138},{.841,.52,.311,.098}},.783,22);
        D.Add(Outside).Loft(Paint,{{-1.04,.772,.119,.071},{-.699,.953,.206,.087},
            {-.448,1.037,.226,.063},{-.044,1.036,.207,.069},{.224,.973,.153,.052}},.637,18);
        M.Foil(Paint,P(-1.981,0,Top-.121),P(-.616,0,Top-.117),
            P(-.621,0,H-.016),P(-1.794,0,H-.214),.042,Y);
        for (double Sign:{-1.,1.})
        {
            const double SideY=Sign*B*.783;
            WingMirror::Race(D,M,P(.321,Sign*.356,.641),P(.579,Sign*.719,.804),D.Eye,P(.158,.193,.103),Paint);
            // Air tunnels around the inset wheels, fed through the front splitter.
            auto Guard=[&](double U,double V)
            {
                const double TX=Lerp(-A+.067,A-.046,U);
                const double Distance=FMath::Abs(TX)-W;
                const double Load=Bell(Distance/(R*1.77));
                const double Rise=.22+.566*Load+.102*Bell((TX+W+.396)/.923);
                const double Arc=FMath::Sin(Half*V);
                return P(TX,SideY+Sign*B*(V-.5)*.479,Rise-.056+.069*Arc);
            };
            M.Surface(Paint,64,10,Guard,[](double,double){return Z;});
            for (double V:{0.,1.})
            {
                M.Surface(Paint,64,5,[&](double U,double T){
                    P C=Guard(U,V);
                    const double Dx=FMath::Abs(C.X)-W;
                    double Z0=Floor;
                    if (FMath::Abs(Dx)<R+.052)
                        Z0=R+FMath::Sqrt(FMath::Max(0.,FMath::Square(R+.052)-Dx*Dx));
                    C.Z=Lerp(FMath::Min(Z0,C.Z),C.Z,T);
                    return C;},[&](double,double){return Y*Sign*(V>0.?1.:-1.);});
            }
            for (int I=0;I<3;I++)
                M.Surface(Ice,2,6,[&](double U,double V){
                    return Guard(.888+.023*I+.007*U,.213+.604*V)+Z*.016;},[](double,double){return Z;});
            M.Loft(Paint,{{-.991,.263,.218,.163,SideY*.777},{-.759,.288,.339,.198,SideY*.837},
                {.193,.264,.298,.157,SideY*.817},{.412,.251,.219,.124,SideY*.817}},.46,16);
            M.Press(Black,P(.406,SideY*.819,.246),P(.049,.392,.171),.023);
            M.Rod(Gun,P(.158,Sign*.36,.603),P(.089,Sign*.602,.871),.021);
            M.Press(Stripe,P(.093,Sign*.602,.877),P(.169,.167,.079),.026);
            M.Rod(Trim,P(-A+.222,Sign*.504,.29),P(-A+.127,Sign*.484,H-.13),.038);
            M.Bar(Stripe,P(-.574,Sign*B*.993,.201),P(.751,Sign*B*.993,.212),.039,.083);
            for (double EndU:{0.,1.})
            {
                M.Surface(Black,7,2,[&](double U,double V){
                    P Tip=Guard(EndU,U);
                    Tip.Z=Lerp(Floor,Tip.Z,V);
                    return Tip;},[&](double,double){return X*(EndU*2.-1.);});
            }
        }
        M.Press(Carbon,P(-A+.023,0,.316),P(.132,1.214,.381),.031);
        HistoricGrid::Number(M,P(1.38,0,.49),P(.156,0,.988),P(-.988,0,.156),.217,18,Carbon);
        M.Press(Black,P(-A-.037,0,.313),P(.029,1.087,.301),.016);
        M.Press(RedHot,P(-A-.062,0,.348),P(.023,.091,.123),.009);
        for (int I=-4;I<=4;I++)
        {
            M.Bar(Gun,P(-A-.071,.127*I,.083),P(-A-.04,.127*I,.189),.02,.035);
            if (I%2) M.Block(Grey,P(-A-.052,.127*I,.381),P(.037,.091,.01));
        }
        for (double Sign:{-1.,1.})
        {
            const P Exit(-A-.073,Sign*.337,.281);
            M.Rod(Alloy,Exit+X*.09,Exit,.084,14);
            M.Rod(Shadow,Exit,Exit-X*.005,.067,14);
            D.Add(Flame,Exit).Tube(Ice,-X*.633,O,.006,.062,8);
            M.Press(Carbon,P(A-.194,Sign*.549,.183),P(.19,.394,.169),.032);
            M.Foil(Gun,P(A-.189,Sign*.534,.201),P(A-.073,Sign*.534,.243),
                P(A-.39,Sign*.534,.437),P(A-.932,Sign*.534,.294),.028,Y);
        }
        Aero(P(-A+.163,0,H-.121),B*.96,.336,-8.,.051,Carbon,true);
        Aero(P(A-.129,0,.103),B*.981,.231,-3.,.033,Carbon,false);
        Lights(-A+.021,.348,.319,B*.669);
    }
    void Make()
    {
        if (D.Is(TEXT("vintageGP"))) ClassicGP();
        else if (D.Is(TEXT("ecircuit"))) EFormula();
        else if (D.Is(TEXT("dragster"))) DragRail();
        else if (D.Is(TEXT("ekart"))) BatteryKart();
        else if (D.Is(TEXT("prototype"))) Prototype();
        else CageRace();
    }
};
}
void FDesign::RaceMachine()
{
    Specials::FChassis(*this).Make();
}
}
