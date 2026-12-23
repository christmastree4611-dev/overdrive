#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Crossings {
static void Gulper(FDesign& D)
{
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:White;
    FMesh& M=D.Add(),&Window=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    M.Loft(Carbon,{{-2.536,.409,.473,.149},{-2.074,.407,.673,.229},
        {-.76,.357,.714,.221},{.349,.313,.821,.187},
        {1.594,.333,.711,.191},{2.586,.539,.141,.051}},.543);
    M.Loft(Paint,{{-2.476,.537,.563,.229},{-1.837,.641,.699,.294},
        {-.983,.653,.737,.319},{-.317,.477,.786,.153},
        {.763,.443,.746,.154},{1.677,.518,.693,.206},
        {2.347,.547,.529,.131},{2.604,.554,.147,.059}},.637);
    Window.Loft(Glass,{{-1.566,.876,.391,.141},{-.986,.891,.593,.277},
        {-.232,.963,.623,.289},{.411,.871,.619,.341},
        {1.133,.751,.554,.203},{1.746,.654,.397,.073}},.787,28);
    Window.Loft(Carbon,{{-1.77,.919,.243,.091},{-1.119,1.107,.177,.066},
        {-.311,1.231,.136,.033},{.343,1.177,.117,.059}},.79);
    Window.Loft(Ink,{{-1.843,.913,.197,.039},{-1.367,1.079,.096,.054},
        {-.414,1.267,.079,.023},{.301,1.237,.057,.016}},.554);
    M.Press(Charcoal,P(-2.427,0,.514),P(.116,1.374,.433),.053);
    M.Bar(Scarlet,P(-2.504,-.523,.674),P(-2.504,.523,.674),.039,.061);
    Stop.Bar(RedHot,P(-2.526,-.479,.679),P(-2.526,.479,.679),.019,.057);
    M.Bar(Ice,P(2.594,-.159,.564),P(2.594,.159,.564),.039,.037);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const double Row=.836*S;
        M.Loft(Paint,{{-2.399,.649,.147,.187,Row},
            {-1.993,.696,.226,.219,Row},{-1.197,.71,.221,.174,Row},
            {-.891,.611,.159,.253,Row},{-.223,.534,.183,.306,Row},
            {.451,.524,.204,.234,Row},{1.106,.693,.193,.151,Row},
            {1.699,.753,.227,.112,Row},{2.019,.674,.231,.141,Row},
            {2.391,.531,.116,.084,.594*S}},.617);
        M.Bar(Ink,V(-2.14,.966,.799),V(-1.149,.987,.829),.061,.051);
        M.Bar(Ink,V(-1.149,.987,.829),V(.747,.966,.704),.053,.047);
        M.Bar(Ink,V(.747,.966,.704),V(1.66,1.023,.776),.051,.037);
        M.Bar(Carbon,V(-1.528,.429,.876),V(-.779,.687,.771),.061,.066);
        M.Bar(Carbon,V(-.779,.687,.771),V(.779,.619,.693),.074,.071);
        M.Bar(Black,V(-.731,.639,.737),V(-.607,.581,1.066),.071,.071);
        M.Bar(Paint,V(-.607,.581,1.066),V(-.563,.111,1.249),.071,.071);
        M.Bar(Grey,V(.763,.623,.729),V(1.669,.466,.639),.057,.059);
        M.Bar(Carbon,V(.614,.603,.809),V(.447,.917,.924),.039,.071);
        M.Press(Paint,V(.446,.939,.941),P(.177,.221,.083),.031,.437);
        M.Press(Glass,V(.373,.939,.943),P(.043,.176,.061),.014);
        M.Bar(Carbon,V(2.061,.94,.727),V(2.418,.646,.569),.131,.133);
        M.Bar(Ice,V(2.093,.989,.773),V(2.457,.683,.596),.044,.046);
        for (int J=0;J<5;J++)
            M.Bar(Grey,V(-1.944+.126*J,.379,.967),V(-1.933+.126*J,.666,.914),.051,.036);
        const P Pin=V(-.597,.969,.449);
        M.Bar(Carbon,Pin-X*.391,Pin+X*1.294,.139,.266);
        FMesh& Fin=D.Add(S<0.?DiveL:DiveR,Pin);
        Fin.Foil(Paint,V(-.371,0,.023),V(1.231,0,.033),V(.481,.711,-.069),V(-.449,.629,-.011),.061);
        Fin.Foil(Ink,V(-.351,.579,.021),V(.563,.614,-.027),V(.479,.706,-.039),V(-.44,.627,.017),.039);
        Fin.Bar(Ice,V(.439,.696,-.071),V(-.434,.639,-.019),.033,.033);
        M.Rod(Gun,V(-2.336,.836,.647),V(-2.434,.836,.647),.133,18);
        M.Ring(Scarlet,V(-2.441,.836,.649),X,.091,.024,18);
        Stop.Rod(RedHot,V(-2.459,.836,.649),V(-2.441,.836,.649),.071,12);
        const P Screw=V(-2.576,.389,.451);
        M.Tube(Grey,Screw+X*.021,Screw+X*.196,.194,.196,20);
        M.Ring(Alloy,Screw,X,.183,.019,24);
        M.Rod(Shadow,Screw+X*.034,Screw+X*.066,.179,18);
        FMesh& Fan=D.Add(S<0?Prop:PropOther,Screw);
        Fan.Rod(Gun,-X*.053,X*.069,.057,12);
        for (int J=0;J<5;J++)
        {
            const P Tip=FQuat(X,Tau*J/5.).RotateVector(Z);
            const P Tangent=X^Tip;
            Fan.Foil(Grey,Tip*.026,Tip*.161,Tip*.151+Tangent*.067+X*.016,
                Tip*.031+Tangent*.039+X*.014,.013,X);
        }
        if (D.Kit)
            M.Foil(Ink,V(-2.251,.741,.811),V(-1.603,.617,.841),
                V(-2.053,.713,1.216),V(-2.339,.761,1.233),.049,Y);
    }
    D.Cabin(.547,.683,1.076,.181,1.024);
    D.GlazedCabin(.547,.646,-.916);
}

