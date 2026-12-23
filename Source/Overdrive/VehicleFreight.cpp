#include "VehicleDesign.h"
#include "VehicleMirrors.h"
#include "VehicleRegistration.h"

namespace OD::Coachwork {
namespace Freight {
static void RoadTrains(FDesign& D)
{
    const bool Tow=D.Is(TEXT("winchrig"));
    const auto Paint=D.Paint,Trim=D.Livery?D.Accent:Tow?FFinish(255,222,78):White;
    FMesh& M=D.Add(),&Windows=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const double A=D.A,B=D.B,W=D.W,R=D.R;
    const double Deck=R*2.061,Front=A-(Tow?.794:.119),Back=Tow?.66:.331;
    const double Waist=Deck+(Tow?.714:1.061),Top=Tow?2.546:3.531;
    M.Press(Carbon,P(0,0,Deck*.673),P(A*1.949,B*.994,.479),.093);
    M.Press(Gun,P(-.177,0,Deck-.117),P(A*1.83,B*1.196,.229),.071);
    M.Press(Paint,P((Back+A)*.5,0,(Deck+Waist)*.5),
        P(A-Back,2.*B-.169,Waist-Deck+.127),.089);
    M.Press(Carbon,P(A-.283,0,Deck-.189),P(.571,B*1.934,.511),.099,.496);
    Windows.Press(Paint,P(.5*(Back+Front)-.036,0,Top),P(Front-Back+.157,1.903*B,.177),.061);
    Windows.Press(Trim,P(.5*(Back+Front)-.071,0,Top+.107),P(Front-Back+.03,1.813*B,.089),.041);
    Windows.Press(Carbon,P(Front-.186,0,Top-.074),P(.451,1.871*B,.069),.031);
    M.Press(Black,P(A-.001,0,Waist-.509),P(.127,1.243,.733),.043);
    for (int I=0;I<7;I++)
        M.Bar(I%2?Grey:Alloy,P(A+.066,-.578,Waist-.829+.103*I),P(A+.066,.578,Waist-.829+.103*I),.031,.043);
    for (int I=-2;I<=2;I++)
        Windows.Block(Orange,P(Front+.044,.319*I,Top+.017),P(.073,.137,.056));
    M.Press(Gun,P(-A+.101,0,Deck-.327),P(.177,2.*B-.073,.431),.057);
    Registration::Fit(D,M,P(-A-.017,0,Deck-.327),1.024);
    auto Pane=[&](double U,double V,double S){
        return P(Lerp(Back+.083*V,Front-(Tow?.419:.297)*V,U),
            (B-.121-.037*V)*S,Lerp(Waist,Top,V));};
    Windows.Quad(Glass,Pane(1.,0.,-1.),Pane(1.,0.,1.),Pane(1.,1.,1.),Pane(1.,1.,-1.),X);
    D.Windshield.Capture([&](double U,double V){return Pane(1.,U,2.*V-1.);});
    Windows.Quad(Glass,Pane(0.,0.,-1.),Pane(0.,0.,1.),Pane(0.,1.,1.),Pane(0.,1.,-1.),-X);
    Windows.Bar(Charcoal,Pane(1.,0.,-.719),Pane(1.,.076,-.179),.023,.036);
    Windows.Bar(Charcoal,Pane(1.,0.,.269),Pane(1.,.076,.839),.023,.036);
    Windows.Block(Leather,P(Back+.123,0,Waist+.056),P(.157,B*1.816,.507));
    for (int I=0;I<(Tow?4:6);I+=2)
    {
        const P Axle=D.LinkedHub(I);
        M.Rod(Carbon,Axle,Axle*P(1,-1,1),R*.181,12);
    }
    D.Cabin(B-.166,Waist-.087,Top-(Tow?.294:.461),Front-(Tow?.99:1.073),Front-.169);
    D.GlazedCabin(B-.166,Waist,Back);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        Windows.Quad(Glass,Pane(0.,0.,S),Pane(1.,0.,S),Pane(1.,1.,S),Pane(0.,1.,S),Y*S);
        for (double U:{0.,.411,1.})
            M.Bar(U==.411?Carbon:Paint,Pane(U,0.,S),Pane(U,1.,S),.119,.131);
        M.Bar(Trim,Pane(0.,0.,S),Pane(1.,0.,S),.111,.119);
        M.Bar(Black,Pane(.414,0.,S),Pane(.414,0.,S)-Z*.491,.051,.026);
        M.Bar(Trim,V(Back,B-.056,Waist-.227),V(A-.077,B-.056,Waist-.271),.061,.113);
        const P Size(.156,.214,.371);
        const P Mirror=WingMirror::Station(P(Front+.073,(B+.069)*S,D.Eye.Z-.044),D.Eye,
            Pane(1.,0.,S),Pane(1.,1.,S),Size,.081);
        for (double Tip:{-1.,1.})
        {
            const P Elbow=Mirror+P(.053,-S*.076,Tip*.237);
            M.Rod(Gun,Pane(1.,.572+Tip*.312,S),Elbow,.019);
            M.Rod(Carbon,Elbow,Mirror+P(.049,0.,Tip*.111),.024);
        }
        WingMirror::Fit(D,M,Mirror,Size,Gun);
        M.Bar(Black,Pane(.526,0.,S)-Z*.179,Pane(.631,0.,S)-Z*.179,.129,.073);
        M.Press(Black,V(A-.034,B*.718,Waist-.586),P(.166,.486,.297),.044);
        M.Press(Ice,V(A+.049,B*.718,Waist-.521),P(.051,.417,.087),.017);
        M.Bar(Orange,V(A+.071,B*.603,Waist-.621),V(A+.071,B*.857,Waist-.621),.031,.041);
        M.Bar(Ice,V(A-.011,B*.576,Deck-.174),V(A-.011,B*.867,Deck-.174),.037,.047);
        M.Block(Scarlet,V(-A+.005,B*.776,Deck-.314),P(.054,.409,.176));
        Stop.Block(RedHot,V(-A-.026,B*.776,Deck-.314),P(.023,.371,.159));
        M.Bar(Carbon,V(-A+.093,B*.814,Deck-.271),V(-A+.093,B*.814,.239),.411,.039);
        M.Rod(Alloy,V(-.933,.893,.751),V(.676,.893,.751),.247,16);
        for (double U:{-.713,.443}) M.Ring(Gun,V(U,.893,.751),X,.249,.031,18);
        for (double Level:{.424,.657,.889})
            M.Block(Grey,V(.919,B-.233,Level),P(.698,.359,.084));
        if (!Tow)
        {
            const double Width=B-.169;
            M.Bar(Paint,V(-W-1.246,Width,1.159),V(-W+1.246,Width,1.159),.377,.121);
            for (double U:{-W-1.187,-W+1.187})
                M.Bar(Carbon,V(U,Width,1.114),V(U,Width,.711),.369,.087);
            M.Bar(Gun,V(.165,.916,.984),V(.165,.916,2.713),.184,.183);
            M.Rod(Alloy,V(.161,.916,2.671),V(.161,.916,3.516),.103,12);
            M.Ring(Grey,V(.161,.916,3.479),Z,.103,.014,12);
            M.Bar(Paint,V(-.129,B-.173,1.269),V(Back,B-.173,3.39),.094,.437);
            M.Bar(Trim,V(-.099,B-.134,1.237),V(Back+.067,B-.134,3.341),.06,.063);
        }
    }
    if (!Tow)
    {
        const P Kingpin(-W,0,Deck+.192);
        M.Rod(Gun,Kingpin-Z*.236,Kingpin-Z*.069,.591,20);
        M.Rod(Grey,Kingpin-Z*.071,Kingpin,.467,20);
        M.Block(Black,Kingpin+P(-.287,0,-.003),P(.399,.107,.017));
        M.Press(Carbon,P(.113,0,1.471),P(.339,.967,.701),.046);
        for (int I=-3;I<=3;I++)
            M.Bar(Alloy,P(-.061,-.421,1.491+.081*I),P(-.061,.421,1.491+.081*I),.031,.029);
    }
    else
    {
        const P Fairlead=TowRear();
        M.Press(Paint,P(-1.35,0,1.053),P(3.761,2.264,.123),.051);
        M.Block(Carbon,P(-1.323,0,1.163),P(3.671,1.804,.136));
        M.Press(Gun,P(.143,0,1.337),P(.741,1.521,.401),.061);
        M.Block(Black,P(.661,0,2.704),P(.214,1.614,.127));
        for (double S:{-1.,1.})
        {
            auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
            M.Bar(Paint,V(.071,.721,1.227),V(.637,.721,2.763),.149,.151);
            M.Block(Amber,V(.661,.414,2.813),P(.211,.734,.111));
            D.Add(S<0.?BeaconBlue:BeaconRed).Block(Orange,V(.661,.414,2.817),P(.231,.746,.127));
            M.Bar(Paint,V(-.056,.443,1.336),V(-2.854,.269,1.549),.146,.293);
            M.Bar(Gun,V(-.344,.529,1.381),V(-1.137,.407,1.937),.131,.131);
            M.Bar(Alloy,V(-1.137,.407,1.937),V(-2.861,.281,1.597),.114,.113);
            M.Bar(Trim,V(-2.831,.337,1.373),V(-3.279,.311,1.426),.116,.147);
            M.Rod(Bright,Fairlead+V(-.037,-.267,S*.113),Fairlead+V(-.037,.267,S*.113),.039,12);
            M.Block(Paint,V(-1.27,1.017,1.291),P(3.607,.281,.371));
            for (int I=0;I<8;I++)
            {
                const double U=-2.97+I*.431;
                M.Bar(Trim,V(U,1.173,1.183),V(U+.181,1.173,1.386),.047,.127);
            }
            M.Block(Orange,V(-2.91,1.172,1.427),P(.196,.043,.074));
        }
        D.WinchAssembly(Fairlead,Trim);
    }
}

static void Panorama(FDesign& D)
{
    FMesh& M=D.Add(),&Glazing=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Seat=D.Livery?D.Accent:FFinish(255,185,52);
    M.Press(Carbon,P(0,0,.706),P(9.491,1.59,.697),.093);
    M.Press(Paint,P(0,0,1.196),P(9.663,2.416,.556),.119);
    M.Press(Carbon,P(0,0,1.469),P(9.637,2.437,.211),.079);
    Glazing.Press(Glass,P(0,0,2.051),P(9.576,2.351,1.246),.109,.287);
    Glazing.Block(Leather,P(0,0,1.447),P(9.271,2.257,.167));
    M.Press(Paint,P(0,0,2.867),P(9.667,2.477,.498),.071);
    M.Press(Grey,P(0,0,3.109),P(9.461,2.329,.099),.043);
    M.Press(White,P(0,0,3.296),P(9.567,2.499,.384),.071);
    M.Block(Leather,P(0,0,3.494),P(9.243,2.297,.033));
    M.Press(Carbon,P(4.804,0,2.814),P(.133,2.156,.341),.056);
    M.Press(Black,P(-4.807,0,2.814),P(.121,2.167,.314),.047);
    for (int J=0;J<9;J++)
    {
        const double H=.124+.121*FMath::Square(FMath::Sin(J*.846));
        for (double S:{-1.,1.})
            M.Block(Orange,P(S*4.876,(J-4)*.164,2.811),P(.044,.096,H));
    }
    M.Rod(Black,P(4.791,.173,1.387),P(4.791,.173,2.714),.041,10);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        for (double J:{-1.,1.})
        {
            M.Block(Paint,V(J*4.627,1.117,.761),P(.316,.136,.657));
            M.Rod(Carbon,V(J*4.676,1.127,1.331),V(J*4.669,1.13,2.854),.089);
            M.Press(Gun,P(J*4.656,0,.656),P(.297,2.369,.369),.066);
            M.Rod(Gun,P(J*D.W,0,D.R),V(J*D.W,1.129,D.R),.127,10);
            M.Rod(Alloy,V(J*4.627,1.216,3.461),V(J*4.627,1.216,4.036),.044,10);
            M.Bar(Alloy,V(J*4.629,0,4.031),V(J*4.629,1.216,4.031),.061,.091);
            Glazing.Quad(Glass,V(J*4.633,0,3.496),V(J*4.633,1.196,3.496),
                V(J*4.633,1.196,4.034),V(J*4.633,0,4.034),X*J);
        }
        M.Bar(Seat,V(-4.664,1.243,2.961),V(4.619,1.243,2.961),.046,.101);
        M.Bar(Seat,V(-4.619,1.237,1.351),V(4.619,1.237,1.351),.051,.076);
        M.Rod(Carbon,V(-4.679,1.211,4.03),V(4.677,1.211,4.03),.041,10);
        M.Bar(Alloy,V(-4.69,1.209,3.767),V(4.637,1.209,3.767),.033,.043);
        for (int J=0;J<8;J++)
        {
            const double U=-4.103+J*1.117;
            M.Bar(Paint,V(U-.44,1.169,1.437),V(U-.44,1.169,2.709),.071,.117);
            M.Rod(Alloy,V(U,1.209,3.431),V(U,1.209,4.019),.026,8);
            for (int K=0;K<2;K++)
            {
                if (!K&&J==7) continue;
                const double Height=K?3.531:1.631;
                auto& Deck=K?M:Glazing;
                Deck.Block(Grey,V(U,.68,Height-.114),P(.27,.416,.209));
                Deck.Block(K?Seat:Leather,V(U,.68,Height),P(.493,.751,.106));
                Deck.Block(Carbon,V(U-.191,.68,Height+.221),P(.131,.721,.451),FRotator(7,0,0));
                Deck.Block(Seat,V(U-.117,.68,Height+.246),P(.067,.667,.327),FRotator(7,0,0));
                Deck.Bar(Alloy,V(U-.151,.419,Height+.469),V(U-.151,.941,Height+.469),.041,.056);
            }
        }
        for (double U:{-4.067,-.347,4.043})
        {
            M.Press(Paint,V(U,.991,.869),P(1.336,.433,.927),.096);
            M.Block(Orange,V(U,1.219,.576),P(.196,.059,.117));
        }
        M.Bar(Grey,V(4.327,1.121,2.464),V(4.697,1.447,2.531),.067,.079);
        M.Press(Black,V(4.663,1.446,2.389),P(.141,.177,.414),.041);
        M.Block(Glass,V(4.589,1.45,2.39),P(.033,.147,.347));
        M.Bar(Ice,V(4.796,.691,1.041),V(4.79,1.037,1.171),.141,.123);
        M.Press(Scarlet,V(-4.809,.931,1.137),P(.083,.26,.426),.039);
        Stop.Block(RedHot,V(-4.854,.931,1.161),P(.037,.216,.273));
        M.Block(Scarlet,V(-4.821,.953,3.163),P(.066,.337,.087));
    }
    D.Cabin(1.123,1.49,2.164,3.941,4.693);
    D.GlazedCabin(1.123,1.47,3.39);
}
}
void FDesign::FreightRig()
{
    if (Is(TEXT("openbus"))) Freight::Panorama(*this);
    else Freight::RoadTrains(*this);
}
}
