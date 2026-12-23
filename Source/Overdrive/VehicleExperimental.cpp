#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Radical {
static void Orrery(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(255,119,91);
    const P Axis(0,0,D.R);
    const P Hip(-.181,0,.649),Helmet(.181,0,1.214),Grip(.432,.226,.906),Boot(.211,.137,.467);
    // One powered annulus with two tread shoulders. The line of sight sits
    // inside the clear central slot, above the battery and lower drive rollers.
    FMesh& Wheel=D.Add(RimRL,Axis),&Bar=D.Handlebar(P(.483,0,.878));
    M.Loft(Carbon,{{-.697,.901,.187,.077},{-.587,.71,.284,.117},
        {-.311,.484,.346,.143},{.019,.437,.354,.117},
        {.286,.476,.336,.117},{.531,.663,.299,.146},{.716,.833,.197,.099}},.563);
    M.Loft(Paint,{{-.749,1.112,.109,.051},{-.67,.963,.207,.227},
        {-.513,.844,.241,.29},{-.327,.639,.236,.151}},.537);
    M.Loft(Paint,{{.279,.51,.227,.063},{.501,.678,.236,.141},
        {.601,.837,.246,.099},{.739,.854,.184,.053}},.507);
    M.Bar(Leather,P(-.231,0,.604),P(-.339,0,1.093),.434,.117);
    M.Press(Leather,P(-.174,0,.556),P(.41,.396,.143),.046,.504);
    M.Press(Black,P(-.694,0,1.031),P(.161,.429,.217),.039,.677);
    M.Bar(Scarlet,P(-.781,-.177,1.051),P(-.781,.177,1.051),.024,.049);
    Stops.Bar(RedHot,P(-.794,-.161,1.049),P(-.794,.161,1.049),.017,.047);
    M.Bar(Black,P(.667,-.243,.837),P(.667,.243,.837),.171,.133);
    M.Bar(Ice,P(.756,-.166,.859),P(.756,.166,.859),.019,.039);
    M.Rod(Grey,P(-.599,0,.916),P(-.613,0,1.619),.047,12);
    M.Rod(Carbon,P(-.603,-.371,1.594),P(-.603,.371,1.594),.047,10);
    M.Rod(Paint,P(-.227,-.343,1.817),P(-.227,.343,1.817),.051,12);
    for (double S:{-1.,1.})
    {
        const P Mid=Y*S*.328;
        Wheel.Ring(Rubber,Mid,Y,.976,.076,66,12);
        Wheel.Ring(Charcoal,Mid,Y,.926,.069,62,10);
        Wheel.Ring(Gun,Mid+Y*S*.041,Y,.914,.039,62,8);
        Wheel.Ring(Paint,Mid+Y*S*.067,Y,.926,.023,62,6);
        Wheel.Ring(Alloy,Mid-Y*S*.051,Y,.907,.024,64,5);
        Wheel.Ring(Carbon,Mid,Y,.871,.031,62,6);
        auto Outer=[&](double T,double Radius,double Offset){
            return P(Radius*FMath::Cos(T),(.328+Offset)*S,Radius*FMath::Sin(T));};
        for (int K=0;K<36;K++)
        {
            const double T=K*Tau/36.;
            Wheel.Bar(Grey,Outer(T,.875,.037),Outer(T+.044,.916,.057),.027,.031);
            if (K%3==0)
            {
                Wheel.Bar(Stripe,Outer(T,.957,.079),Outer(T+.059,.957,.079),.019,.023);
                Wheel.Bar(White,Outer(T+.069,.957,.079),Outer(T+.093,.957,.079),.014,.021);
            }
        }
        auto Hoop=[&](double T,double R0){return Axis+Outer(T,R0,.011);};
        M.Ring(Grey,Axis+Mid,Y,.79,.033,54,8);
        M.Ring(Paint,Axis+Mid+Y*.044*S,Y,.766,.023,54,6);
        for (int K=0;K<6;K++)
        {
            const double T=K*Tau/6.;
            const P Hub=Hoop(T,.793);
            M.Rod(Black,Hub-Y*S*.073,Hub+Y*S*.057,.063,14);
            M.Rod(Alloy,Hub+Y*S*.049,Hub+Y*S*.076,.046,12);
            M.Rod(Stripe,Hub+Y*S*.069,Hub+Y*S*.083,.027,12);
        }
        M.Rod(Gun,Hoop(3.211,.791),P(-.334,.203*S,.616),.043,10);
        M.Rod(Carbon,Hoop(1.841,.791),P(-.464,.221*S,.936),.037);
        M.Rod(Paint,Hoop(4.311,.781),P(-.469,.249*S,1.119),.043,10);
        M.Bar(Grey,Hoop(5.44,.809),P(.581,.208*S,.824),.047,.067);
        M.Foil(Paint,P(-.387,.306*S,.429),P(.396,.313*S,.449),
            P(.591,.289*S,.754),P(-.419,.312*S,.649),.049,Y);
        M.Bar(Stripe,P(-.319,.341*S,.553),P(.409,.344*S,.581),.023,.039);
        M.Rod(Grey,Boot*P(1,S,1),P(.249,.291*S,.427),.026);
        const P Palm=Grip*P(1,S,1);
        Bar.Rod(Grey,P(.483,0,.878),Palm,.023,10);
        Bar.Rod(Rubber,Palm-Y*.063*S,Palm+Y*.034*S,.03,10);
        M.Rod(Carbon,P(.459,.246*S,.673),P(.474,0,.877),.021);
        if (D.Kit)
            for (int I=0;I<3;I++)
            {
                const double T=2.319+.227*I;
                M.Foil(Stripe,Hoop(T,.749),Hoop(T+.234,.749),Hoop(T+.178,.587),Hoop(T+.034,.591),.029,Y);
            }
    }
    D.BikeRider(Paint,Hip,Helmet,Grip,Boot,.934);
    D.Eye=Helmet+P(.127,0,.036);
    D.SmallConsole(Grip);
}

