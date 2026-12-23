#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Rapid {
static void Lark(FDesign& D)
{
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:White;
    FMesh& M=D.Add(),&Screen=D.Add(Outside),&Brake=D.Add(BrakeLamp);
    const P Hip(-.223,0,.831),Head(.011,0,1.393),Grip(.309,.394,1.043),Boot(-.047,.211,.341);
    const P Front=D.Hub(0),Rear=D.Hub(2),Neck(.454,0,.914),Pin(-.126,0,.416);
    FMesh& Lift=D.Add(LinkFL,Neck),&Swing=D.Add(LinkRL,Pin),&Handle=D.Handlebar(Neck);
    M.Loft(Carbon,{{-.524,.593,.171,.093},{-.226,.447,.199,.203},
        {.173,.384,.244,.227},{.447,.459,.194,.247},{.59,.693,.144,.051}},.576);
    M.Loft(Paint,{{-1.117,.789,.049,.039},{-.929,.796,.169,.077},
        {-.516,.729,.194,.124},{-.197,.641,.174,.141},
        {.083,.754,.201,.206},{.234,.857,.243,.119},{.423,.829,.139,.139}},.751);
    M.Loft(Leather,{{-.791,.867,.156,.033},{-.49,.823,.186,.057},
        {-.309,.749,.166,.067},{-.061,.756,.137,.036}},.497);
    M.Press(Stripe,P(-.839,0,.999),P(.491,.437,.281),.071,.41);
    M.Press(Paint,P(-.83,0,1.116),P(.504,.457,.107),.039,.471);
    M.Press(Carbon,P(-.823,0,.981),P(.51,.439,.039),.021);
    M.Bar(Scarlet,P(-1.094,-.18,1.084),P(-1.094,.18,1.084),.021,.034);
    Brake.Bar(RedHot,P(-1.11,-.174,1.087),P(-1.11,.174,1.087),.024,.037);
    M.Loft(Paint,{{.219,.78,.207,.161},{.387,.894,.293,.193},
        {.669,.969,.351,.191},{.886,.977,.246,.133},{1.067,.997,.151,.052}},.609);
    M.Press(Black,P(.96,0,.971),P(.176,.407,.179),.051,.458);
    M.Press(Ice,P(1.039,0,.996),P(.049,.347,.064),.019,.661);
    M.Bar(Carbon,P(.83,0,1.104),P(1.09,0,1.086),.211,.044);
    auto Pane=[](double U,double V){
        return P(.851-.386*U-.091*V*V,(.309-.073*U)*V,1.088+.411*U-.094*V*V);};
    Screen.Surface(Glass,7,16,[&](double U,double V){return Pane(U,V*2.-1.);},[](double,double){return X+Z;});
    D.Laminate=true;
    M.Rod(Gun,P(.063,-.237,.517),P(.063,.237,.517),.133,14);
    M.Rod(Alloy,P(-.909,-.196,1.087),P(-1.056,-.213,1.521),.011);
    M.Sphere(RedHot,P(-1.056,-.213,1.522),P(.026),8);
    const auto Patrol=D.Livery?D.Accent:FFinish(57,106,255,EMat::Neon);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Axel=Front+Y*S*.097,Tip=Rear+Y*S*.129;
        Lift.Rod(Alloy,Axel,Neck+Y*S*.097,.031,12);
        Lift.Rod(Grey,FMath::Lerp(Axel,Neck,.441)+Y*S*.043,Neck+Y*S*.097,.041,12);
        Lift.Rod(Gun,Axel,Axel+Y*.054*S,.041,8);
        Swing.Bar(Carbon,Pin+Y*S*.129,Tip,.069,.096);
        Swing.Bar(Alloy,Pin+V(-.061,.13,.119),Tip,.056,.036);
        Swing.Rod(Alloy,Tip+Y*S*.024,Tip+Y*S*.052,.039);
        const P Palm=Grip*P(1,S,1);
        Handle.Rod(Grey,Neck,Palm,.024);
        Handle.Rod(Rubber,Palm-Y*S*.083,Palm+Y*S*.051,.031);
        Handle.Bar(Paint,Palm+X*.061,Palm+V(.071,.047,.039),.109,.053);
        M.Bar(Gun,V(-.134,.119,.299),V(-.051,.281,.281),.029,.034);
        M.Bar(White,V(.127,.219,.807),V(.421,.293,.954),.031,.089);
        M.Foil(Stripe,V(-.017,.213,.337),V(.361,.221,.371),V(.681,.297,.861),V(.441,.331,.91),.036,Y);
        M.Foil(Paint,V(.069,.243,.381),V(.276,.244,.397),V(.534,.316,.781),V(.286,.297,.66),.024,Y);
        M.Rod(Bright,V(.339,.161,.534),V(-.074,.19,.231),.028);
        M.Rod(Bright,V(-.074,.19,.231),V(-.92,.189,.347),.043,10);
        M.Tube(Gun,V(-.597,.191,.297),V(-1.103,.23,.427),.063,.077,12);
        M.Rod(Shadow,V(-1.109,.229,.43),V(-1.126,.234,.433),.059,12);
        M.Press(Stripe,V(-.784,.286,.681),P(.606,.273,.374),.074,.464);
        M.Press(Paint,V(-.787,.287,.789),P(.624,.289,.141),.057,.443);
        M.Press(Black,V(-.792,.286,.729),P(.639,.303,.031),.016);
        M.Bar(Paint,V(-.964,.431,.609),V(-.671,.431,.609),.026,.083);
        M.Block(Gold,V(-.804,.442,.613),P(.094,.031,.094),FRotator(45,0,0));
        Screen.Rod(Alloy,Pane(0.,S),Pane(1.,S),.013);
        Screen.Bar(Grey,V(.693,.211,1.041),V(.491,.371,1.191),.027,.033);
        Screen.Press(Stripe,V(.481,.393,1.214),P(.104,.151,.091),.031,.507);
        Screen.Press(Glass,V(.437,.394,1.217),P(.023,.127,.077),.009);
        const P Beacon=V(.733,.309,1.029);
        const auto Light=S<0.?RedHot:Patrol;
        FMesh& Signal=D.Add(S<0.?BeaconRed:BeaconBlue);
        M.Block(Carbon,Beacon,P(.197,.053,.091));
        Signal.Press(Light,Beacon,P(.22,.087,.066),.027);
        Signal.Press(Light,V(-1.094,.289,.792),P(.071,.196,.074),.023);
        Signal.Bar(Light,V(-.936,.433,.777),V(-.707,.433,.777),.031,.031);
        if (D.Kit) M.Bar(Alloy,V(-.561,.341,.381),V(-.381,.289,.681),.039,.049);
    }
    D.BikeRider(Paint,Hip,Head,Grip,Boot);
    D.Eye=Head+P(.114,0,.026);
    D.SmallConsole(Grip);
}

