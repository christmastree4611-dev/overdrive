#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Festival {
static void Portage(FDesign& D)
{
    FMesh& M=D.Add();
    const auto Paint=D.Paint,Bags=D.Livery?D.Accent:FFinish(26,62,78);
    const P Front=D.Hub(0),Rear=D.Hub(2),Headstock(.411,0,.944);
    const P Seat(-.077,0,.929),Head(.114,0,1.469),Grip(.411,.341,1.149);
    D.SeatPivot=Seat+Z*.076;
    D.PedalCenter=P(.063,0,.286);
    const P Crank=D.PedalCenter,Joint=Headstock-Z*.169;
    FMesh& Lift=D.Add(LinkFL,Joint),&Swing=D.Add(LinkRL,Crank);
    FMesh& Bars=D.Handlebar(Headstock);
    M.Sphere(Leather,Seat,P(.141,.104,.047),12);
    M.Rod(Alloy,Crank,Seat,.026,10);
    M.Rod(Paint,Crank,Seat-Z*.179,.037,10);
    M.Rod(Paint,Crank,Joint,.031,10);
    M.Rod(Bags,FMath::Lerp(Crank,Seat,.284),Joint,.039,10);
    M.Bar(White,Joint-X*.144-Z*.174,Joint-X*.109-Z*.127,.091,.109);
    M.Rod(Gun,Headstock,Joint,.027,10);
    Bars.Rod(Alloy,Headstock,P(.411,0,1.137),.021,10);
    Lift.Rod(Grey,Front,Joint,.024,10);
    Swing.Rod(Grey,Rear-Y*.061,Rear+Y*.061,.086,14);
    M.Rod(Carbon,Seat-X*.029-Z*.179,P(-1.036,0,.737),.031);
    M.Press(Bags,P(-.737,0,.828),P(.739,.536,.313),.043,.437);
    M.Press(Paint,P(-.744,0,.969),P(.754,.557,.094),.037);
    M.Bar(Scarlet,P(-1.129,-.213,.874),P(-1.129,.213,.874),.033,.037);
    D.Add(BrakeLamp).Bar(RedHot,P(-1.148,-.216,.874),P(-1.148,.216,.874),.011,.046);
    M.Rod(Grey,P(.417,0,.883),P(.587,0,.859),.041);
    M.Rod(Ice,P(.571,0,.871),P(.612,0,.871),.044,12);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Palm=Grip*P(1,S,1);
        Bars.Rod(Black,P(.411,0,1.136),Palm,.017);
        Bars.Rod(Bags,Palm+Y*.024*S,Palm-Y*.11*S,.027);
        Bars.Rod(Alloy,Palm+V(.057,.016,.014),Palm-Y*.146*S,.011);
        Lift.Rod(Paint,Front+Y*S*.061,Joint+Y*S*.061,.023,10);
        Lift.Bar(Gun,Joint,Joint+Y*S*.059,.039,.049);
        Swing.Rod(Paint,Rear+Y*S*.084,Crank+Y*S*.076,.023);
        M.Bar(Grey,V(-.783,.119,.354),V(-1.033,.227,.689),.047,.049);
        M.Bar(Gun,V(-.803,.097,.373),V(-.389,.197,.681),.047,.041);
        M.Bar(Gun,V(-1.044,.189,.641),V(-.27,.191,.641),.069,.076);
        M.Press(Paint,V(-.734,.241,.566),P(.441,.157,.293),.057);
        M.Press(Bags,V(-.741,.251,.609),P(.391,.159,.106),.031);
        M.Bar(White,V(-.891,.326,.479),V(-.594,.326,.479),.026,.036);
        for (double U:{-.967,-.513})
        {
            M.Bar(Black,V(U,.235,.654),V(U,.259,1.033),.017,.039);
            M.Bar(Black,V(U,0,1.033),V(U,.259,1.033),.043,.016);
        }
        Swing.Rod(Carbon,Crank+P(0,.081,S*.081),Rear+P(0,.079,S*.049),.007,6);
    }
    M.Ring(Grey,Crank+Y*.081,Y,.086,.011,18);
    if (D.Kit) M.Press(Bags,P(.611,0,.994),P(.349,.381,.243),.041);
    D.PedalRig();
    D.BikeRider(Paint,D.SeatPivot,Head,Grip,Crank,.944,false);
    D.Eye=Head+P(.113,0,.03);
    D.SmallConsole(Grip);
}

