#include "VehicleFlightRig.h"

namespace OD::Coachwork {
namespace Exhibition {
static void Wisp(FDesign& D)
{
    FMesh& M=D.Add();
    FMesh& G=D.Add(Outside);
    const FFinish Cream(250,238,190),Slate(27,63,68),Copper(189,101,51,EMat::Metal);
    const FFinish Ink=D.Livery?D.Accent:Cream;
    const FFinish Paint=D.Paint;
    M.Loft(Paint,{{-3.241,1.416,.079,.073},{-2.831,1.389,.177,.187},
        {-1.846,1.393,.314,.353},{-1.081,1.407,.481,.454},
        {-.463,1.414,.529,.489},{.471,1.431,.621,.626},
        {1.466,1.412,.651,.667},{2.021,1.416,.573,.543},{2.279,1.416,.431,.493}},.771,26);
    M.Loft(Ink,{{-3.223,1.414,.094,.088},{-2.831,1.39,.184,.193},{-2.626,1.389,.214,.234}},.757,16);
    M.Loft(Slate,{{-.262,1.942,.284,.053},{.162,1.979,.413,.117},
        {1.199,1.997,.364,.103},{1.749,1.966,.116,.064}},.541,18);
    M.Press(Ink,P(.683,0,2.072),P(.781,.643,.071),.071,.467);
    M.Rod(Gun,P(.837,0,2.089),P(.837,0,2.143),.127,12);
    M.Rod(Bright,P(.837,0,2.143),P(.837,0,2.161),.104,12);
    const P Power(2.427,0,1.414);
    M.Rod(Slate,Power-X*.396,Power-X*.14,.577,20);
    M.Rod(Gun,Power-X*.196,Power+X*.153,.34,24);
    M.Ring(Copper,Power-X*.229,X,.53,.057,24,6);
    // Nine independent cylinder heads, cooling fins and pushrod tubes.
    for (int K=0;K<9;K++)
    {
        const P Out=FQuat(X,Tau*K/9.).RotateVector(Z);
        const P Along=Out^X;
        M.Rod(Gun,Power+Out*.212,Power+Out*.629,.117,10);
        for (int I=0;I<6;I++)
        {
            const P Fin=Power+Out*(.366+I*.044);
            M.Rod(Grey,Fin,Fin+Out*.019,.149,9);
        }
        M.Rod(Charcoal,Power+Out*.603,Power+Out*.687,.139,10);
        M.Rod(Copper,Power+Out*.574-X*.079,Power+Out*.529-X*.257,.053);
        for (double Edge:{-1.,1.})
        {
            const P Tip=Power+Out*.621+Along*Edge*.047;
            M.Rod(Alloy,Power+Out*.229+X*.219+Along*Edge*.074,Tip+X*.139,.017,6);
            M.Rod(Bright,Tip,Tip+X*.144,.044,8);
        }
    }
    M.Tube(Grey,Power+X*.137,Power+X*.406,.301,.176,18);
    M.Rod(Amber,Power+X*.302,Power+X*.513,.139,12);
    M.Tube(Ink,Power+X*.476,Power+X*.753,.161,.069,18);
    Flight::Propeller(D,P(2.889,0,1.414),1.266,2);
    Flight::Tail(D,P(-2.623,0,1.444),1.319,1.541,1.279);
    const P Cockpit(-.827,0,1.83);
    M.Press(Carbon,Cockpit,P(1.036,.841,.082),.067,.733);
    M.Press(Leather,Cockpit+Z*.041,P(.979,.774,.073),.037,.692);
    auto Screen=[](double U,double V){
        const double K=V*2.-1.;
        return P(-.197-.196*U-.143*K*K,K*(.419-.068*U),1.897+.613*U-.158*K*K*U);};
    G.Surface(Glass,5,15,Screen,[](double,double V){return X+Y*(V-.5)+Z*.267;});
    for (int K=0;K<13;K++)
        G.Rod(Slate,Screen(1.,K/13.),Screen(1.,(K+1)/13.),.017,6);
    D.Cabin(.448,1.876,2.302,-.837,-.151,true);
    D.GlazedCabin(.441,1.861,-1.351,true);
    const P TailPin(-2.667,0,1.302),Castor(-2.551,0,.137);
    FMesh& Wheel=Flight::GearLeg(D,2,TailPin,Castor,P(-1.687,0,1.198),.137,true);
    Wheel.Bar(Paint,O,Castor-TailPin,.084,.076);
    Wheel.Foil(Slate,-X*.087,X*.476,Castor-TailPin+P(.083,0,.211),Castor-TailPin+P(-.063,0,.227),.113,Y);
    Wheel.Rod(Gun,Castor-TailPin,P(.62,0,-.011),.034);
    for (double Side:{-1.,1.})
    {
        auto V=[&](double Ax,double Out,double Up){return P(Ax,Side*Out,Up);};
        Wheel.Rod(Gun,V(.589,.259,-.011),Castor-TailPin+V(0,.063,.071),.024);
        Wheel.Rod(Alloy,V(.604,.263,0.),V(.391,.176,-.49),.036);
        Wheel.Rod(Ink,Castor-TailPin+V(.054,.103,.161),Castor-TailPin+V(0,.063,.036),.026);
        M.Bar(Slate,V(-2.592,.021,1.464),V(-2.567,1.336,1.639),.029,.021);
        M.Rod(Grey,V(-2.733,.016,2.371),V(-2.664,1.296,1.623),.011,6);
        G.Bar(Slate,Screen(0.,Side<0.?0.:1.),Screen(1.,Side<0.?0.:1.),.033,.036);
        M.Rod(Ink,V(-1.33,.363,1.761),V(-.316,.469,1.791),.041,10);
        constexpr FContour Profile[]={{-2.831,1.389,.177,.187},{-1.846,1.393,.314,.353},
            {-1.081,1.407,.481,.454},{-.463,1.414,.529,.489},{.471,1.431,.621,.626},
            {1.466,1.412,.651,.667},{2.021,1.416,.573,.543}};
        auto Band=[&](double U,double Angle){
            const int I=FMath::Min(5,int(U*6.));
            auto At=[&](const FContour& Section){
                const double Phase=Angle+.167*Bell((Section.Axial+.83)/1.49);
                return V(Section.Axial,(Section.RadiusY+.011)*Super(FMath::Cos(Phase),.771),
                    Section.CenterZ+(Section.RadiusZ+.011)*Super(FMath::Sin(Phase),.771));};
            return FMath::Lerp(At(Profile[I]),At(Profile[I+1]),U*6.-I);};
        M.Surface(Slate,12,3,[&](double U,double T){return Band(U,-.323+.149*T);},[&](double,double){return Side*Y;});
        M.Surface(Ink,12,2,[&](double U,double T){return Band(U,-.174+.061*T);},[&](double,double){return Side*Y;});
        M.Surface(Slate,12,3,[&](double U,double T){return Band(U,-.113+.113*T);},[&](double,double){return Side*Y;});
        HistoricGrid::Number(M,V(-.601,.562,1.543),Y*Side,Z,.178,9,Ink);
        M.Rod(Slate,V(-1.029,.388,1.079),V(-1.173,.731,.884),.032);
        M.Bar(Grey,V(-1.399,.729,.903),V(-.861,.729,.903),.181,.041);
        const P MainHub=V(.806,1.117,D.R),Pin=V(.916,.406,1.027);
        FMesh& Gear=Flight::GearLeg(D,Side<0.?0:1,Pin,MainHub,V(.174,.167,1.001),D.R,false);
        Gear.Bar(Slate,O,MainHub-Pin,.119,.093);
        Gear.Rod(Grey,V(.146,.289,1.104)-Pin,MainHub-Pin,.047);
        Gear.Rod(Alloy,(MainHub-Pin)*.276,(MainHub-Pin)*.767,.067,9);
        Gear.Rod(Paint,(MainHub-Pin)*.216,(MainHub-Pin)*.506,.084,10);
        // Elliptical swept tips and fabric ribs follow the same section on each wing.
        for (bool High:{false,true})
        {
            const double Span=High?4.244:3.934;
            auto FoilPoint=[&](double U,double V0,double Face){
                const double Round=Sat((U-.828)/.172);
                const double Length=(High?1.416:1.367)*(.971-.084*U)*FMath::Sqrt(1.-.989*Round*Round);
                const double Ridge=.012*FMath::Square(FMath::Cos(U*Half*17.));
                const double Height=FMath::Sqrt(FMath::Max(0.,V0*(1.-V0)))*(1.211-.529*V0);
                return V((High?.563:.237)-U*.177+Length*(.5-V0),Span*U,
                    (High?2.919:1.126)+U*(High?.013:.141)+Length*(Face*(.109+Ridge)*Height+.031*(1.-V0)));};
            constexpr double Seams[]={0.,.679,.742,.819,.878,1.};
            for (double Face:{-1.,1.})
            {
                for (int I=0;I<5;I++)
                {
                    const FFinish Tone=I==1||I==3?Slate:I==2||I==4?Ink:Paint;
                    M.Surface(Tone,I==0?32:I==4?12:5,13,[&](double U,double V0){
                        return FoilPoint(Lerp(Seams[I],Seams[I+1],U),V0,Face);},
                        [&](double,double){return Z*Face;});
                }
            }
            M.Surface(Slate,1,11,[&](double U,double V0){return FoilPoint(1.,V0,2.*U-1.);},
                [&](double,double){return Y*Side;});
            const P Lamp=FoilPoint(.996,.366,0.);
            M.Sphere(Side<0.?Scarlet:Ice,Lamp,P(.091,.063,.053),10);
            const P Root=FoilPoint(.533,.963,0.),Tip=FoilPoint(.927,.963,0.);
            FMesh& Roll=D.Add(Side<0.?AileronL:AileronR,Root);
            Roll.Foil(Slate,-X*.193,O,Tip-Root,Tip-Root-X*.103,.046,Z);
            if (!High)
            {
                const P Base=FoilPoint(.311,.473,1.);
                FMesh& Panel=D.Add(SpeedBrake,Base);
                Panel.Foil(Ink,FoilPoint(.311,.821,1.)-Base+Z*.017,Z*.017,
                    FoilPoint(.559,.473,1.)-Base+Z*.017,FoilPoint(.559,.821,1.)-Base+Z*.017,.026);
            }
        }
        for (double X0:{-.234,.497})
        {
            const P Root=V(X0,2.669,1.243);
            const P Tip=V(X0+.346,2.991,2.906);
            M.Bar(Slate,Root,Tip,.071,.059);
            M.Rod(Ink,V(X0+.729,.521,1.734),V(X0+.346,1.014,2.903),.029);
            M.Rod(Alloy,V(X0+.716,.516,1.676),Tip,.009,5);
            M.Rod(Alloy,V(X0+.346,1.014,2.903),Root,.009,5);
        }
        M.Rod(Gun,V(-.241,2.683,1.241),V(.843,2.991,2.906),.017,6);
        M.Rod(Gun,V(.519,2.689,1.219),V(.112,2.991,2.906),.017,6);
        M.Rod(Slate,V(-.479,.271,1.016),V(-.511,3.354,1.042),.037,9);
        for (int K=0;K<8;K++)
        {
            const P Hub=V(-.491,.459+.357*K,1.023);
            M.Rod(Grey,Hub,Hub+P(.314,0,.184),.019,6);
            M.Rod(Amber,Hub,Hub-P(.067,0,.047),.034,8);
        }
        Flight::CropNozzle(M,Side,V(-.493,3.214,1.042));
        M.Rod(Gun,V(2.249,.353,.993),V(2.173,.334,.791),.097,9);
        M.Rod(Copper,V(2.173,.334,.791),V(1.742,.321,.689),.079,10);
        M.Rod(Shadow,V(1.741,.321,.689),V(1.727,.321,.687),.063,10);
        if (D.Kit)
        {
            M.Loft(Ink,{{-.377,1.015,.021,.024,Side*1.839},
                {-.178,1.007,.124,.126,Side*1.839},{.318,.998,.161,.136,Side*1.839},
                {.853,1.039,.041,.039,Side*1.839}},.709,16);
        }
    }
}

static void Panache(FDesign& D)
{
    FMesh& M=D.Add();
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:White;
    const FFinish Edge(33,47,102);
    M.Loft(Paint,{{-3.574,1.306,.046,.061},{-3.121,1.323,.133,.157},
        {-2.29,1.272,.257,.277},{-1.489,1.23,.371,.377},
        {-.811,1.179,.467,.463},{-.074,1.146,.533,.52},
        {1.273,1.117,.547,.543},{2.111,1.09,.509,.503},
        {2.797,1.111,.441,.416},{3.146,1.142,.387,.337},
        {3.291,1.139,.219,.206}},.856,26);
    M.Loft(Ink,{{2.687,1.086,.463,.434},{2.923,1.094,.441,.409},{3.194,1.132,.373,.336}},.873,20);
    M.Loft(Carbon,{{3.139,1.133,.396,.349},{3.267,1.137,.309,.267}},.791,18);
    M.Tube(Edge,P(3.218,0,1.137),P(3.617,0,1.138),.197,.027,22);
    Flight::Propeller(D,P(3.343,0,1.139),1.083,3);
    Flight::Canopy(D,P(.227,0,1.488),1.971,.521,.671,false);
    Flight::Tail(D,P(-2.94,0,1.324),1.307,1.681,.903);
    Flight::Wing(D,P(.078,0,.989),D.B,1.646,1.126,-.213,.174,Paint,.119,false);
    const P TailPin(-2.714,0,1.297),TailWheel(-2.603,0,.136);
    FMesh& Tail=Flight::GearLeg(D,2,TailPin,TailWheel,P(-1.673,0,1.171),.136,true);
    Tail.Bar(Gun,O,TailWheel-TailPin,.057,.073);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        constexpr FContour Profile[]={{-3.121,1.323,.133,.157},{-2.29,1.272,.257,.277},
            {-1.489,1.23,.371,.377},{-.811,1.179,.467,.463},{-.074,1.146,.533,.52},
            {1.273,1.117,.547,.543},{2.111,1.09,.509,.503},{2.687,1.098,.463,.434}};
        auto EdgePoint=[&](double U,double T){
            const int Index=FMath::Min(6,int(U*7.));
            auto Point=[&](const FContour& C){
                const double Curve=(.07+.217*Bell((C.Axial-.814)/1.5)+T);
                return V(C.Axial,C.RadiusY*Super(FMath::Cos(Curve),.856)+.014,
                    C.CenterZ+C.RadiusZ*Super(FMath::Sin(Curve),.856));};
            return FMath::Lerp(Point(Profile[Index]),Point(Profile[Index+1]),U*7.-Index);};
        M.Surface(Ink,14,4,[&](double U,double T){return EdgePoint(U,.211*T);},
            [&](double,double){return S*Y;});
        M.Surface(Edge,14,2,[&](double U,double T){return EdgePoint(U,-.11*T);},
            [&](double,double){return S*Y;});
        HistoricGrid::Number(M,V(-.987,.474,1.257),Y*S,Z,.213,31,Edge);
        M.Bar(Carbon,V(-.634,.291,1.536),V(-.139,.039,1.986),.031,.043);
        M.Bar(Edge,V(3.137,.173,1.131),V(3.133,.346,1.193),.117,.139);
        for (int K=0;K<5;K++)
        {
            const P Vent=V(1.771+K*.13,.514-.007*K,1.169);
            M.Bar(Shadow,Vent-Z*.111,Vent+X*.024+Z*.091,.059,.049);
            M.Rod(Grey,Vent+V(.017,-.217,-.206),Vent-X*.137+V(0,.031,-.419),.041);
        }
        auto Wing=[&](double U,double Chord,double Face)
        {
            const double Length=Lerp(1.646,1.126,U);
            const double Camber=FMath::Sqrt(FMath::Max(0.,Chord*(1.-Chord)))*(1.31-.761*Chord);
            return V(.078-.213*U+Length*(.5-Chord),D.B*U,.989+.174*U+Face*(.012+Length*.119*Camber));
        };
        for (double Face:{-1.,1.})
        {
            for (int K=0;K<4;K++)
                for (int J=0;J<6;J++)
                    M.Surface((K+J)%2?Edge:Ink,2,3,[&](double U,double T){
                        return Wing(.709+.071*(K+U),(J+T)/6.,Face);},[&](double,double){return Z*Face;});
            M.Surface(Ink,4,8,[&](double U,double T){
                return Wing(.19+.509*U,.063+(.224-.181*U)*T,Face);},[&](double,double){return Z*Face;});
        }
        // Smoke effect origin used by the event and free-flight rendering.
        const P Nozzle=V(-.68,3.81,1.16);
        M.Rod(Gun,Nozzle,Nozzle+X*.277,.053,10);
        M.Rod(Ink,Nozzle+X*.133,Nozzle+X*.417,.071,12);
        M.Ring(Grey,Nozzle,X,.051,.011,12,5);
        M.Foil(Edge,V(-.371,3.913,1.137),V(.414,3.913,1.174),
            V(.147,3.986,1.409),V(-.359,3.986,1.361),.039,Y);
        if (D.Kit) M.Tube(Edge,V(-.67,3.77,1.097),V(.584,3.77,1.126),.123,.079,16);
        const P Axle=V(.868,1.073,D.R);
        const P Pivot=V(.771,.149,1.034);
        const P Hub=Axle-Pivot;
        FMesh& Gear=Flight::GearLeg(D,S<0.?0:1,Pivot,Axle,V(-.313,.243,1.016),D.R,false);
        Gear.Bar(Edge,O,Hub,.123,.081);
        Gear.Bar(Alloy,V(.156,.399,1.001)-Pivot,Hub,.069,.059);
        Gear.Loft(Paint,{{Hub.X-.337,Hub.Z+.063,.067,.067,Hub.Y},
            {Hub.X-.071,Hub.Z+.093,.139,.166,Hub.Y},{Hub.X+.173,Hub.Z+.097,.119,.144,Hub.Y},
            {Hub.X+.276,Hub.Z+.091,.041,.064,Hub.Y}},.734,16);
        Gear.Rod(Ink,Hub+V(-.24,.123,.111),Hub+V(.164,.12,.089),.021);
    }
}

static void Swallowtail(FDesign& D)
{
    FMesh& M=D.Add();
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(160,249,254);
    M.Loft(Paint,{{-5.667,1.499,.216,.153},{-4.107,1.463,.566,.356},
        {-2.149,1.427,.827,.537},{-.547,1.446,1.144,.677},{1.297,1.507,.949,.727},
        {2.613,1.484,.743,.571},{3.917,1.44,.547,.493},
        {5.26,1.36,.314,.289},{6.31,1.277,.037,.046}},.639,24);
    M.Loft(Carbon,{{4.916,1.393,.393,.351},{5.381,1.351,.303,.273},
        {6.134,1.29,.088,.094},{6.374,1.272,.013,.021}},.779,20);
    M.Ring(Stripe,P(4.953,0,1.391),X,.366,.041,22,6);
    Flight::Canopy(D,P(2.652,0,1.82),3.241,.589,.733,false);
    Flight::Landing(D,1.317,-1.716,1.321,3.856,D.R);
    Flight::Wing(D,P(-.753,0,1.414),D.B,5.039,1.363,-2.387,.169,Paint,.078,false);
    M.Foil(Carbon,P(-3.626,0,1.701),P(.781,0,1.986),
        P(-1.861,0,2.157),P(-3.741,0,1.834),.201,Y);
    M.Rod(Shadow,P(4.139,0,1.716),P(4.666,0,1.531),.057,12);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        const double Offset=1.009*S;
        M.Loft(Paint,{{-5.723,1.372,.553,.503,Offset},{-4.713,1.367,.637,.594,Offset},
            {-3.126,1.359,.629,.564,Offset},{-1.143,1.371,.666,.534,Offset},
            {.718,1.294,.619,.453,.903*S},{1.49,1.139,.481,.337,.863*S}},.58,22);
        M.Loft(Charcoal,{{-6.171,1.376,.474,.457,Offset},{-5.741,1.373,.583,.534,Offset},
            {-5.379,1.366,.61,.547,Offset}},.741,20);
        const P Nozzle=V(-6.169,1.009,1.374);
        M.Tube(Gun,Nozzle+X*.373,Nozzle-X*.191,.562,.431,24);
        M.Rod(Shadow,Nozzle-X*.183,Nozzle-X*.229,.386,24);
        M.Ring(Orange,Nozzle-X*.229,X,.307,.044,24);
        M.Ring(RedHot,Nozzle-X*.221,X,.229,.026,20);
        M.Rod(Orange,Nozzle-X*.217,Nozzle-X*.244,.146,20);
        for (int K=0;K<12;K++)
        {
            const P Axis=FQuat(X,Tau*K/12.).RotateVector(Z);
            M.Bar(Grey,Nozzle+Axis*.451-X*.171,Nozzle+Axis*.579+X*.38,.091,.033);
        }
        FMesh& FlameJet=D.Add(Flame,Nozzle-X*.216);
        FlameJet.Tube(Ice,O,-X*.923,.369,.316,22);
        FlameJet.Tube(Plasma,-X*.921,-X*3.017,.321,.021,20);
        M.Loft(Gun,{{.981,1.137,.439,.396,.924*S},{1.367,1.123,.51,.391,.923*S},
            {1.877,1.069,.529,.347,.857*S}},.448,18);
        M.Press(Shadow,V(1.881,.873,1.067),P(.073,.949,.599),.047,.393);
        for (int K=0;K<4;K++) M.Bar(Grey,V(1.914,.611+K*.159,.803),V(1.917,.661+K*.159,1.338),.026,.033);
        M.Foil(Carbon,V(-3.916,1.236,1.457),V(2.303,.711,1.489),
            V(1.269,1.753,1.476),V(-3.041,3.696,1.569),.134);
        M.Foil(Stripe,V(-2.463,1.87,1.641),V(1.343,1.311,1.57),
            V(.864,1.676,1.549),V(-2.841,2.54,1.631),.051);
        M.Foil(Paint,V(1.351,.634,1.736),V(2.569,.609,1.763),
            V(1.71,2.277,1.546),V(1.217,2.311,1.543),.077);
        M.Foil(Stripe,V(2.288,.823,1.774),V(2.51,.694,1.789),
            V(1.739,2.294,1.57),V(1.599,2.284,1.577),.067);
        M.Bar(Stripe,V(4.936,.26,1.669),V(3.411,.583,1.839),.141,.077);
        M.Bar(Carbon,V(1.044,.574,1.916),V(2.184,.577,1.829),.093,.113);
        const P Fin=V(-5.186,1.203,1.719),Crown=V(-5.539,1.839,3.364);
        M.Foil(Paint,Fin-X*.601,Fin+X*1.826,Crown+X*.531,Crown-X*.563,.131,Y);
        M.Foil(Stripe,Crown+V(-.443,-.109,-.321),Crown+V(.733,-.109,-.321),
            Crown+X*.526,Crown-X*.563,.149,Y);
        M.Rod(Scarlet,Crown-X*.487,Crown+X*.009,.073,10);
        FMesh& FinRudder=D.Add(Rudder,Fin-X*.486);
        FinRudder.Foil(Carbon,-X*.404,O,Crown-Fin+X*.042,Crown-Fin-X*.214,.111,Y);
        const P Rear=V(-5.114,1.119,1.656),Tip=V(-5.49,3.409,1.829);
        M.Foil(Paint,Rear-X*.809,Rear+X*1.167,Tip+X*.317,Tip-X*.426,.107);
        FMesh& Flap=D.Add(Elevator,Rear-X*.681);
        Flap.Foil(Stripe,-X*.339,O,Tip-Rear+X*.304,Tip-Rear-X*.023,.073);
        M.Foil(Stripe,V(-3.316,4.216,1.611),V(-1.871,4.216,1.611),
            V(-2.507,4.91,1.617),V(-3.589,4.91,1.606),.057);
        M.Foil(Carbon,V(-3.741,4.873,1.57),V(-2.457,4.873,1.581),
            V(-3.19,5.011,2.079),V(-3.836,5.011,2.013),.044,Y);
        M.Rod(S>0.?Ice:Scarlet,V(-3.796,5.006,2.011),V(-3.167,5.018,2.079),.033);
        if (D.Kit)
        {
            M.Press(Gun,V(-1.937,3.387,1.373),P(1.689,.144,.357),.073);
            M.Loft(Stripe,{{-3.464,1.093,.106,.093,S*3.381},
                {-2.113,1.076,.223,.216,S*3.381},{-.414,1.093,.041,.061,S*3.381}},.869,18);
        }
    }
}

