#include "VehicleDesign.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace CycleSpecial {
static void Springtail(FDesign& D)
{
    FMesh& M=D.Add(),&Guide=D.Handlebar(P(.396,0,1.186)),&Stop=D.Add(BrakeLamp);
    const FFinish Paint=D.Paint,Ink=D.Livery?D.Accent:White;
    const P Front=D.Hub(0),Rear=D.Hub(2);
    const P Shock(.413,0,1.017),Motor(-.083,0,.501),Saddle(-.222,0,.917);
    const P Hip(-.161,0,1.051),Head(.186,0,1.568),Grip(.381,.339,1.201);
    FMesh& Fork=D.Add(LinkFL,Shock);
    FMesh& Arm=D.Add(LinkRL,Motor);
    FMesh& Damper=D.Add(LinkRL,Saddle);
    M.Loft(Paint,{{-1.05,1.037,.046,.017},{-.886,1.013,.121,.037},
        {-.471,.866,.156,.077},{-.207,.827,.137,.067},
        {.126,.861,.159,.117},{.394,.993,.129,.067}},.496);
    M.Loft(Leather,{{-.783,.997,.119,.034},{-.476,.926,.144,.053},
        {-.231,.901,.116,.07},{.106,.966,.13,.069},
        {.273,1.006,.119,.027}},.662);
    M.Loft(Carbon,{{-.361,.539,.129,.048},{-.246,.639,.141,.181},
        {.137,.683,.164,.301},{.302,.759,.166,.233},{.427,.949,.129,.081}},.474);
    M.Loft(Grey,{{-.333,.403,.137,.033},{-.117,.368,.141,.049},
        {.18,.419,.16,.035},{.267,.543,.157,.023}},.428);
    M.Rod(Carbon,Motor-Y*.182,Motor+Y*.182,.147,20);
    M.Rod(Grey,P(.393,0,.976),P(.476,0,1.117),.051,14);
    M.Rod(Carbon,P(.476,0,1.117),P(.381,0,1.187),.036,10);
    M.Bar(Gun,P(.421,0,1.064),P(.597,0,1.081),.138,.073);
    M.Press(Black,P(.563,0,1.071),P(.092,.267,.224),.037,.67);
    M.Press(Paint,P(.604,0,1.093),P(.069,.261,.197),.037,.533);
    M.Press(Carbon,P(.646,0,1.091),P(.039,.204,.074),.019);
    M.Bar(Ice,P(.671,-.081,1.103),P(.671,.081,1.103),.017,.021);
    M.Bar(Ice,P(.671,-.057,1.071),P(.671,.057,1.071),.017,.014);
    M.Press(Scarlet,P(-1.028,0,1.009),P(.079,.131,.043),.016);
    Stop.Press(RedHot,P(-1.049,0,.997),P(.063,.136,.032),.01);
    M.Bar(Gun,P(-.686,0,.927),P(-.128,0,.473),.187,.048);
    M.Bar(Grey,P(-.942,0,.991),P(-.407,0,.821),.071,.034);
    FMesh& Guard=D.Add(SkiL,Front);
    auto Arch=[&](double U,double V){
        const double T=.817+1.237*U;
        return P(FMath::Cos(T),0,FMath::Sin(T))*(D.R+.137-.026*V*V)+Y*.091*V;};
    Guard.Surface(Paint,21,9,[&](double U,double V){return Arch(U,2.*V-1.);},
        [](double U,double){return P(FMath::Cos(.817+1.237*U),0,FMath::Sin(.817+1.237*U));});
    for (double S:{-1.,1.})
    {
        const P Fix=Rear+Y*.098*S,Drive=Motor+Y*.107*S;
        const P Lower=Front+Y*.081*S,Upper=Shock+Y*.093*S;
        Arm.Bar(Grey,Fix,Drive,.073,.079);
        Arm.Bar(Gun,Fix+Z*.059,Drive+Z*.028,.068,.039);
        Arm.Rod(Alloy,Fix,Fix+Y*.041*S,.048,10);
        const P Foot=Fix+P(.259,0,.097),Top=Saddle+P(-.074,.093*S,-.051);
        Damper.Rod(Grey,Foot,Top,.023);
        Damper.Rod(Gun,Top,FMath::Lerp(Foot,Top,.524),.043);
        for (int I=0;I<7;I++)
            Damper.Rod(Paint,FMath::Lerp(Foot,Top,.243+I*.091),FMath::Lerp(Foot,Top,.29+I*.091),.049,9);
        Fork.Rod(Bright,Lower,Upper,.022,10);
        Fork.Rod(Gold,Upper,FMath::Lerp(Lower,Upper,.438),.036,12);
        Fork.Rod(Gun,Lower,FMath::Lerp(Lower,Upper,.193),.038);
        Fork.Rod(Grey,Lower,Lower+Y*.039*S,.039);
        M.Rod(Gun,Shock,Upper,.042,10);
        Guard.Surface(Ink,18,1,[&](double U,double V){return Arch(U,S)-Z*.021*V;},
            [&](double,double){return Y*S;});
        Guard.Bar(Grey,P(0,S*.081,.044),P(-.097,S*.063,.478),.019,.017);
        const P Palm=Grip*P(1,S,1);
        Guide.Rod(Carbon,P(.396,0,1.186),Palm,.027);
        Guide.Rod(Rubber,Palm-Y*.077*S,Palm+Y*.069*S,.032);
        Guide.Rod(Bright,Palm+P(.079,-.016*S,-.019),Palm-Y*.107*S,.011);
        if (D.Kit) Guide.Press(Paint,Palm+P(.096,0,.013),P(.024,.179,.082),.016,.637);
        M.Rod(Grey,Drive,Drive+Y*.149*S,.027,10);
        M.Rod(Charcoal,Drive+Y*.077*S,Drive+Y*.137*S,.031);
        M.Bar(Gun,Drive+Y*.041*S,Upper,.043,.069);
        M.Foil(Paint,P(-.232,.137*S,.673),P(.193,.187*S,.619),
            P(.462,.127*S,.936),P(.069,.173*S,.877),.049,Y);
        M.Foil(Ink,P(-.166,.162*S,.727),P(.133,.188*S,.659),
            P(.331,.167*S,.826),P(.039,.189*S,.791),.022,Y);
        for (int I=0;I<5;I++)
        {
            P Pin(.061+.039*I,.181*S,.863);
            M.Bar(Carbon,Pin,Pin+P(.022,0,.071),.017,.024);
        }
        const P Vent=Motor+Y*.181*S;
        M.Rod(Grey,Vent,Vent+Y*.019*S,.127,20);
        M.Rod(Gun,Vent+Y*.014*S,Vent+Y*.022*S,.108,18);
        M.Ring(Ice,Vent+Y*.023*S,Y,.079,.008,18);
        M.Rod(Black,Vent,Vent+Y*.036*S,.056,16);
        M.Bar(Ink,P(-.757,.123*S,.957),P(-.443,.151*S,.852),.013,.027);
        if (S<0.)
        {
            Arm.Rod(Amber,Fix,Fix+Y*.043*S,.121,18);
            Arm.Rod(Gun,Fix+Y*.039*S,Fix+Y*.046*S,.094,16);
            for (double Height:{-1.,1.})
                Arm.Bar(Gun,Fix+P(0,-.054,.114*Height),Drive+P(0,-.056,.061*Height),.019,.014);
        }
    }
    D.BikeRider(Paint,Hip,Head,Grip,P(-.026,.231,.555),.937);
    D.Eye=Head+P(.116,0,.051);
    D.SmallConsole(Grip);
}