static void Linnet(FDesign& D)
{
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(57,84,218);
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const P Hip(-.453,0,.339),Helmet(-.731,0,.887),Grip(-.154,.143,.598),Pedal(.317,.116,.363);
    M.Loft(Carbon,{{-1.717,.477,.107,.051},{-1.26,.356,.161,.126},
        {-.589,.343,.289,.149},{.017,.339,.293,.156},{.924,.309,.134,.117},
        {1.678,.277,.079,.033}},.631);
    M.Loft(Paint,{{-1.823,.494,.057,.056},{-1.119,.511,.254,.173},
        {-.941,.479,.281,.197},{-.556,.384,.287,.064},
        {-.144,.439,.297,.151},{.247,.446,.267,.193},
        {.949,.374,.156,.123},{1.593,.321,.104,.083},{1.813,.274,.041,.041}},.611);
    D.Add(Outside).Loft(Glass,{{-.271,.657,.216,.096},{-.013,.643,.263,.127},{.451,.527,.178,.051}},.677);
    M.Press(Scarlet,P(-1.783,0,.507),P(.091,.123,.049),.019);
    Stops.Press(RedHot,P(-1.841,0,.506),P(.033,.109,.043),.017);
    M.Rod(Ice,P(1.787,0,.279),P(1.839,0,.279),.043,10);
    const P Foot(.763,0,.391),Peak(.763,0,4.431);
    M.Rod(Black,Foot,Peak,.031,12);
    M.Rod(Ink,Foot,Foot+Z*.471,.047,12);
    M.Rod(Grey,P(1.62,0,.327),Peak-Z*.16,.009);
    M.Sphere(Ice,Peak,P(.051,.051,.061),10);
    FMesh& Cloth=D.Add(Sailcloth,Foot);
    auto Skin=[](double U,double V){
        const double Chord=2.131*(1.-.74*V)+.107*FMath::Sin(Half*V);
        const double Belly=.309*FMath::Sin(U*Half)*FMath::Sin((V*.719+.117)*Half);
        return P(-Chord*U,Belly,1.069+.183*U+(2.911-.141*U)*V);};
    for (int J=0;J<9;J++)
    {
        const auto Fabric=J==1||J==7?Paint:J==2||J==8?Ink:White;
        Cloth.Surface(Fabric,16,4,[&](double U,double V){return Skin(U,(J+V)/9.);},[](double,double){return Y;});
        Cloth.Surface(Fabric,16,4,[&](double U,double V){return Skin(U,(J+V)/9.)-Y*.009;},[](double,double){return -Y;});
        if (J<8)
            for (int K=0;K<4;K++)
                Cloth.Rod(Grey,Skin(.25*K,(J+1)/9.),Skin(.25*(K+1),(J+1)/9.),.012,6);
        Cloth.Rod(Ink,Skin(1.,J/9.),Skin(1.,(J+1)/9.),.02,8);
    }
    Cloth.Bar(Carbon,Skin(0.,0.),Skin(1.,0.),.079,.046);
    Cloth.Foil(Ink,P(0,0,4.031),P(0,0,3.846),P(-.731,0,3.899),P(-.931,0,4.031),.011,Y);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Rod(Alloy,V(-1.161,.116,.443),V(-1.161,1.496,.281),.046,10);
        M.Rod(Black,V(-.136,.133,.436),V(-1.157,1.477,.26),.041,10);
        M.Rod(Gun,V(-1.157,1.477,.26),Peak-Z*.283,.009,6);
        M.Bar(Ink,V(-1.316,.211,.437),V(-.941,.28,.463),.031,.074);
        M.Bar(Ink,V(-.941,.28,.463),V(.287,.273,.437),.036,.066);
        M.Rod(Grey,V(.336,.254,.453),V(.989,.156,.433),.017);
        HistoricGrid::Number(M,V(-1.069,.271,.532),Y*S,Z,.12,17,Ink);
    }
    for (int I:{0,2,3})
    {
        const P Hub=D.Hub(I);
        FMesh& Shoe=D.Add(I==0?SkiL:I==2?RearGuard:IceRight,Hub);
        Shoe.Bar(Bright,P(-.399,0,-.144),P(.387,0,-.144),.027,.053);
        Shoe.Foil(Gun,P(-.401,0,-.147),P(.41,0,-.147),
            P(.29,0,-.081),P(-.296,0,-.076),.019,Y);
        Shoe.Rod(Grey,P(-.284,0,-.104),Z*.071,.031);
        Shoe.Rod(Grey,P(.267,0,-.107),Z*.071,.031);
        Shoe.Loft(Paint,{{-.442,.024,.031,.031},{-.197,.031,.114,.081},
            {.163,.039,.117,.083},{.394,.066,.073,.051},{.464,.083,.024,.017}},.569);
        Shoe.Bar(Ink,P(-.261,0,.104),P(.231,0,.114),.073,.031);
        if (I==0) Shoe.Rod(Carbon,O,Z*.183,.047,10);
        else
        {
            const double S=I==2?-1.:1.;
            Shoe.Rod(Grey,O,P(0,-.171*S,.136),.039);
            M.Rod(Grey,Hub+P(0,-.136*S,.114),P(.931,0,.317),.014);
        }
        if (D.Kit) Shoe.Rod(Carbon,P(.416,0,.041),P(.495,0,.186),.026);
    }
    HistoricGrid::Seat(D,M,Hip,Helmet,Grip,Pedal,.903,Paint);
}

