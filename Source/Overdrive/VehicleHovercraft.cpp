#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Cushion {
static void Skirt(FDesign& D,FMesh& M,bool Heavy)
{
    const double A=D.A,B=D.B;
    const double E=Heavy?.342:.638;
    const double Floor=Heavy?-.947:-.637;
    const int Segments=Heavy?68:32;
    auto Outline=[&](double T)
    {
        const double Angle=T*Tau;
        const double Fore=Super(FMath::Cos(Angle),E);
        const double Side=Super(FMath::Sin(Angle),E);
        return P(A*Fore,B*Side*(1.-(Heavy?.027:.167)*Ease(Fore)),0.);
    };
    auto Skin=[&](double U,double V)
    {
        const P Top=Outline(U);
        const double Throb=FMath::Sin(V*Half);
        const double Panel=FMath::Cos(U*Tau*Segments);
        const double Inset=1.-(1.-Throb)*.051-.013*Panel*Throb-.004;
        return Top*Inset+P(0,0,Lerp(Floor,.071,V)+.024*Panel*(1.-V));};
    M.Surface(Rubber,Segments*4,6,Skin,[&](double U,double V){
        return Outline(U)+Z*(V-.5)*B;});
    M.Surface(Charcoal,Segments*3,1,[&](double U,double V){return Skin(U,0.)*(.001+.999*V)+Z*Floor*(1.-V);},
        [](double,double){return -Z;});
    M.Surface(Carbon,Segments*3,2,[&](double U,double V){return Skin(U,.811+.179*V)*P(1.011,1.011,1.);},
        [&](double U,double){return Outline(U);});
    M.Surface(Heavy?Grey:D.Paint,Segments*4,2,[&](double U,double V){
        return Skin(U,.647+.063*V)*P(1.008,1.008,1.);
    },[&](double U,double){return Outline(U);});
    for (int I=0;I<Segments;I++)
    {
        const P Bottom=Skin(I/double(Segments),.07);
        const P Center=Skin(I/double(Segments),.501);
        const P Top=Skin(I/double(Segments),.884);
        M.Bar(Black,Bottom,Center,.029,.017);
        M.Bar(Black,Center,Top,.029,.017);
    }
}
static void Fan(FDesign& D,FMesh& M,P Center,double Radius,bool Counter)
{
    const auto Shade=D.Livery?D.Accent:Amber;
    M.Ring(D.Paint,Center,X,Radius,Radius*.111,36,9);
    for (double Side:{-1.,1.})
    {
        const P Edge=Center+X*(Side*Radius*.109);
        M.Ring(Gun,Edge,X,Radius*.973,Radius*.033,32,6);
        M.Ring(Shade,Edge,X,Radius*1.036,Radius*.021,32,6);
    }
    M.Tube(Charcoal,Center-X*.117*Radius,Center+X*.117*Radius,Radius*.956,Radius*.956,36,false);
    M.Tube(D.Paint,Center-X*.097*Radius,Center+X*.097*Radius,Radius*1.063,Radius*1.063,36,false);
    const int Count=Counter?6:7;
    for (int I=0;I<Count;I++)
    {
        const double Angle=I*Tau/Count;
        const P End=P(.143,FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
        M.Rod(Gun,Center+X*.139*Radius,Center+End,Radius*.018,7);
    }
    FMesh& Rotor=D.Add(Counter?AirFanOther:AirFan,Center);
    Rotor.Rod(Gun,-X*.189*Radius,X*.142*Radius,.167*Radius,20);
    Rotor.Rod(Shade,-X*.221*Radius,-X*.186*Radius,.121*Radius,20);
    const int Blades=Radius>.8?7:5;
    for (int K=0;K<Blades;K++)
    {
        const double Angle=K*Tau/Blades;
        const P Span=P(0,FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
        const P Side=(X^Span)*(Counter?-1.:1.);
        const P A=Span*.13+Side*.072-X*.042*Radius;
        const P B=Span*.116-Side*.061+X*.039*Radius;
        const P C=Span*.892+Side*.056+X*.051*Radius;
        const P E=Span*.916+Side*.217-X*.029*Radius;
        Rotor.Foil(Carbon,A,B,C,E,Radius*.033,X);
        Rotor.Foil(Shade,FMath::Lerp(A,E,.854),FMath::Lerp(B,C,.854),C,E,Radius*.039,X);
    }
    for (int K=-1;K<=1;K++)
    {
        const double Height=Radius*(K?.723:.919);
        P Hinge=Center+P(-.261,.487*K,0)*Radius;
        FMesh& Vane=D.Add(Rudder,Hinge);
        Vane.Foil(K?D.Paint:Shade,P(-.177*Radius,0,-Height*.896),P(.038*Radius,0,-Height),
            P(.038*Radius,0,Height),P(-.214*Radius,0,Height*.911),.041*Radius,Y);
        Vane.Bar(White,P(-.179*Radius,0,.274*Height),P(.027*Radius,0,.183*Height),.054*Radius,.081*Radius);
        Vane.Rod(Grey,-Z*Height,Z*Height,.029*Radius);
        for (double S:{-1.,1.}) M.Rod(Grey,Hinge+Z*Height*S,Hinge+P(.227*Radius,0,S*Height),.023*Radius);
    }
}
static void Slalom(FDesign& D,FMesh& M)
{
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(247,248,212);
    const P Hip(-.211,0,.239),Head(-.154,0,.884),Grip(.237,.147,.511);
    M.Loft(Paint,{{-1.837,.069,.293,.049},{-1.594,.091,.69,.137},
        {-.891,.164,.943,.211},{.317,.104,.987,.179},{1.159,.086,.729,.127},
        {1.677,.103,.397,.127},{1.837,.177,.107,.059}},.459,22);
    M.Loft(Carbon,{{-1.521,.237,.179,.147},{-.989,.301,.404,.172},
        {-.586,.384,.416,.217},{.421,.229,.412,.129},{.717,.223,.187,.097}},.536);
    M.Loft(Paint,{{.183,.374,.326,.146},{.37,.366,.406,.199},
        {.933,.307,.386,.169},{1.413,.28,.229,.121},
        {1.761,.233,.151,.107}},.579);
    D.Add(Outside).Loft(Glass,{{.097,.509,.323,.117},{.321,.538,.339,.174},
        {.586,.479,.304,.111},{.827,.449,.217,.063}},.611);
    M.Press(Leather,P(-.291,0,.312),P(.194,.438,.429),.059,.514);
    M.Press(Gun,P(-1.211,0,.41),P(.679,.601,.366),.097,.611);
    Fan(D,M,P(-1.074,0,.936),.637,false);
    M.Press(Charcoal,P(-1.578,0,.407),P(.18,.536,.237),.047);
    for (int I=-2;I<=2;I++)
        M.Bar(Black,P(-1.671,-.217,.417+I*.037),P(-1.671,.217,.417+I*.037),.021,.019);
    M.Ring(Rubber,P(Grip.X,0,Grip.Z),X,Grip.Y,.017,20);
    M.Rod(Grey,P(.211,0,.509),P(.419,0,.337),.024);
    M.Press(Shadow,P(1.477,0,.261),P(.713,.101,.093),.029);
    M.Rod(Ice,P(1.839,0,.216),P(1.868,0,.216),.047,16);
    for (double S:{-1.,1.})
    {
        M.Loft(Paint,{{-1.437,.221,.101,.107,.667*S},{-.983,.283,.186,.219,.782*S},
            {-.739,.304,.193,.283,.766*S},{-.457,.241,.179,.156,.718*S},
            {.367,.206,.233,.124,.699*S},{1.074,.149,.117,.097,.573*S}},.64);
        M.Bar(Stripe,P(-.622,.837*S,.379),P(.87,.652*S,.229),.127,.046);
        M.Bar(Carbon,P(-.643,.451*S,.419),P(.653,.437*S,.294),.049,.079);
        M.Bar(Gun,P(-1.336,.671*S,.264),P(-1.091,.511*S,1.273),.054,.049);
        M.Bar(Stripe,P(-1.631,.59*S,.289),P(-1.131,.616*S,1.119),.104,.077);
        M.Press(Black,P(-1.516,.561*S,.177),P(.166,.231,.124),.033);
        M.Press(Scarlet,P(-1.607,.561*S,.197),P(.041,.181,.057),.017);
        M.Bar(Carbon,P(1.591,.317*S,.237),P(1.267,.641*S,.196),.083,.064);
        M.Bar(Ice,P(1.622,.339*S,.243),P(1.292,.673*S,.193),.027,.029);
        if (D.Kit)
        {
            M.Foil(Stripe,P(-1.893,.516*S,.281),P(-1.394,.526*S,.197),
                P(-1.411,.893*S,.211),P(-1.767,.891*S,.319),.033);
            M.Foil(Paint,P(-1.816,.676*S,.261),P(-1.349,.676*S,.253),
                P(-1.636,.689*S,.657),P(-1.823,.689*S,.687),.029,Y);
        }
        HistoricGrid::Number(M,P(-.859,.966*S,.296),Y*S,Z,.141,61,Carbon);
    }
    Rider(D.Add(Occupant),Stripe,Hip,Head,Grip,P(.241,.148,.219),.899);
    D.Eye=Head+P(.124,0,.037);
    D.SmallConsole(Grip);
}

static void Seahorse(FDesign& D,FMesh& M)
{
    const auto Paint=D.Paint,Signal=D.Livery?D.Accent:FFinish(255,181,28);
    const FFinish Deck(57,63,67),Hull(95,112,103);
    M.Loft(Paint,{{-5.532,.016,1.453,.127},{-5.189,.045,2.134,.196},
        {-4.277,.041,2.491,.236},{3.996,.042,2.463,.217},
        {5.291,.097,1.947,.231},{5.563,.139,1.266,.107}},.347,24);
    M.Press(Deck,P(.028,0,.254),P(9.757,4.491,.107),.041);
    M.Press(Paint,P(-3.512,0,.641),P(2.037,4.354,.798),.113);
    M.Press(Gun,P(-4.114,0,1.117),P(.842,3.603,.461),.079);
    M.Press(Grey,P(-3.057,0,.969),P(.829,4.356,.163),.041);
    for (int K=-5;K<=5;K++)
    {
        M.Press(Carbon,P(-3.211,.321*K,1.077),P(.639,.217,.079),.023);
        M.Bar(Gun,P(-2.491,.292*K,.331),P(4.579,.292*K,.337),.046,.048);
    }
    M.Press(Grey,P(5.009,0,.373),P(.973,2.736,.236),.017);
    M.Block(Hull,P(5.214,0,.606),P(.253,2.657,.667),FRotator(-23,0,0));
    for (int K=-4;K<=4;K++)
    {
        const P Base(5.049,K*.276,.346);
        M.Bar(Deck,Base,Base+P(.261,0,.641),.061,.304);
        M.Bar(Signal,Base+P(.404,0,.479),Base+P(.387,.166,.601),.026,.098);
    }
    for (double S:{-1.,1.})
    {
        M.Press(Paint,P(.376,S*1.951,.831),P(7.237,.779,1.069),.126,.381);
        M.Bar(White,P(-3.281,S*2.357,.686),P(3.934,S*2.364,.686),.041,.129);
        M.Bar(Signal,P(-3.281,S*2.361,.509),P(3.934,S*2.369,.509),.047,.081);
        M.Press(Hull,P(4.297,S*1.847,.639),P(.951,.741,.719),.067);
        M.Press(Gun,P(4.779,S*1.827,.724),P(.153,.631,.427),.043);
        M.Press(Ice,P(4.866,S*1.827,.823),P(.049,.416,.169),.016);
        M.Press(Orange,P(4.866,S*1.991,.657),P(.051,.137,.081),.021);
        M.Bar(Carbon,P(4.569,S*1.731,1.016),P(5.273,S*1.317,.877),.073,.061);
        M.Bar(Signal,P(4.391,S*1.927,1.037),P(2.487,S*2.053,1.397),.061,.071);
        M.Rod(Gun,P(-2.093,S*2.221,1.569),P(3.29,S*2.221,1.569),.031);
        for (int K=0;K<6;K++)
        {
            const P Handle(-2.098+K*1.078,S*2.221,1.272);
            M.Rod(Gun,Handle,Handle+Z*.309,.033,8);
            if (K!=5)
            {
                M.Press(Black,Handle-Z*.207,P(.768,.324,.057),.029);
                M.Bar(Deck,Handle+P(.382,S*.114,-.147),Handle+P(.782,S*.114,-.147),.073,.087);
            }
            M.Bar(Deck,Handle+P(-.13,S*.144,-.921),Handle+P(-.13,S*.144,-.153),.091,.073);
            for (int J=0;J<6;J++)
            {
                const P Louver=Handle+P(.094+.086*J,S*.143,-.484);
                M.Bar(Carbon,Louver,Louver+P(.069,0,.353),.049,.041);
            }
        }
        const P Propeller(-4.361,S*1.241,1.692);
        M.Bar(Gun,Propeller,P(-3.612,S*1.247,.217),.291,.174);
        M.Bar(Paint,Propeller,P(-4.187,S*2.217,.179),.113,.149);
        Fan(D,M,Propeller,1.063,S>0.);
        M.Press(Black,P(-4.939,1.721*S,.349),P(.573,.539,.249),.041);
        M.Bar(Scarlet,P(-5.236,1.546*S,.366),P(-5.236,1.909*S,.366),.073,.107);
        M.Rod(Gun,P(-2.867,1.987*S,.919),P(-2.867,1.987*S,1.854),.127,14);
        M.Tube(Grey,P(-2.867,1.987*S,1.799),P(-3.091,1.987*S,2.064),.129,.173,14);
        M.Rod(Shadow,P(-3.081,1.987*S,2.051),P(-3.121,1.987*S,2.083),.139,14);
        if (D.Kit)
        {
            M.Press(Gun,P(.767,S*.859,.631),P(1.514,1.113,.61),.061);
            M.Press(Paint,P(.767,S*.859,.937),P(1.527,1.131,.106),.029);
            for (int K=0;K<3;K++)
            {
                const double At=.223+K*.496;
                M.Press(Signal,P(At,S*.866,.961),P(.063,1.146,.109),.011);
            }
        }
    }
    // Bridge on the port sponson keeps the full middle deck unobstructed.
    const P Bridge(-1.342,-1.706,1.569);
    M.Press(Paint,Bridge,P(1.918,1.305,.616),.061);
    M.Press(Gun,Bridge+Z*.316,P(1.996,1.341,.077),.021);
    FMesh& Glasswork=D.Add(Outside);
    Glasswork.Press(Glass,Bridge+Z*.823,P(1.924,1.314,.941),.113,.379);
    M.Press(Paint,Bridge+Z*1.316,P(2.056,1.439,.171),.046);
    for (double S:{-1.,1.})
    {
        M.Bar(Gun,Bridge+P(-.911,S*.612,.266),Bridge+P(-.876,S*.612,1.297),.064,.093);
        M.Bar(Gun,Bridge+P(.903,S*.603,.278),Bridge+P(.834,S*.593,1.273),.067,.093);
        M.Bar(Paint,Bridge+P(.11,S*.67,.287),Bridge+P(.094,S*.67,1.257),.073,.117);
        M.Rod(Grey,Bridge+P(-.743,S*.518,1.344),Bridge+P(-.891,S*.557,1.886),.021,8);
        M.Press(S<0.?Scarlet:Ice,Bridge+P(.701,S*.529,1.419),P(.159,.127,.077),.017);
    }
    const P Mast=Bridge+P(-.347,0,1.619);
    M.Rod(Black,Mast-Z*.247,Mast,.074,12);
    D.Add(Radar,Mast).Press(White,O,P(.243,1.307,.157),.046,.487);
    M.Rod(Grey,P(1.744,1.627,1.211),P(1.744,1.627,1.719),.047);
    M.Press(Black,P(1.744,1.627,1.776),P(.343,.294,.273),.051);
    M.Rod(Ice,P(1.899,1.627,1.781),P(1.964,1.627,1.781),.106,16);
    // Keep the controls and occupant together on the port-side sponson.
    const int First=D.Parts.Num();
    D.Cabin(.621,Bridge.Z+.341,Bridge.Z+.896,Bridge.X+.117,Bridge.X+.862,true);
    D.GlazedCabin(.618,Bridge.Z+.341,Bridge.X-.794,true);
    D.Eye.Y+=Bridge.Y;
    D.DisplayCenter.Y+=Bridge.Y;
    for (int K=First;K<D.Parts.Num();K++) D.Parts[K]->Origin.Y+=Bridge.Y;
    D.WindshieldTrim(Glasswork,[&](double U,double V){
        return Bridge+P(.973,.579*(2.*V-1.),.363+.882*U);
    });
}
}
void FDesign::Hovercraft()
{
    const bool Heavy=Is(TEXT("bigcushion"));
    FMesh& M=Add();
    Cushion::Skirt(*this,M,Heavy);
    if (Heavy) Cushion::Seahorse(*this,M);
    else Cushion::Slalom(*this,M);
}
}