static void Redshift(FDesign& D)
{
    FMesh& M=D.Add(),&Stop=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:White;
    const P Seat(-.217,0,.366),Grip(.086,.187,.671),Head(-.493,0,.957);
    const P Crank(.396,0,.498),Front=D.Hub(0),Rear=D.Hub(2);
    D.PedalCenter=Crank;
    D.SeatPivot=Seat;
    D.PedalRig();
    M.Bar(Carbon,Seat-P(.082,0,.047),Crank,.117,.094);
    M.Bar(Leather,Seat-X*.023,Head-P(.117,0,.074),.324,.087);
    M.Press(Rubber,Seat-Z*.041,P(.274,.297,.074),.021);
    M.Bar(Carbon,P(.105,0,.411),P(.109,0,.648),.051,.067);
    FMesh& Steering=D.Handlebar(P(.109,0,.654));
    Steering.Rod(Carbon,P(.109,-.199,.654),P(.109,.199,.654),.023,10);
    M.Rod(Grey,Crank-Y*.113,Crank+Y*.113,.041);
    M.Ring(Alloy,Crank+Y*.097,Y,.096,.008,23,6);
    M.Rod(Grey,Rear+Y*.039,Rear+Y*.067,.049,13);
    M.Rod(Carbon,Front,P(.631,0,.546),.049,12);
    M.Loft(Carbon,{{-1.134,.388,.037,.06},{-.899,.339,.119,.094},
        {-.458,.239,.261,.089},{.037,.216,.284,.087},{.531,.247,.254,.102},
        {.956,.296,.163,.11},{1.179,.397,.064,.071}},.807);
    // A continuous teardrop shell has a cut-down cockpit and rear fairing.
    // Keep the cut edge clear of the crank and moving knees.
    auto Skin=[&](double U,double V,double Side,double Gap=0.)
    {
        const double X0=Lerp(-1.217,1.217,U);
        const double Width=(.305+.011*X0)*FMath::Pow(FMath::Max(0.,FMath::Sin(Half*U)),.421);
        const double Height=.093+.183*FMath::Pow(FMath::Max(0.,FMath::Sin(Half*U)),.564);
        const double Taper=.469-.079*Bell(X0/.806);
        const double T=Lerp(-1.195,1.27-.456*Bell((X0+.193)/.381),V);
        return P(X0,(Width*FMath::Cos(T)+Gap)*Side,Taper+Height*Super(FMath::Sin(T),.783));};
    FMesh& Disc=D.Add(RimRL,Rear);
    for (double S:{-1.,1.})
    {
        auto N=[&](double,double V){return P(0,S,2.*V-1.);};
        M.Surface(Paint,48,13,[&](double U,double V){return Skin(U,V,S);},N);
        if (M.Entry) RaceMark::Roundel(M,Y*S,Carbon,M.Entry,[&](double U,double V,double Lift)
        {
            return Skin(.588+.053*S*U,.556+.209*V,S,.014+Lift);
        });
        M.Surface(Ink,44,3,[&](double U,double V){
            const double T=.058+.901*U;
            return Skin(T,.539+.084*V+.134*FMath::Sin(U*Tau),S,.005);},N);
        M.Surface(Carbon,44,1,[&](double U,double V){
            const double T=.059+.901*U;
            return Skin(T,.484+.032*V+.134*FMath::Sin(U*Tau),S,.005);},N);
        if (S<0.) M.Surface(Carbon,45,1,[&](double U,double V){
            return FMath::Lerp(Skin(U,0.,S),Skin(U,0.,-S),V);},
            [](double,double){return -Z;});
        M.Surface(Carbon,42,3,[&](double U,double V){
            P Edge=Skin(U,1.,S);
            return FMath::Lerp(Edge,Edge+P(0,-.018*S,-.043),V);},N);
        M.Bar(Carbon,Front+Y*.046*S,P(.514,.071*S,.491),.019,.029);
        M.Bar(Paint,Rear+Y*.049*S,Seat+Y*.146*S,.026,.019);
        Steering.Bar(Grey,P(.109,.17*S,.654),Grip*P(1,S,1),.021,.024);
        Steering.Rod(Rubber,Grip*P(1,S,1),Grip*P(1,S,1)-Z*.067,.021);
        for (int K=0;K<4;K++)
        {
            const double Start=.173+K*.027;
            M.Surface(Shadow,3,5,[&](double U,double V){
                return Skin(Start+.012*U+.026*V,.357+.281*V,S,.007);},N);
        }
        const P Mirror(-.173,S*.316,.736);
        M.Rod(Carbon,P(-.297,S*.213,.607),Mirror,.014);
        M.Sphere(Paint,Mirror,P(.052,.077,.029),10);
        M.Sphere(Glass,Mirror-X*.03,P(.026,.063,.027),10);
        Disc.Rod(Grey,Y*.027*S,Y*.032*S,.213,24);
        Disc.Ring(Paint,Y*.034*S,Y,.188,.009,24,5);
    }
    M.Loft(Paint,{{-1.217,.498,.031,.109},{-1.073,.631,.096,.188},
        {-.882,.749,.143,.253},{-.687,.818,.186,.274},{-.596,.761,.163,.257}},.724);
    M.Loft(Carbon,{{.123,.622,.201,.039},{.306,.638,.207,.066},
        {.609,.608,.181,.107},{.961,.564,.143,.101},{1.214,.493,.061,.057}},.772);
    M.Rod(Carbon,P(1.144,0,.491),P(1.224,0,.491),.061,16);
    M.Rod(Ice,P(1.223,0,.491),P(1.231,0,.491),.046,16);
    M.Press(Scarlet,P(-1.212,0,.517),P(.039,.046,.18),.016);
    Stop.Press(RedHot,P(-1.232,0,.52),P(.021,.029,.141),.008);
    D.Add(Outside).Loft(Glass,{{.124,.704,.219,.117},{.227,.693,.207,.108},
        {.367,.672,.181,.089},{.522,.653,.149,.081},{.671,.622,.106,.064}},.832);
    if (D.Kit)
    {
        M.Foil(Paint,P(-1.181,0,.512),P(-.706,0,1.047),P(-.986,0,1.117),P(-1.153,0,.969),.039,Y);
        M.Bar(Ink,P(-1.164,0,.942),P(-.991,0,1.117),.048,.036);
    }
    D.BikeRider(Ink,Seat,Head,Grip,Crank,.883,false);
    D.Eye=Head+P(.128,0,.027);
    D.SmallConsole(Grip);
}