static void Pinwheel(FDesign& D)
{
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(250,83,128);
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp),&Glasswork=D.Add(Outside);
    const P Hip(-.216,0,.756),Helmet(.273,0,1.171),Grip(.521,.331,.883),Foot(-.267,.216,.314);
    const P Pivot(-.187,0,.393),Fork(.556,0,.876),Front=D.Hub(0),Rear=D.Hub(2);
    FMesh& Bars=D.Handlebar(Fork),&Lift=D.Add(LinkFL,Fork),&Swing=D.Add(LinkRL,Pivot);
    M.Loft(Carbon,{{-.584,.416,.109,.073},{-.343,.321,.207,.146},
        {.034,.296,.239,.174},{.387,.343,.207,.167},{.613,.601,.163,.091}},.57);
    M.Loft(Paint,{{-.787,.779,.119,.079},{-.504,.687,.144,.111},
        {-.119,.483,.196,.119},{.263,.587,.207,.251},
        {.517,.754,.224,.236},{.796,.847,.241,.133},
        {1.113,.879,.167,.083},{1.329,.894,.081,.021}},.673);
    M.Loft(Leather,{{-.594,.791,.141,.061},{-.374,.706,.149,.077},
        {-.061,.641,.146,.066},{.161,.709,.151,.061}},.726);
    M.Loft(Paint,{{-.117,.706,.111,.05},{.097,.771,.191,.134},
        {.303,.839,.196,.123},{.481,.829,.173,.123}},.723);
    M.Rod(Gun,P(.257,0,.916),P(.257,0,.963),.049,14);
    Glasswork.Loft(Glass,{{.471,1.113,.104,.046},{.641,1.056,.197,.1},
        {.841,.989,.199,.096},{1.099,.926,.099,.049}},.639,20);
    M.Loft(Ink,{{.694,.919,.223,.067},{1.051,.913,.177,.066},{1.321,.891,.066,.026}},.477);
    M.Bar(Black,P(1.178,-.121,.851),P(1.178,.121,.851),.119,.089);
    M.Bar(Ice,P(1.242,-.11,.848),P(1.242,.11,.848),.019,.033);
    M.Rod(Carbon,Fork,P(.541,0,.67),.047);
    M.Rod(Gun,P(.039,-.167,.449),P(.036,.167,.449),.137,18);
    const P Thruster(-1.319,0,.953);
    M.Loft(Paint,{{-1.226,.941,.221,.206},{-.926,.903,.267,.191},
        {-.613,.831,.206,.147},{-.476,.739,.166,.141}},.811);
    M.Tube(Carbon,Thruster,Thruster+X*.236,.194,.223,22);
    M.Ring(Alloy,Thruster,X,.187,.017,24);
    M.Rod(Shadow,Thruster-X*.019,Thruster+X*.021,.161,20);
    M.Ring(Orange,Thruster-X*.024,X,.126,.024,22);
    M.Ring(RedHot,Thruster-X*.026,X,.071,.017,18);
    for (int K=0;K<10;K++)
    {
        const P Out=FQuat(X,Tau*K/10.).RotateVector(Z);
        M.Bar(Grey,Thruster+Out*.197+X*.026,Thruster+Out*.216+X*.131,.047,.039);
    }
    FMesh& Plume=D.Add(Flame,Thruster);
    Plume.Tube(Ice,O,-X*.43,.167,.111,16);
    Plume.Tube(Plasma,-X*.419,-X*1.939,.116,.001,16);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        const P Palm=Grip*P(1,S,1),Hub=Front+Y*.103*S,Axle=Rear+Y*.154*S;
        Lift.Rod(Alloy,Hub,Fork+Y*.103*S,.03);
        Lift.Rod(Gold,FMath::Lerp(Hub,Fork,.371)+Y*.041*S,Fork+Y*.103*S,.047);
        Lift.Rod(Gun,Fork,Fork+Y*.103*S,.047,10);
        Lift.Rod(Grey,Hub,Hub+Y*.046*S,.041);
        Swing.Bar(Grey,Axle,Pivot+Y*.151*S,.084,.092);
        Swing.Bar(Gun,Axle,Pivot+V(.086,.156,.114),.047,.036);
        Swing.Rod(Black,Axle,Axle+Y*.041*S,.047);
        M.Rod(Alloy,V(-.437,.131,.699),V(-.219,.18,.343),.031);
        M.Rod(Gun,V(-.611,.184,.816),V(-.873,.186,.792),.039);
        M.Foil(Ink,V(-1.193,.202,1.061),V(-.61,.111,.903),
            V(-1.014,.263,1.359),V(-1.247,.239,1.386),.043,Y);
        M.Foil(Carbon,V(-1.207,.186,.877),V(-.724,.169,.781),
            V(-.849,.411,.843),V(-1.287,.399,.917),.037);
        M.Bar(Scarlet,V(-1.296,.193,.856),V(-1.273,.369,.901),.033,.029);
        Stops.Bar(RedHot,V(-1.317,.189,.861),V(-1.294,.369,.904),.017,.023);
        M.Foil(Ink,V(-.103,.213,.264),V(.343,.201,.294),
            V(.739,.227,.773),V(.263,.233,.617),.027,Y);
        M.Foil(Carbon,V(-.061,.246,.316),V(.26,.24,.353),
            V(.663,.247,.706),V(.309,.25,.603),.027,Y);
        M.Bar(White,V(.179,.269,.419),V(.496,.271,.574),.023,.039);
        M.Bar(Carbon,V(.648,.206,.793),V(1.073,.166,.863),.057,.074);
        M.Bar(Ice,V(.883,.211,.859),V(1.091,.183,.887),.033,.021);
        M.Rod(Grey,V(-.211,.113,.24),V(-.273,.291,.251),.029);
        Bars.Rod(Gun,Fork,Palm,.023);
        Bars.Rod(Rubber,Palm-Y*.087*S,Palm+Y*.041*S,.031);
        Bars.Rod(Bright,Palm+X*.086,Palm-Y*.133*S,.011);
        if (D.Kit) M.Foil(Paint,V(.536,.179,.741),V(.824,.157,.804),V(.76,.394,.717),V(.531,.384,.678),.039);
    }
    D.BikeRider(Paint,Hip,Helmet,Grip,Foot,1.);
    D.Eye=Helmet+P(.131,0,.037);
    D.SmallConsole(Grip);
}
}

void FDesign::ExperimentalRide()
{
    if (Is(TEXT("splitrim"))) Radical::Orrery(*this);
    else if (Is(TEXT("icesail"))) Radical::Linnet(*this);
    else Radical::Pinwheel(*this);
}
}