static void Granite(FDesign& D)
{
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(255,194,61);
    FMesh& M=D.Add(),&Stop=D.Add(BrakeLamp);
    const P Hip(-.227,0,.961),Head(.011,0,1.481),Grip(.439,.459,1.143),Foot(-.093,.421,.344);
    const P Pin(.443,0,.966);
    FMesh& Bars=D.Handlebar(Pin);
    M.Press(Carbon,P(0,0,.429),P(1.431,.744,.499),.121,.413);
    M.Press(Paint,P(-.121,0,.689),P(1.651,.619,.491),.167,.556);
    M.Loft(Leather,{{-.781,.846,.274,.067},{-.486,.881,.239,.076},
        {-.114,.819,.197,.071},{.261,.874,.231,.066}},.617);
    for (double X0:{-.787,.773})
    {
        M.Press(Gun,P(X0,0,.459),P(.459,.839,.217),.067);
        M.Press(Paint,P(X0,0,.817),P(.757,1.266,.227),.061,.374);
        M.Bar(Carbon,P(X0-.263,0,.884),P(X0+.266,0,.881),.747,.169);
        M.Press(Band,P(X0,0,.967),P(.544,.341,.064),.039);
    }
    M.Press(Carbon,P(1.089,0,.81),P(.171,.939,.252),.069);
    M.Bar(Ice,P(1.183,-.436,.839),P(1.183,.436,.839),.026,.064);
    M.Press(Black,P(1.057,0,.621),P(.149,.73,.276),.061);
    M.Bar(Scarlet,P(-1.169,-.434,.854),P(-1.169,.434,.854),.019,.051);
    Stop.Bar(RedHot,P(-1.181,-.439,.854),P(-1.181,.439,.854),.016,.057);
    for (int I=0;I<4;I++)
    {
        const double S=I%2?1.:-1.,Q=I<2?1.:-1.;
        const P Hub=D.Hub(I),Anchor(.593*Q,.193*S,.696);
        FMesh& Link=D.Add(static_cast<EChannel>(LinkFL+I),Anchor);
        Link.Rod(Grey,Anchor,Hub,.043,10);
        Link.Rod(Band,Anchor,FMath::Lerp(Anchor,Hub,.619),.061,12);
        Link.Bar(Gun,P(.437*Q,.202*S,.313),Hub,.059,.053);
        Link.Bar(Gun,P(.914*Q,.201*S,.299),Hub,.067,.054);
        M.Block(Carbon,P(Q*.706,.643*S,.807),P(.913,.224,.081));
        M.Bar(Band,P(Q*.467,.754*S,.831),P(Q*.931,.76*S,.831),.037,.037);
        M.Bar(Paint,P(Q*.41,.681*S,.779),P(Q*.21,.513*S,.341),.096,.084);
    }
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Press(Grey,V(.071,.329,.489),P(.579,.163,.386),.044);
        for (int J=0;J<6;J++)
            M.Bar(Black,V(-.131+.071*J,.413,.373),V(-.139+.071*J,.413,.613),.031,.041);
        M.Block(Charcoal,V(-.083,.499,.291),P(.487,.311,.057));
        M.Bar(Band,V(-.329,.639,.309),V(.151,.639,.309),.047,.061);
        M.Rod(Bright,V(.944,.421,.749),V(1.107,.331,.387),.034);
        M.Rod(Bright,V(1.107,.331,.387),P(1.107,0,.387),.034);
        M.Bar(Orange,V(.741,.639,.936),V(1.034,.639,.936),.056,.031);
        M.Rod(Gun,V(-1.077,.493,.883),V(-1.077,.493,1.024),.024);
        M.Rod(Gun,V(-1.077,.493,1.024),V(-.524,.493,1.024),.024);
        M.Rod(Gun,V(-.524,.493,1.024),V(-.524,.493,.889),.024);
        M.Rod(Gun,V(-1.077,0,1.024),V(-1.077,.493,1.024),.024);
        const P Palm=Grip*P(1,S,1);
        Bars.Rod(Grey,Pin,Palm,.027);
        Bars.Rod(Charcoal,Palm+Y*S*.029,Palm-Y*S*.116,.033);
        Bars.Bar(Band,Palm+V(.074,-.117,.017),Palm+V(.074,.077,.017),.063,.087);
        if (D.Kit) M.Press(Leather,V(-.796,.336,1.141),P(.441,.279,.347),.069,.382);
    }
    D.BikeRider(Paint,Hip,Head,Grip,Foot);
    D.Eye=Head+P(.116,0,.031);
    D.SmallConsole(Grip);
}