static void Mudlark(FDesign& D)
{
    FMesh& M=D.Add(),&Shield=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(71,235,192);
    const P Hip(-.257,0,.936),Head(-.061,0,1.503),Grip(.364,.407,1.164),Boot(-.011,.351,.427);
    const P Neck(.451,0,1.014);
    FMesh& Bars=D.Handlebar(Neck);
    M.Loft(Carbon,{{-1.237,.409,.231,.159},{-.757,.38,.394,.231},
        {-.16,.336,.557,.204},{.417,.401,.411,.226},
        {1.229,.573,.247,.156},{1.321,.681,.093,.031}},.539);
    M.Loft(Paint,{{-1.203,.736,.244,.113},{-.666,.703,.507,.157},
        {-.227,.639,.271,.201},{.096,.653,.253,.28},
        {.559,.788,.473,.223},{1.249,.829,.186,.109}},.617);
    M.Loft(Leather,{{-.996,.873,.201,.061},{-.419,.851,.209,.067},
        {-.061,.801,.191,.066},{.183,.836,.161,.061}},.497);
    M.Press(Paint,P(.589,0,.991),P(.399,.466,.177),.046,.623);
    M.Loft(Carbon,{{.71,.939,.161,.099},{1.057,.921,.229,.117},
        {1.281,.843,.189,.124}},.541);
    M.Press(Ice,P(1.294,0,.886),P(.039,.283,.056),.019,.536);
    M.Press(Stripe,P(1.288,0,.769),P(.017,.161,.027),.009);
    Shield.Loft(Glass,{{.443,1.191,.261,.041},{.597,1.129,.233,.067},
        {.744,1.044,.189,.053}},.617);
    D.Laminate=true;
    M.Ring(Grey,P(-1.219,0,.427),X,.197,.037,22);
    M.Rod(Black,P(-1.269,0,.427),P(-1.184,0,.427),.169,18);
    FMesh& Jet=D.Add(Prop,P(-1.291,0,.427));
    Jet.Rod(Alloy,-X*.041,X*.084,.047,10);
    for (int J=0;J<7;J++)
        Jet.Bar(Grey,O,FQuat(X,J*Tau/7.).RotateVector(Z*.163),.046,.031);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Hand=Grip*P(1,S,1);
        Bars.Rod(Grey,Neck,Hand,.024);
        Bars.Rod(Rubber,Hand-Y*S*.104,Hand+Y*S*.04,.034);
        Bars.Bar(Stripe,Hand+V(.048,-.074,.016),Hand+V(.059,.119,.041),.057,.054);
        M.Press(Gun,V(.031,.426,.353),P(.721,.249,.097),.037);
        for (int J=0;J<5;J++) M.Block(Charcoal,V(-.169+J*.106,.426,.409),P(.039,.164,.039));
        M.Bar(Stripe,V(.009,.281,.527),V(.639,.461,.891),.057,.091);
        for (double Q:{-1.,1.})
        {
            M.Foil(Paint,V(Q*.301,.197,.694),V(Q*1.161,.231,.683),
                V(Q*1.277,.674,.714),V(Q*.414,.672,.726),.137);
            M.Bar(Carbon,V(Q*.381,.711,.757),V(Q*1.213,.711,.749),.084,.077);
            M.Bar(Stripe,V(Q*.719,.573,.793),V(Q*1.177,.553,.791),.069,.041);
            const P Hub=D.Hub((Q>0.?0:2)+(S>0.?1:0));
            M.Rod(Grey,V(Q*.729,.063,.394),Hub,.044,10);
            M.Bar(Gun,Hub+Z*.011,V(Q*.479,.367,.626),.037,.056);
        }
        M.Bar(Gun,V(-.477,.264,.799),V(-1.197,.214,.731),.074,.053);
        M.Bar(Scarlet,V(-1.239,.377,.754),V(-1.26,.636,.727),.059,.039);
        M.Bar(Carbon,V(-1.154,.093,.721),V(-1.231,.39,.742),.069,.093);
        M.Bar(Stripe,V(-1.211,.091,.793),V(-1.211,.261,.754),.039,.043);
        Stop.Bar(RedHot,V(-1.263,.364,.751),V(-1.287,.637,.727),.038,.043);
        M.Bar(Ice,V(1.243,.432,.767),V(1.284,.616,.766),.059,.037);
        // Inflatable side bags spread on the water outside the folded wheels.
        FMesh& Out=D.Add(S<0.?BagL:BagR,V(-.019,.564,.497));
        Out.Loft(Stripe,{{-1.079,.031,.103,.081},{-.773,.027,.207,.171},
            {.489,.014,.194,.159},{.814,.037,.166,.117},{1.14,.133,.036,.037}},.861);
        for (double U:{-.736,.317})
            Out.Ring(Carbon,P(U,0,.026),X,.181,.031,16);
        if (D.Kit) M.Press(Black,V(-.934,.426,.921),P(.369,.217,.311),.064);
    }
    D.BikeRider(Paint,Hip,Head,Grip,Boot);
    D.Eye=Head+P(.123,0,.029);
    D.SmallConsole(Grip);
}

