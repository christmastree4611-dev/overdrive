#include "VehicleDesign.h"

namespace OD::Coachwork {
// Both tracks have their own belt phase. Each straight run translates by one
// pad pitch. Matching pads on the drive and idler turn at the wheel rate.
void FDesign::TrackRun(FMesh& M,double Sign,double Outer,double Row,double Width)
{
    const double Radius=R+.071,Height=Radius+.041;
    const double Pitch=Tau*Radius/18.;
    const int Links=FMath::Max(9,FMath::RoundToInt(Outer*2./Pitch));
    const double Span=.5*Links*Pitch;
    const int Rollers=FMath::Max(4,FMath::CeilToInt(Span/(R*1.146))+1);
    const auto Face=Rims==1?Grey:Rims==2?Gold:Rims==3?Gun:Rims==4?White:Paint;
    const P Center(0,Row,Height);
    M.Press(Carbon,Center,P(Span*2.039,Width*.811,R*1.546),.087);
    for (int J=0;J<Rollers;J++)
    {
        const bool Drive=J==0||J==Rollers-1;
        P Hub=Center+X*Lerp(-Span,Span,J/double(Rollers-1));
        FMesh& Wheel=Add(Sign<0.?TankRollL:TankRollR,Hub);
        const double Thickness=Width*.421;
        const double Size=Drive?R:R*.806;
        Wheel.Rod(Gun,-Y*Thickness,Y*Thickness,Size,18);
        const P Rim=Y*Sign*Thickness;
        Wheel.Rod(Grey,Rim,Rim+Y*Sign*.024,Size*.814,18);
        Wheel.Rod(Face,Rim+Y*Sign*.017,Rim+Y*Sign*.033,Size*.651,16);
        Wheel.Rod(Gun,Rim+Y*Sign*.03,Rim+Y*Sign*.047,Size*.39,14);
        Wheel.Rod(Alloy,Rim+Y*Sign*.041,Rim+Y*Sign*.061,Size*.193,10);
        for (int K=0;K<7;K++)
        {
            const double T=Tau*K/7.;
            const P Bolt=Rim+P(FMath::Sin(T),0,FMath::Cos(T))*Size*.541;
            Wheel.Rod(Gun,Bolt+Y*Sign*.026,Bolt+Y*Sign*.044,Size*.067,6);
        }
        if (!Drive) continue;
        Wheel.Rod(Charcoal,-Y*Width*.379,Y*Width*.379,Radius-.029,18);
        for (int K=0;K<18;K++)
        {
            const double T=Tau*K/18.;
            const P Lug=P(FMath::Sin(T),0,FMath::Cos(T))*Radius;
            Wheel.Block(Rubber,Lug,P(Pitch*.976,Width,.071),FRotator(-20.*K,0,0));
            Wheel.Block(Gun,Lug*1.056,P(Pitch*.441,Width*1.047,.049),FRotator(-20.*K,0,0));
        }
    }
    for (double S:{-1.,1.})
    {
        const P Base=Center+Z*S*Radius;
        M.Block(Rubber,Base-Z*S*.033,P(Span*2.,Width*.957,.051));
        FMesh& Run=Add(S>0.?(Sign<0.?TreadTopL:TreadTopR):(Sign<0.?TreadBaseL:TreadBaseR),Base);
        for (int K=0;K<Links;K++)
        {
            const P Step=X*((K+.5)*Pitch-Span);
            Run.Block(Rubber,Step,P(Pitch*.944,Width,.071));
            Run.Block(Gun,Step+Z*S*(Radius*.056),P(Pitch*.437,Width*1.047,.049));
        }
    }
}
namespace Haul {
static void Lamps(FMesh& M,P Left,double Size,FFinish Light)
{
    M.Press(Carbon,Left,P(.132,.327,.227)*Size,.021);
    M.Press(Grey,Left+X*.066*Size,P(.041,.297,.18)*Size,.014);
    M.Press(Light,Left+X*.089*Size,P(.023,.253,.151)*Size,.009);
}
static void Inchworm(FDesign& D)
{
    FMesh& M=D.Add(),&Windows=D.Add(Outside),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(56,61,68);
    const P Pivot=LiftPin(),Jaw=LiftJaw();
    M.Press(Gun,P(-.354,0,.807),P(3.611,1.881,1.107),.136,.477);
    M.Press(Paint,P(-.257,0,1.361),P(3.824,2.301,.457),.117);
    M.Loft(Paint,{{-2.756,1.517,.793,.394},{-2.541,1.518,1.011,.57},
        {-1.66,1.673,.979,.527},{-.8,1.714,.844,.487}},.457);
    M.Press(Gun,P(-2.728,0,1.599),P(.176,1.51,.826),.049);
    M.Press(Carbon,P(-2.823,0,1.677),P(.061,1.217,.493),.021);
    for (int K=-3;K<=3;K++)
        M.Bar(Grey,P(-2.856,-.55,1.671+.066*K),P(-2.856,.55,1.671+.066*K),.041,.023);
    M.Press(Stripe,P(-2.486,0,1.148),P(.62,2.181,.377),.079,.391);
    M.Rod(Amber,P(-2.747,0,1.041),P(-2.856,0,1.041),.089,16);
    M.Press(Carbon,P(.071,0,1.789),P(2.042,1.696,.443),.061);
    Windows.Loft(Glass,{{-.891,2.39,.657,.349},{-.724,2.443,.776,.571},
        {.847,2.481,.789,.581},{1.126,2.427,.687,.509}},.267,24);
    M.Press(Paint,P(.046,0,3.043),P(2.286,1.91,.197),.061);
    M.Press(Stripe,P(-.247,0,3.169),P(.819,.932,.092),.026);
    D.Cabin(.734,2.021,2.709,.539,1.129,true);
    D.GlazedCabin(.717,2.019,-.596,true);
    D.WindshieldTrim(Windows,[](double U,double V){
        return P(1.129,.619*(2.*V-1.),1.983+U*.891);});
    FMesh& Arms=D.Add(LiftArms,Pivot);
    FMesh& Scoop=D.Add(LiftBucket,Jaw);
    Scoop.Loft(Gun,{{-.104,.089,1.274,.111},{.073,.087,1.434,.277},
        {.427,-.149,1.489,.11},{.589,-.193,1.473,.071}},.273,20);
    Scoop.Block(Paint,P(-.029,0,.396),P(.176,2.874,.839),FRotator(7,0,0));
    Scoop.Bar(Stripe,P(.007,-1.444,.822),P(.007,1.444,.822),.216,.111);
    for (int K=-5;K<=5;K++)
    {
        const P Tip(.526,.259*K,-.234);
        Scoop.Bar(Grey,Tip-X*.307,Tip+X*.144,.127,.073);
    }
    for (double S:{-1.,1.})
    {
        D.TrackRun(M,S,1.643,S*1.058,.633);
        M.Press(Paint,P(-.069,S*1.143,1.418),P(4.24,.687,.128),.041);
        M.Bar(Grey,P(-.891,S*.761,1.967),P(-.848,S*.744,3.026),.093,.111);
        M.Bar(Gun,P(1.111,S*.731,1.949),P(.914,S*.785,3.034),.139,.113);
        M.Bar(Stripe,P(-.209,S*.791,1.961),P(-.201,S*.787,3.049),.087,.084);
        M.Bar(Black,P(-.616,S*.821,2.524),P(-.327,S*.821,2.524),.056,.043);
        for (int J=0;J<6;J++)
            M.Bar(Stripe,P(-2.413+J*.161,S*.991,1.628),P(-2.19+J*.161,S*.993,1.989),.076,.096);
        M.Press(Scarlet,P(-2.77,S*.847,1.681),P(.093,.216,.104),.037);
        Stops.Press(RedHot,P(-2.827,S*.847,1.682),P(.037,.203,.078),.013);
        Lamps(M,P(1.153,S*.729,3.012),1.166,Ice);
        const P Hinge=Pivot+Y*S*1.053;
        M.Bar(Paint,Hinge-Z*.492,Hinge+Z*.119,.291,.364);
        M.Rod(Gun,Hinge,Hinge+Y*.189*S,.206,18);
        M.Rod(Alloy,Hinge+Y*.183*S,Hinge+Y*.219*S,.103,16);
        const P Top=LiftEnd(S)-Pivot;
        const P Foot=Jaw-Pivot+Y*S*1.091;
        const P Start=Y*S*1.069;
        Arms.Bar(Paint,Start,Top,.223,.299);
        Arms.Bar(Paint,Top,Foot,.239,.316);
        Arms.Bar(Stripe,Start+P(.176,.119*S,.029),Top+P(-.036,.119*S,.021),.047,.074);
        Arms.Bar(Stripe,Top+Y*.12*S,Foot+Y*.121*S,.049,.083);
        Arms.Rod(Grey,Top-Y*.129*S,Top+Y*.171*S,.154,16);
        Arms.Rod(Alloy,Foot-Y*.141*S,Foot+Y*.211*S,.144,16);
        Arms.Rod(Gun,Foot+Y*.211*S,Foot+Y*.242*S,.081,12);
        FMesh& Jack=D.Add(S<0.?LiftRamL:LiftRamR,LiftActuator(S));
        Jack.Rod(Bright,O,X,.057,12);
        Jack.Rod(Gun,O,X*.437,.094,14);
        Jack.Rod(Paint,X*.361,X*.467,.102,14);
        Jack.Rod(Grey,X*.441,X*.503,.093,14);
        Scoop.Foil(Paint,P(-.117,1.431*S,-.161),P(.562,1.431*S,-.211),
            P(.419,1.431*S,.237),P(-.117,1.431*S,.837),.114,Y);
        Scoop.Bar(Grey,P(.569,1.439*S,-.189),P(.432,1.439*S,.251),.141,.051);
        for (int K=0;K<4;K++)
            Scoop.Bar(Black,P(.091,1.02*S,.041+.172*K),P(.089,1.379*S,.231+.172*K),.021,.077);
    }
    M.Rod(Gun,P(-1.431,.609,1.993),P(-1.431,.609,2.704),.097,14);
    M.Tube(Grey,P(-1.431,.609,2.646),P(-1.594,.609,2.873),.123,.146,14);
    M.Rod(Shadow,P(-1.584,.609,2.859),P(-1.616,.609,2.891),.124,12);
    const P Strobe(-.789,-.586,3.197);
    M.Rod(Black,Strobe-Z*.084,Strobe,.087);
    D.Add(RotaryBeacon,Strobe).Press(Orange,P(.039,0,.047),P(.139,.113,.141),.021);
}

static void Caltrop(FDesign& D)
{
    const auto Paint=D.Paint,Trim=D.Livery?D.Accent:FFinish(44,62,52);
    FMesh& M=D.Add(),&Windows=D.Add(Outside),&Stops=D.Add(BrakeLamp);
    M.Loft(Trim,{{-3.753,1.309,.971,.297},{-3.331,1.126,1.029,.586},
        {-2.583,.982,.831,.572},{.71,.937,.754,.548},
        {2.531,.966,.849,.526},{3.619,1.218,.794,.373}},.522,18);
    M.Loft(Paint,{{-3.708,1.791,1.187,.477},{-3.407,1.833,1.283,.657},
        {.374,1.864,1.271,.719},{1.306,1.467,1.189,.337},
        {1.943,1.456,1.221,.327},{2.47,1.514,1.179,.337},
        {3.436,1.41,1.011,.291},{3.797,1.367,.912,.233}},.319,20);
    Windows.Loft(Paint,{{.27,1.864,1.269,.715},{.614,1.783,1.164,.286},{1.227,1.906,1.184,.149}},.343,18);
    Windows.Loft(Glass,{{.497,2.307,1.216,.29},{1.077,2.31,1.151,.296},{1.516,2.283,1.127,.287},
        {2.443,2.008,1.153,.249}},.462);
    M.Press(Paint,P(.783,0,2.619),P(1.331,2.341,.143),.067);
    M.Loft(Paint,{{1.037,1.697,1.217,.376},{1.431,1.693,1.177,.382},
        {2.413,1.646,1.156,.238},{2.511,1.639,1.151,.199}},.351);
    M.Press(Trim,P(2.937,0,1.681),P(.959,1.497,.091),.021);
    for (int K=-4;K<=4;K++)
    {
        const P Top(2.896+.089*K,0,1.756);
        M.Bar(Carbon,Top-Y*.666,Top+Y*.666,.046,.037);
        M.Bar(Grey,P(3.81,.109*K,1.237),P(3.81,.109*K,1.501),.029,.044);
    }
    M.Press(Gun,P(3.704,0,1.057),P(.341,2.434,.237),.047);
    M.Press(Black,P(3.483,0,.953),P(.586,1.179,.184),.019);
    Windows.Bar(Carbon,P(2.452,0,2.243),P(1.456,0,2.599),.071,.073);
    Windows.Bar(Gun,P(2.463,0,1.851),P(2.463,0,2.246),.059,.061);
    M.Bar(Paint,P(2.439,-1.111,1.921),P(2.439,1.111,1.921),.129,.183);
    M.Press(Trim,P(-3.679,0,1.614),P(.177,1.664,1.817),.051);
    M.Press(Paint,P(-3.797,0,1.649),P(.109,1.571,1.719),.037);
    M.Press(Gun,P(-3.821,0,.716),P(.211,1.791,.223),.077);
    M.Rod(Gun,P(-1.599,0,2.446),P(-1.599,0,2.636),.58,22);
    M.Rod(Paint,P(-1.599,0,2.613),P(-1.599,0,2.691),.516,24);
    M.Ring(Alloy,P(-1.599,0,2.692),Z,.326,.019,22);
    const P RadarHub(-.519,0,2.681);
    FMesh& Sensors=D.Add(Radar,RadarHub);
    Sensors.Press(Gun,O,P(.206,.781,.146),.039);
    Sensors.Press(Glass,X*.096,P(.031,.681,.081),.014);
    Sensors.Rod(Orange,Y*.314,Y*.404,.036,10);
    for (double S:{-1.,1.})
    {
        M.Press(Trim,P(-1.21,S*1.233,1.421),P(4.858,.211,.214),.043);
        M.Bar(Paint,P(1.149,1.268*S,1.41),P(3.651,1.114*S,1.323),.206,.184);
        M.Bar(Paint,P(2.366,S*1.137,1.808),P(1.433,S*1.059,2.567),.093,.127);
        M.Bar(Gun,P(2.327,S*1.178,1.879),P(1.464,S*1.171,2.563),.104,.137);
        M.Press(Carbon,P(.828,S*1.257,2.199),P(.849,.081,.526),.029);
        Windows.Press(Glass,P(.829,S*1.303,2.219),P(.757,.037,.403),.016);
        M.Press(Trim,P(.741,S*1.314,1.753),P(1.004,.084,.399),.029);
        M.Bar(Gun,P(1.451,1.112*S,2.293),P(1.316,1.451*S,2.131),.047,.051);
        M.Press(Gun,P(1.329,1.483*S,2.086),P(.094,.177,.297),.023);
        M.Press(Glass,P(1.279,1.483*S,2.086),P(.017,.144,.271),.008);
        for (int K=0;K<4;K++)
        {
            const P At(-3.062+.799*K,1.291*S,1.813);
            M.Press(Trim,At,P(.759,.083,.573),.019,.447);
            M.Press(Paint,At+Y*.036*S,P(.711,.064,.503),.023);
            M.Press(Gun,At+P(0,.037*S,.464),P(.477,.083,.224),.034);
            M.Press(Glass,At+P(0,.077*S,.476),P(.377,.026,.149),.017);
            for (double X0:{-.291,.291}) for (double Z0:{-.191,.191})
            {
                const P Bolt=At+P(X0,.059*S,Z0);
                M.Rod(Grey,Bolt,Bolt+Y*.031*S,.027,6);
            }
        }
        M.Press(Black,P(-3.84,.741*S,1.889),P(.064,.074,.924),.023);
        M.Press(Black,P(-3.82,.379*S,2.113),P(.119,.501,.347),.041);
        M.Press(Glass,P(-3.899,.381*S,2.126),P(.047,.444,.244),.02);
        M.Bar(Grey,P(-3.877,.044*S,1.694),P(-3.877,.046*S,1.156),.048,.046);
        M.Bar(Gun,P(-3.811,S*.637,.574),P(-3.814,S*.637,1.241),.063,.046);
        M.Press(Carbon,P(-3.681,S*1.027,1.462),P(.23,.38,.574),.067);
        for (int K=0;K<3;K++)
        {
            const P Lamp(-3.793,1.036*S,1.316+K*.147);
            M.Rod(Grey,Lamp+X*.009,Lamp-X*.043,.071,14);
            M.Rod(K==2?Orange:Scarlet,Lamp-X*.037,Lamp-X*.057,.056,12);
            if (K<2) Stops.Rod(RedHot,Lamp-X*.049,Lamp-X*.064,.049,12);
        }
        Lamps(M,P(3.741,.747*S,1.351),1.29,Ice);
        M.Ring(Amber,P(3.866,.821*S,.951),X,.089,.024,14);
        M.Press(Trim,P(-.221,S*.974,.786),P(1.618,.476,.661),.094,.339);
        for (double K:{.441,.631})
            M.Rod(Alloy,P(-.898,S*1.274,K),P(.49,S*1.274,K),.044,10);
        for (double X0:{-.896,.493})
            M.Rod(Carbon,P(X0,S*1.27,.407),P(X0,S*1.169,1.003),.046);
        for (int I:{0,2,4})
        {
            const int Index=I+(S<0.?0:1);
            const P Hub=D.LinkedHub(Index);
            const P In(Hub.X,.451*S,.733);
            FMesh& Suspension=D.Add(static_cast<EChannel>(LinkFL+Index),In);
            Suspension.Rod(Gun,In,Hub,.146,12);
            Suspension.Rod(Grey,In+P(-.311,0,.234),Hub-Y*.234*S,.047);
            Suspension.Rod(Alloy,In+Z*.407,Hub-Y*.214*S,.071,10);
            M.Block(Charcoal,Hub-P(.533,0,.041),P(.071,.453,.719));
        }
        M.Rod(Gun,P(-3.216,.933*S,2.257),P(-3.216,.933*S,2.587),.077,10);
        M.Rod(Carbon,P(-3.216,.933*S,2.567),P(-3.326,.947*S,3.177),.013);
        M.Bar(Trim,P(2.394,.983*S,2.241),P(1.431,1.033*S,2.609),.083,.071);
        M.Bar(Black,P(2.448,1.066*S,1.796),P(2.448,.981*S,2.244),.059,.071);
        M.Bar(Gun,P(2.463,.934*S,2.019),P(2.463,.213*S,2.139),.029,.024);
        M.Bar(Black,P(-3.236,S*1.246,1.227),P(-.738,S*1.279,1.217),.179,.086);
        M.Bar(Black,P(1.244,S*1.286,1.213),P(2.637,S*1.271,1.229),.157,.091);
        M.Rod(Carbon,P(-3.587,.747*S,2.356),P(-3.491,.748*S,2.654),.041);
        M.Rod(Gun,P(-3.512,.748*S,2.606),P(-2.123,.748*S,2.606),.031);
        M.Rod(Grey,P(-2.136,.748*S,2.381),P(-2.123,.748*S,2.607),.039);
        if (D.Kit)
        {
            const P Gear(-2.677,S*.637,2.567);
            M.Press(Trim,Gear,P(.856,.674,.403),.049);
            M.Press(Paint,Gear+Z*.187,P(.887,.691,.103),.039);
            for (double X0:{-.249,.249}) M.Press(Carbon,Gear+P(X0,0,.206),P(.051,.713,.094),.016);
        }
    }
    D.Cabin(1.091,1.859,2.377,1.121,2.297);
    D.GlazedCabin(1.066,2.037,.511);
}

static void Walrus(FDesign& D)
{
    FMesh& M=D.Add(),&Windows=D.Add(Outside),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Trim=D.Livery?D.Accent:White;
    M.Loft(Gun,{{-2.743,.601,.918,.213},{-2.176,.586,.831,.246},
        {1.471,.578,.834,.253},{2.462,.767,.81,.253},{2.791,.984,.469,.127}},.493,20);
    M.Loft(Paint,{{-2.779,1.157,1.063,.193},{-2.339,1.193,1.107,.22},
        {.34,1.191,1.117,.223},{1.937,1.204,1.061,.217},
        {2.407,1.237,.941,.246},{2.811,1.261,.649,.144}},.462,20);
    M.Loft(Charcoal,{{-2.796,1.251,1.09,.082},{-2.293,1.27,1.173,.106},
        {1.876,1.289,1.184,.109},{2.468,1.314,.998,.091},{2.851,1.332,.711,.067}},.457,22);
    M.Press(Paint,P(.026,0,1.479),P(3.767,2.124,.366),.051);
    M.Loft(Paint,{{-2.617,1.723,.918,.319},{-2.436,1.787,1.036,.491},
        {-.614,1.852,1.044,.593},{-.341,1.843,.987,.613}},.391);
    Windows.Loft(Glass,{{-.47,1.946,.994,.486},{.736,1.949,.997,.524},
        {1.226,1.917,.968,.399},{1.619,1.786,.971,.244}},.339);
    M.Press(Trim,P(-.401,0,2.427),P(2.917,2.107,.169),.047);
    M.Press(Black,P(.569,0,2.531),P(.342,1.851,.116),.033);
    M.Press(Paint,P(1.941,0,1.516),P(.951,1.621,.159),.046);
    Windows.Bar(Charcoal,P(1.631,0,2.029),P(.784,0,2.489),.049,.067);
    Windows.Bar(Charcoal,P(1.638,0,1.648),P(1.638,0,2.029),.051,.067);
    M.Press(Black,P(2.438,0,1.523),P(.137,1.539,.101),.019);
    for (int K=-4;K<=4;K++)
        M.Block(K%2?Carbon:Alloy,P(2.516,.161*K,1.528),P(.031,.084,.071));
    M.Press(Gun,P(-2.611,0,1.904),P(.121,1.594,.859),.039);
    M.Press(Trim,P(-2.671,0,1.886),P(.061,1.503,.754),.019);
    M.Press(Black,P(-2.411,0,1.316),P(.721,1.846,.227),.047);
    M.Ring(Amber,P(2.808,0,.961),X,.081,.024,16);
    M.Block(Carbon,P(2.773,0,1.073),P(.141,.337,.217));
    M.Rod(Grey,P(2.791,0,1.131),P(2.948,0,1.238),.046);
    for (double S:{-1.,1.})
    {
        M.Press(Paint,P(-1.229,S*1.037,1.831),P(1.941,.094,.841),.019);
        M.Press(Trim,P(-1.224,S*1.091,1.713),P(1.944,.031,.147),.012);
        M.Press(Trim,P(.487,S*1.061,1.573),P(1.424,.041,.093),.012);
        M.Bar(Paint,P(-.276,S*.989,1.486),P(-.286,S*.989,2.416),.067,.093);
        M.Bar(Gun,P(1.623,S*.951,1.606),P(.971,S*.934,2.393),.091,.109);
        M.Bar(Trim,P(1.617,S*.961,1.641),P(1.601,S*.932,2.032),.097,.063);
        M.Bar(Trim,P(1.612,S*.912,2.021),P(.897,S*.914,2.421),.091,.067);
        M.Bar(Gun,P(.304,S*.988,1.606),P(.297,S*.988,2.391),.054,.077);
        M.Bar(Carbon,P(1.351,S*.963,1.806),P(1.099,S*1.317,1.866),.033,.053);
        M.Press(Black,P(1.086,S*1.301,1.896),P(.123,.179,.267),.041);
        M.Press(Glass,P(1.021,S*1.301,1.897),P(.021,.159,.244),.007);
        const P Float(-1.128,S*1.161,1.937);
        M.Ring(FFinish(255,86,17),Float,Y,.293,.073,24,8);
        for (int K=0;K<4;K++)
        {
            const double T=K*Half*.5+.789;
            const P Span(FMath::Cos(T),0,FMath::Sin(T));
            const P Tangent=Span^Y;
            M.Rod(White,Float+.293*Span-Tangent*.074,Float+.293*Span+Tangent*.074,.079,10);
        }
        M.Bar(Alloy,P(-1.993,S*1.126,1.437),P(-1.993,S*1.126,2.417),.034,.061);
        M.Bar(Alloy,P(-1.728,S*1.126,1.437),P(-1.728,S*1.126,2.417),.034,.061);
        for (int K=0;K<5;K++)
        {
            const P Step(-1.991,S*1.131,1.554+K*.178);
            M.Rod(Grey,Step,Step+X*.259,.031);
        }
        M.Press(Glass,P(-2.697,S*.383,1.991),P(.047,.617,.347),.019);
        M.Bar(Charcoal,P(-2.729,S*.081,1.797),P(-2.729,S*.081,1.617),.046,.057);
        M.Press(Carbon,P(-2.638,S*.938,1.854),P(.181,.216,.69),.057);
        M.Press(Scarlet,P(-2.73,S*.937,1.896),P(.041,.154,.491),.013);
        Stops.Press(RedHot,P(-2.751,S*.937,1.789),P(.023,.137,.229),.009);
        M.Press(Orange,P(-2.757,S*.937,2.093),P(.023,.157,.109),.009);
        Lamps(M,P(2.584,S*.714,1.462),1.066,Ice);
        const P Light(.557,.579*S,2.619);
        M.Press(S<0.?Red:FFinish(27,77,174),Light,P(.277,.511,.114),.043);
        D.Add(S<0.?BeaconRed:BeaconBlue).Press(S<0.?RedHot:Plasma,Light,P(.293,.533,.137),.041);
        M.Rod(Gun,P(-1.523,S*.766,2.506),P(-1.579,S*.829,2.729),.027);
        M.Rod(Gun,P(-1.564,S*.792,2.651),P(-.434,S*.792,2.651),.027);
        for (double X0:{-D.W,D.W})
        {
            const P Hub(X0,S*1.027,D.R);
            M.Rod(Gun,Hub,Hub-Y*S*.461,.143,12);
            M.Surface(Carbon,20,4,[&](double U,double V){
                const double T=.112+U*(Half-.224);
                return Hub+P(.571*FMath::Cos(T),S*(.273*V-.041),.624*FMath::Sin(T));},
                [](double U,double){return P(FMath::Cos(U*Half),0,FMath::Sin(U*Half));});
            M.Block(Charcoal,Hub-P(.516,0,.021),P(.061,.439,.617));
        }
        M.Press(Gun,P(.037,S*.964,.739),P(1.847,.347,.497),.053);
        M.Rod(Grey,P(-.911,S*1.209,.506),P(.933,S*1.209,.506),.046);
        const P Jet(-2.821,S*.573,.649);
        M.Rod(Shadow,Jet+X*.014,Jet+X*.334,.319,20);
        M.Ring(Carbon,Jet,X,.296,.066,24,7);
        M.Ring(Alloy,Jet-X*.079,X,.279,.021,22,6);
        FMesh& Screw=D.Add(S<0.?AirFan:AirFanOther,Jet-X*.113);
        Screw.Rod(Gun,-X*.076,X*.061,.066,12);
        for (int K=0;K<5;K++)
        {
            const P Rad=FQuat(X,K*Tau/5.).RotateVector(Z);
            Screw.Foil(Grey,Rad*.053-X*.027,Rad*.047+X*.023,Rad*.241+X*.019,
                Rad*.248-X*.026+(X^Rad)*.06,.019,Rad^X);
        }
        if (D.Kit)
        {
            M.Press(Carbon,P(-.977,S*.349,2.623),P(1.006,.491,.209),.041);
            M.Bar(Amber,P(-1.491,S*.351,2.724),P(-.469,S*.351,2.724),.104,.043);
        }
    }
    D.Cabin(.924,1.674,2.168,.664,1.587);
    D.GlazedCabin(.931,1.691,-.279);
}
}
void FDesign::HeavyMachine()
{
    if (Is(TEXT("trackwork"))) Haul::Inchworm(*this);
    else if (Is(TEXT("armoured6x6"))) Haul::Caltrop(*this);
    else Haul::Walrus(*this);
}
}