static void Cormorant(FDesign& D)
{
    FMesh& M=D.Add(),&Masts=D.Add(FoilLeg),&Blades=D.Add(FoilWing);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:White;
    const P Crank(-.007,0,.474),Seat(-.216,0,1.117),Head(.119,0,1.726),Grip(.469,.287,1.251);
    const P Steering(.647,0,.956),Rear(-.73,0,.227),Front(1.006,0,.269);
    D.PedalCenter=Crank;
    D.SeatPivot=Seat;
    D.PedalRig();
    M.Sphere(Carbon,Seat-Z*.079,P(.177,.107,.044),14);
    M.Rod(Grey,Seat-Z*.071,Crank,.029,10);
    M.Rod(Gun,Seat-Z*.123,Steering,.041);
    M.Rod(Paint,Steering,Crank,.058,12);
    M.Rod(Carbon,Steering,Front,.039);
    M.Rod(Gun,Rear,Crank,.067,12);
    M.Rod(Carbon,Rear,Seat-Z*.183,.039);
    M.Press(Black,P(.093,0,.216),P(1.97,.167,.103),.041,.53);
    M.Rod(Carbon,P(.104,0,.301),P(.317,0,.547),.046);
    M.Rod(Grey,Steering,P(.576,0,1.263),.024);
    M.Rod(Gun,Crank-Y*.106,Crank+Y*.106,.091,16);
    M.Rod(Alloy,Crank-Y*.117,Crank+Y*.117,.057,14);
    M.Rod(Ice,P(.63,0,1.026),P(.719,0,1.026),.036,12);
    M.Rod(Scarlet,Seat-P(.114,0,.132),Seat-P(.191,0,.132),.032,12);
    for (double S:{-1.,1.})
    {
        const double Beam=.629*S;
        const P Palm=Grip*P(1,S,1);
        M.Rod(Gun,P(.574,0,1.262),Palm,.017);
        M.Rod(Rubber,Palm-Y*.079*S,Palm+Y*.031*S,.025);
        M.Rod(Grey,Palm+P(.041,-S*.019,-.011),Palm-Y*.119*S,.011);
        M.Loft(Paint,{{-1.622,.124,.047,.039,Beam},{-1.523,.079,.123,.087,Beam},
            {-1.074,.056,.157,.132,Beam},{-.328,.041,.17,.144,Beam},
            {.813,.076,.149,.141,Beam},{1.379,.127,.107,.129,Beam},
            {1.656,.216,.041,.079,Beam},{1.689,.216,.017,.046,Beam}},.66,18);
        M.Loft(Ink,{{-1.571,.094,.11,.017,Beam},{-.671,.052,.173,.021,Beam},
            {.768,.086,.159,.024,Beam},{1.518,.196,.084,.017,Beam}},.486,16);
        M.Loft(Carbon,{{-1.496,.176,.021,.011,Beam},{-1.038,.183,.091,.026,Beam},
            {.744,.207,.09,.028,Beam},{1.38,.251,.069,.017,Beam}},.532,14);
        M.Rod(Scarlet,P(-1.542,Beam,.137),P(-1.642,Beam,.137),.032);
        M.Rod(S<0.?Scarlet:Ice,P(1.429,Beam,.232),P(1.589,Beam,.259),.023);
        for (const P& Cross:{Rear,Front})
        {
            const P Socket(Cross.X,Beam,Cross.Z);
            M.Bar(Carbon,Cross,Socket,.113,.059);
            M.Bar(Grey,Cross+.09*X,Socket-.193*X,.044,.041);
            M.Press(Black,Socket,P(.224,.172,.074),.021);
            M.Bar(Paint,Cross+Z*.017,Socket+Z*.017,.063,.037);
            M.Rod(Alloy,Socket+P(.069,0,-.021),Socket+P(.069,0,.049),.019);
        }
        if (D.Kit)
        {
            M.Press(Carbon,P(-1.018,.351*S,.357),P(.323,.32,.257),.047);
            M.Press(Ink,P(-1.018,.351*S,.489),P(.327,.327,.043),.016);
            M.Bar(Gun,P(-1.019,.351*S,.517),P(-.671,.393*S,.241),.044,.033);
        }
    }
    const P PropCenter(-.903,0,-.411);
    FMesh& Propeller=D.Add(FoilScrew,PropCenter);
    Blades.Sphere(Grey,P(-.719,0,-.411),P(.18,.046,.051),14);
    Blades.Rod(Gun,P(-.726,0,-.411),PropCenter-X*.051,.021,12);
    for (int K=0;K<3;K++)
    {
        const double Angle=K*Tau/3.;
        const P V(0,FMath::Cos(Angle),FMath::Sin(Angle)),T=X^V;
        Propeller.Foil(Grey,V*.014-X*.011,V*.027+X*.023+T*.02,
            V*.171+T*.048+X*.017,V*.157-X*.019-T*.019,.013,X);
    }
    for (P Root:{Rear,Front})
    {
        const bool Aft=Root.X<0.;
        const double Span=Aft?.771:.39;
        M.Rod(Carbon,Root,Root-Z*(Root.Z+.011),.054);
        Masts.Foil(Gun,P(Root.X-.049,0,.008),P(Root.X+.061,0,.008),
            P(Root.X+.071,0,-.413),P(Root.X-.047,0,-.413),.041,Y);
        for (double S:{-1.,1.})
        {
            const P Tip(Root.X-.127,Span*S,-.358);
            Blades.Foil(Paint,P(Root.X-.102,0,-.41),P(Root.X+.143,0,-.41),
                Tip+X*.041,Tip-X*.057,.029);
            Blades.Foil(Ink,Tip-X*.057,Tip+X*.041,Tip-X*.014+Z*.11,Tip-X*.08+Z*.11,.019,Y);
        }
    }
    Rider(D.Add(Occupant),Paint,Seat,Head,Grip,Crank,.927,false);
    D.Eye=Head+P(.108,0,.036);
    D.SmallConsole(Grip);
}
}
void FDesign::ActiveCycle()
{
    if (Is(TEXT("emoto"))) CycleSpecial::Springtail(*this);
    else if (Is(TEXT("velomobile"))) CycleSpecial::Redshift(*this);
    else CycleSpecial::Cormorant(*this);
}
}