static void Gannet(FDesign& D)
{
    FMesh& M=D.Add();
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(32,92,118);
    D.Add(Outside).Loft(Paint,{{-4.023,1.943,.047,.094},{-3.391,1.893,.184,.217},
        {-2.077,1.759,.323,.373},{-.867,1.621,.633,.653},
        {.146,1.584,.729,.687},{1.053,1.567,.73,.709},{2.319,1.473,.631,.557}},.591,22);
    M.Loft(Paint,{{2.317,1.473,.631,.557},{3.191,1.43,.499,.434},
        {3.629,1.438,.251,.337}},.591,22);
    M.Loft(Ink,{{-3.869,1.82,.106,.067},{-1.984,1.551,.303,.171},
        {-.843,1.249,.641,.337},{.957,1.221,.717,.369},{2.514,1.17,.581,.231},{3.447,1.281,.46,.211}},.564);
    M.Loft(Charcoal,{{3.174,1.464,.511,.443},{3.348,1.441,.489,.43},{3.666,1.493,.326,.313}},.743);
    M.Rod(Black,P(3.61,0,1.491),P(3.816,0,1.489),.161,14);
    M.Tube(Ink,P(3.784,0,1.491),P(4.116,0,1.49),.231,.046,18);
    Flight::Propeller(D,P(3.808,0,1.493),1.267,4);
    Flight::Canopy(D,P(.857,0,1.947),2.926,.754,.793,true);
    Flight::Tail(D,P(-3.383,0,1.886),1.548,2.176,1.227,true);
    Flight::Wing(D,P(.483,0,2.683),D.B,2.029,1.19,-.376,.124,Paint,.136,false);
    FMesh& Floats=D.Add(FloatShoe);
    for (double S:{-1.,1.})
    {
        const double Row=1.413*S;
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        M.Bar(Ink,V(.293,.613,1.341),V(1.369,.583,2.684),.079,.127);
        M.Bar(Ink,V(-.553,.486,1.82),V(-.529,.483,2.667),.069,.131);
        M.Bar(White,V(-3.371,.151,1.906),V(-.877,.641,1.513),.073,.093);
        M.Bar(White,V(-.877,.641,1.513),V(.163,.741,1.433),.043,.091);
        M.Bar(White,V(.161,.743,1.433),V(1.043,.739,1.427),.046,.087);
        M.Bar(Carbon,V(.337,.419,1.081),V(.967,3.541,2.737),.084,.097);
        M.Bar(Grey,V(-.277,.513,1.107),V(-.143,3.431,2.71),.053,.076);
        M.Rod(Ice,V(3.317,.416,1.246),V(3.447,.397,1.247),.071,12);
        const P WingTip=V(.117,5.014,2.809);
        M.Bar(Ink,WingTip-X*.637+Z*.043,WingTip+X*.677+Z*.047,.281,.081);
        M.Bar(White,WingTip-X*.61+V(0,.204,.044),WingTip+X*.614+V(0,.204,.041),.073,.059);
        M.Foil(Paint,V(-.439,5.721,2.804),V(.679,5.721,2.801),
            V(.23,5.923,3.043),V(-.517,5.923,3.059),.073,Y);
        if (D.Kit)
            M.Rod(Black,V(-.476,4.669,2.64),V(.713,4.669,2.639),.126,16);
        Floats.Loft(Paint,{{-2.561,.161,.133,.074,Row},{-1.883,.097,.247,.19,Row},
            {-.231,.063,.334,.31,Row},{1.161,.047,.389,.321,Row},
            {2.413,.129,.293,.231,Row},{2.966,.316,.084,.063,Row}},.576,18);
        Floats.Loft(Ink,{{-2.546,.116,.119,.054,Row},{-1.944,.017,.256,.147,Row},
            {-.219,-.069,.337,.231,Row},{1.271,-.083,.381,.223,Row},
            {2.537,.109,.256,.167,Row},{2.97,.303,.061,.057,Row}},.579,18);
        Floats.Rod(Grey,V(-2.026,1.413,.217),V(2.056,1.413,.341),.039);
        Floats.Rod(Carbon,V(2.776,1.413,.341),V(2.931,1.413,.443),.032);
        for (double T:{-1.194,1.673})
        {
            const P Base=V(T,1.416,.196);
            M.Rod(Gun,Base+Z*.436,V(T,.337,1.387),.081,12);
            M.Rod(Grey,Base+Z*.461,V(T,.217,.691),.041,10);
            M.Rod(Grey,V(T,.217,.691),P(T,0,.693),.041,10);
            D.Add(FloatStrut,Base+Z*.471).Rod(Alloy,O,-Z*.47,.057,10);
            Floats.Rod(Gun,Base,P(T,0,.196),.049,10);
        }
        const P Hub=V(-1.799,1.806,D.R),Pivot=V(-1.273,1.309,.676);
        FMesh& Main=Flight::GearLeg(D,S<0.?0:1,Pivot,Hub,V(-1.981,1.391,.187),D.R,false);
        Main.Bar(Gun,O,Hub-Pivot,.084,.146);
        Main.Bar(Bright,V(-1.814,1.317,.71)-Pivot,Hub-Pivot,.051,.061);
        const P Nose=V(2.319,1.691,.171),Pin=V(2.163,1.411,.677);
        FMesh& Fork=Flight::GearLeg(D,S<0.?2:3,Pin,Nose,V(2.456,1.423,.153),.171,true);
        Fork.Rod(Grey,O,Nose-Pin,.061,10);
    }
}
}

void FDesign::AirShow()
{
    if (Is(TEXT("stuntmono"))) Exhibition::Panache(*this);
    else if (Is(TEXT("dustbiplane"))) Exhibition::Wisp(*this);
    else if (Is(TEXT("amphfloat"))) Exhibition::Gannet(*this);
    else Exhibition::Swallowtail(*this);
}
}