static void Ember(FDesign& D)
{
    FMesh& M=D.Add();
    const auto Paint=D.Paint,Guard=D.Livery?D.Accent:FFinish(255,195,51);
    const P Hip(.061,0,.924),Head(.137,0,1.562),Grip(.429,.331,1.247),Boot(.161,.157,.114);
    M.Press(Carbon,P(-.216,0,1.243),P(.283,.444,.71),.069,.639);
    M.Press(Paint,P(-.401,0,1.249),P(.23,.427,.576),.081,.527);
    M.Press(Leather,P(.021,0,.813),P(.407,.304,.127),.039,.459);
    M.Block(Black,P(-.489,0,1.281),P(.081,.311,.291));
    for (int J=0;J<5;J++)
        M.Bar(J==1?Scarlet:Grey,P(-.536,-.142,1.179+.047*J),P(-.536,.142,1.179+.047*J),.021,.021);
    M.Bar(Grey,P(-.277,-.583,1.264),P(-.277,.583,1.264),.163,.129);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Pin=V(-.204,.547,1.27),Palm=Grip*P(1,S,1);
        M.Bar(Paint,Pin,V(-.117,.163,1.437),.091,.134);
        M.Bar(Gun,V(-.237,.297,1.203),V(.281,.349,1.137),.071,.061);
        M.Rod(Alloy,V(.279,.349,1.136),Palm,.029);
        M.Rod(Rubber,Palm-Z*.079,Palm+Z*.074,.037,10);
        M.Rod(Orange,Palm+Z*.061,Palm+Z*.083,.023,10);
        M.Bar(Gun,V(-.231,.129,.983),V(-.104,.169,.067),.071,.081);
        M.Bar(Carbon,V(-.226,.147,.039),V(.347,.147,.039),.171,.071);
        M.Bar(Guard,V(.011,.234,.041),V(.336,.234,.041),.026,.039);
        M.Rod(Grey,V(-.367,.217,1.129),V(-.323,.371,1.477),.029);
        M.Rod(Guard,V(-.399,.18,.921),V(-.154,.304,1.191),.071,10);
        FMesh& Power=D.Add(S<0.?PackL:PackR,Pin);
        Power.Tube(Carbon,-Z*.419,Z*.113,.143,.163,18);
        Power.Ring(Carbon,Z*.029,Z,.176,.016,18);
        Power.Tube(Paint,-Z*.233,Z*.267,.176,.194,20);
        Power.Tube(Grey,Z*.267,Z*.341,.187,.157,18);
        Power.Rod(Black,Z*.327,Z*.349,.149,18);
        Power.Ring(Guard,Z*.349,Z,.147,.024,20);
        Power.Ring(Alloy,-Z*.27,Z,.167,.026,18);
        Power.Ring(Orange,-Z*.41,Z,.136,.016,18);
        for (int J=0;J<10;J++)
        {
            const P Out=FQuat(Z,J*Tau/10.).RotateVector(X);
            Power.Bar(Grey,Z*.358,Z*.36+Out*.143,.021,.017);
            Power.Bar(Gun,-Z*.389+Out*.144,-Z*.286+Out*.18,.037,.039);
        }
        Power.Bar(Ice,V(.191,-.049,.167),V(.191,.051,.167),.024,.041);
        Power.Bar(Scarlet,V(-.197,-.069,.114),V(-.197,.069,.114),.039,.039);
        Power.Bar(Guard,V(-.209,.021,.099),V(-.186,.026,-.174),.071,.024);
        FMesh& Glow=D.Add(S<0.?PlumeL:PlumeR,Pin);
        Glow.Tube(Ice,O,-Z*.214,.121,.081,14);
        Glow.Tube(Plasma,-Z*.207,-Z*.607,.089,.007,14);
        if (D.Kit) Power.Foil(Guard,V(-.219,.111,.181),V(.011,.179,.176),
            V(-.166,.214,.454),V(-.279,.161,.489),.039,Y);
    }
    Rider(D.Add(Occupant),Paint,Hip,Head,Grip,Boot);
    D.Eye=Head+P(.124,0,.021);
    D.SmallConsole(Grip);
}
}
void FDesign::CrossingMachine()
{
    if (Is(TEXT("jetpack"))) Crossings::Ember(*this);
    else if (Is(TEXT("quadboat"))) Crossings::Mudlark(*this);
    else Crossings::Gulper(*this);
}
}