static void Matchlock(FDesign& D)
{
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(192,48,56);
    FMesh& M=D.Add(),&Window=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const P Hip(-.27,0,.693),Head(.289,0,.981),Grip(.663,.301,.764),Foot(-.619,.201,.327);
    const P Front=D.Hub(0),Rear=D.Hub(2),Pin(.727,0,.819),Pivot(-.194,0,.36);
    FMesh& Bars=D.Handlebar(Pin),&Lift=D.Add(LinkFL,Pin),&RearArm=D.Add(LinkRL,Pivot);
    M.Loft(Carbon,{{-.879,.347,.167,.046},{-.611,.269,.204,.136},
        {.173,.253,.29,.147},{.687,.317,.206,.224},{.809,.446,.097,.063}},.443);
    M.Loft(Paint,{{-1.622,.791,.119,.037},{-1.176,.746,.214,.064},
        {-.711,.661,.201,.093},{-.396,.573,.134,.091},{.197,.441,.221,.273},
        {.669,.539,.287,.287},{.846,.679,.274,.194},
        {1.289,.753,.183,.111},{1.641,.753,.031,.027}},.827);
    M.Loft(Leather,{{-.723,.72,.174,.063},{-.456,.656,.164,.071},
        {.019,.604,.154,.066}},.711);
    M.Rod(Grey,P(.131,-.281,.413),P(.131,.281,.413),.186,18);
    Window.Loft(Glass,{{.546,.936,.15,.051},{.756,.904,.233,.117},
        {1.011,.85,.211,.127},{1.441,.753,.114,.049}},.774);
    D.Laminate=true;
    M.Bar(Ice,P(1.53,-.093,.761),P(1.53,.093,.761),.031,.046);
    M.Bar(Band,P(1.067,-.153,.814),P(1.416,-.057,.801),.039,.036);
    M.Bar(Band,P(1.067,.153,.814),P(1.416,.057,.801),.039,.036);
    M.Press(Carbon,P(-1.616,0,.717),P(.194,.227,.097),.027);
    M.Bar(Band,P(-1.594,-.137,.779),P(-1.594,.137,.779),.056,.059);
    M.Bar(Scarlet,P(-1.629,-.147,.839),P(-1.629,.137,.839),.041,.026);
    Stop.Bar(RedHot,P(-1.656,-.147,.841),P(-1.656,.137,.841),.029,.029);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Palm=Grip*P(1,S,1),Stub=Front+Y*S*.101,Axle=Rear+Y*S*.181;
        Lift.Rod(Alloy,Stub,Pin+Y*S*.101,.027);
        Lift.Rod(Gold,FMath::Lerp(Stub,Pin,.467)+Y*S*.047,Pin+Y*S*.101,.039);
        RearArm.Bar(Alloy,Axle,Pivot+Y*S*.181,.089,.074);
        RearArm.Bar(Grey,Axle,Pivot+V(.091,.167,.116),.059,.053);
        RearArm.Bar(Carbon,Axle,V(-1.769,.131,.103),.039,.051);
        RearArm.Bar(Carbon,Axle+Z*.089,V(-1.769,.131,.103),.036,.044);
        RearArm.Rod(Rubber,V(-1.769,.081,.103),V(-1.769,.171,.103),.067,12);
        M.Rod(Bright,V(-.443,.184,.641),V(-.31,.204,.349),.029);
        M.Bar(Grey,V(-.177,.153,.264),V(-.664,.241,.274),.081,.073);
        M.Foil(Band,V(-.211,.237,.216),V(.241,.301,.167),V(.946,.213,.749),V(.337,.267,.557),.047,Y);
        M.Bar(Carbon,V(.266,.313,.229),V(.741,.291,.686),.049,.071);
        M.Bar(White,V(.154,.323,.346),V(.529,.331,.537),.029,.039);
        for (int J=0;J<4;J++)
        {
            const P End=V(-.057+.107*J,.381,.247+.041*J);
            M.Rod(Grey,End+V(.074,-.107,.074),End,.036,10);
            M.Rod(Black,End,End-X*.023,.029,8);
        }
        M.Foil(Band,V(-1.516,.129,.766),V(-.967,.133,.817),
            V(-1.263,.193,1.084),V(-1.479,.18,1.107),.029,Y);
        Bars.Rod(Gun,Pin,Palm,.023);
        Bars.Rod(Rubber,Palm-Y*S*.089,Palm+Y*S*.067,.029);
        if (D.Kit) M.Foil(Carbon,V(.51,.226,.553),V(.897,.187,.681),
            V(.711,.396,.633),V(.465,.379,.511),.033);
    }
    D.DragCanopy();
    D.BikeRider(Paint,Hip,Head,Grip,Foot,.943);
    D.Eye=Head+P(.129,0,.031);
    D.SmallConsole(Grip);
}
}

void FDesign::FestivalCycle()
{
    if (Is(TEXT("longcycle"))) Festival::Portage(*this);
    else if (Is(TEXT("equad"))) Festival::Granite(*this);
    else Festival::Matchlock(*this);
}
}