static void Citadel(FDesign& D)
{
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(222,48,29);
    FMesh& M=D.Add(),&Window=D.Add(Outside),&Brake=D.Add(BrakeLamp);
    M.Press(Gun,P(.046,0,.893),P(9.13,1.739,.631),.097);
    M.Press(Paint,P(-1.267,0,1.94),P(6.717,2.634,1.491),.071);
    M.Press(Alloy,P(-1.229,0,2.714),P(6.597,2.577,.113),.041);
    M.Loft(Paint,{{1.63,1.561,1.269,.413},{2.174,1.561,1.381,.471},
        {3.541,1.431,1.371,.466},{4.367,1.254,1.237,.527},
        {4.69,1.164,1.017,.397}},.354);
    Window.Loft(Glass,{{1.916,2.479,1.191,.54},{2.254,2.443,1.317,.637},
        {3.357,2.401,1.341,.694},{3.986,2.201,1.316,.51},
        {4.527,1.829,1.163,.206}},.249,28);
    M.Press(Paint,P(2.863,0,3.071),P(2.234,2.746,.171),.077,.436);
    Window.Press(Leather,P(3.01,0,1.998),P(1.737,2.369,.161),.069);
    Window.Press(Carbon,P(3.773,0,2.066),P(.509,2.361,.359),.121,.479);
    Window.Bar(Black,P(2.22,-1.197,2.567),P(2.22,1.197,2.567),.191,.884);
    for (double Side:{-1.,1.})
    {
        Window.Press(Leather,P(2.684,.79*Side,2.326),P(.219,.449,.643),.073,.467);
        Window.Press(Carbon,P(2.591,.79*Side,2.661),P(.226,.339,.217),.063);
        Window.Rod(Alloy,P(2.711,.541*Side,2.181),P(2.711,.541*Side,2.719),.021);
        Window.Bar(Stripe,P(2.829,.661*Side,2.081),P(2.787,.891*Side,2.614),.067,.029);
    }
    M.Press(Black,P(2.883,0,3.197),P(.637,2.307,.114),.031);
    M.Press(Carbon,P(4.369,0,.756),P(.641,2.594,.311),.071);
    M.Press(Black,P(4.653,0,1.091),P(.149,1.477,.403),.039);
    M.Press(Carbon,P(-4.456,0,.871),P(.389,2.634,.623),.067);
    M.Block(Alloy,P(-4.566,0,1.837),P(.151,1.264,1.279));
    for (int I=0;I<6;I++)
        M.Bar(Grey,P(4.737,-.706,.963+.054*I),P(4.737,.706,.963+.054*I),.031,.021);
    for (int I=0;I<10;I++)
        M.Bar(Carbon,P(-4.651,-.59,1.406+.111*I),P(-4.651,.59,1.406+.111*I),.031,.051);
    M.Rod(Grey,P(1.132,0,2.711),P(1.132,0,3.149),.217,14);
    M.Rod(Stripe,P(1.137,0,3.129),P(1.781,0,3.327),.131,12);
    M.Rod(Carbon,P(1.689,0,3.3),P(2.342,0,3.343),.089,12);
    M.Ring(Alloy,P(2.304,0,3.347),X,.084,.021,12);
    M.Block(Paint,P(-2.807,0,2.896),P(2.329,1.317,.273));
    for (int I=0;I<7;I++)
        M.Bar(Gun,P(-3.771+.289*I,-.523,3.039),P(-3.771+.289*I,.523,3.039),.129,.041);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const auto Halo=S<0.?RedHot:Plasma;
        FMesh& Flash=D.Add(S<0.?BeaconRed:BeaconBlue);
        for (double U:{D.W,-D.W+.64,-D.W-.64})
        {
            M.Rod(Grey,V(U,0,.566),V(U,1.093,.566),.139,12);
            M.Bar(Carbon,V(U-.621,1.303,1.136),V(U+.621,1.303,1.136),.193,.136);
            for (double Side:{-1.,1.})
                M.Bar(Carbon,V(U+.556*Side,1.306,1.14),V(U+.671*Side,1.306,.826),.193,.117);
        }
        M.Block(Paint,V(.389,1.164,.826),P(2.96,.384,.731));
        M.Press(Stripe,V(.401,1.346,.857),P(2.817,.083,.299),.026);
        M.Rod(Carbon,V(1.943,1.284,1.739),V(1.968,1.287,3.093),.053);
        M.Rod(Carbon,V(3.394,1.331,3.077),V(4.439,1.167,1.679),.061);
        M.Rod(Grey,V(3.393,1.331,3.076),V(3.656,1.33,1.729),.034);
        M.Bar(Gun,V(3.73,1.261,2.589),V(3.651,1.576,2.471),.071,.057);
        M.Press(Carbon,V(3.646,1.523,2.331),P(.139,.217,.391),.051);
        M.Block(Glass,V(3.569,1.521,2.346),P(.027,.169,.319));
        M.Bar(Stripe,V(4.51,1.19,1.361),V(2.111,1.37,1.54),.083,.123);
        for (int I=0;I<4;I++)
        {
            const double U=-3.674+I*1.531;
            M.Block(Charcoal,V(U,1.307,1.94),P(1.483,.079,1.118));
            M.Block(Alloy,V(U,1.351,1.934),P(1.381,.041,1.049));
            for (int K=0;K<7;K++)
                M.Bar(Grey,V(U-.664,1.386,1.473+.147*K),V(U+.664,1.386,1.473+.147*K),.026,.037);
            M.Bar(Stripe,V(U-.666,1.403,1.571),V(U+.656,1.403,2.314),.031,.136);
            M.Bar(Black,V(U-.214,1.399,1.496),V(U+.214,1.399,1.496),.043,.041);
        }
        M.Press(Black,V(4.586,.941,1.127),P(.221,.491,.301),.044);
        M.Press(Ice,V(4.691,.963,1.183),P(.031,.38,.099),.014);
        M.Press(Glass,V(2.937,.676,3.289),P(.261,.941,.157),.034);
        Flash.Press(Halo,V(2.937,.676,3.289),P(.279,.966,.181),.029);
        Flash.Block(Halo,V(4.703,.939,1.034),P(.047,.289,.083));
        Flash.Block(Halo,V(-4.651,.991,2.483),P(.083,.401,.143));
        M.Block(Scarlet,V(-4.636,1.144,1.114),P(.071,.214,.516));
        Brake.Block(RedHot,V(-4.677,1.144,1.114),P(.027,.197,.477));
        M.Rod(Alloy,V(-4.576,.767,.614),V(-4.576,.767,2.717),.041);
        M.Bar(Stripe,V(-4.236,1.211,2.842),V(.036,1.211,2.842),.094,.117);
        for (double U:{-4.199,-1.254,.035})
            M.Bar(Grey,V(U,1.211,2.713),V(U,1.211,2.843),.074,.077);
        for (double U:{-4.193,-1.863,.113,1.394})
            M.Block(Orange,V(U,1.341,2.591),P(.153,.041,.067));
        if (D.Kit) M.Rod(Grey,V(-.881,.589,2.701),V(.249,.589,3.141),.071);
    }
    D.Cabin(1.213,1.867,2.451,3.179,4.119,true);
    D.GlazedCabin(1.213,1.963,2.133,true);
}
}
void FDesign::RapidResponse()
{
    if (Is(TEXT("policebike"))) Rapid::Lark(*this);
    else Rapid::Citadel(*this);
}
}
