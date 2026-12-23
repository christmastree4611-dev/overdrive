#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Specialty {
static void Controls(FMesh& Bars,P Pin,P Grip,FFinish End,bool Drop=false)
{
    const P Bend=Pin+X*(Drop?.09:.023)+Z*(Drop?.051:.116);
    Bars.Rod(Grey,Pin,Bend,.024,10);
    for (double S:{-1.,1.})
    {
        const P Palm=Grip*P(1,S,1);
        const P Elbow(Bend.X,S*Grip.Y*.53,Bend.Z);
        Bars.Rod(Bright,Bend,Elbow,.019);
        Bars.Rod(Bright,Elbow,Palm-Y*S*.076,.018);
        Bars.Rod(Charcoal,Palm-Y*S*.091,Palm+Y*S*.053,.026);
        Bars.Rod(End,Palm+Y*S*.051,Palm+Y*S*.067,.029);
        Bars.Rod(End,Palm-Y*S*.089,Palm-Y*S*.112,.031);
        Bars.Rod(Alloy,Palm+P(.093,S*.041,.004),Palm+P(.069,-S*.103,.017),.009);
        Bars.Rod(Alloy,Palm+P(.069,-S*.103,.017),Palm-Y*S*.099,.011);
    }
}
static void Arcade(FDesign& D)
{
    auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(190,129,58,EMat::Metal);
    const FFinish Saddle(104,65,53,EMat::Matte);
    FMesh& M=D.Add(),&Wind=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const P Hip(-.227,0,.841),Head(-.093,0,1.426),Grip(.317,.343,1.124),Foot(.194,.216,.313);
    const P Pin(.539,0,.941),Pivot(-.346,0,.349),Front=D.Hub(0),Rear=D.Hub(2);
    FMesh& Bars=D.Handlebar(Pin),&Lift=D.Add(LinkFL,Pin),&Swing=D.Add(LinkRL,Pivot);
    Controls(Bars,Pin,Grip,Stripe);
    M.Loft(Carbon,{{-.599,.441,.166,.081},{-.349,.313,.241,.174},
        {.289,.277,.303,.129},{.549,.419,.26,.227},{.719,.797,.214,.17}},.476);
    M.Loft(Paint,{{-1.119,.799,.146,.076},{-.837,.734,.289,.174},
        {-.471,.553,.281,.227},{-.204,.487,.211,.199},
        {-.081,.427,.146,.156},{.106,.344,.137,.097}},.584);
    M.Loft(Saddle,{{-.617,.799,.246,.094},{-.411,.774,.224,.077},
        {-.186,.691,.199,.081},{.021,.653,.173,.067}},.616);
    M.Press(Charcoal,P(-.563,0,.994),P(.224,.441,.623),.079,.457);
    M.Press(Saddle,P(-.489,0,1.037),P(.177,.407,.513),.064,.511);
    M.Loft(Paint,{{.324,.441,.221,.231},{.454,.601,.279,.354},
        {.517,.626,.296,.43},{.673,.799,.309,.312},{.811,.869,.287,.193},
        {.991,.887,.211,.117},{1.091,.901,.113,.041}},.577);
    M.Press(Black,P(.519,0,1.031),P(.229,.514,.166),.053,.649);
    M.Press(Paint,P(-.691,0,1.131),P(.254,.473,.786),.101,.671);
    Wind.Loft(Paint,{{-.798,1.381,.217,.173},{-.619,1.609,.279,.096},
        {-.316,1.656,.31,.063},{.094,1.664,.309,.047},{.441,1.603,.266,.044}},.639);
    auto Screen=[](double T,double U)
    {
        const double S=U*2.-1.;
        return P(.983-.531*T-.104*T*T-.114*S*S,(.318-.049*T)*S,
            1.021+.563*T+.063*FMath::Sin(T*Half)-S*S*.032);
    };
    Wind.Surface(Glass,11,16,Screen,[](double,double){return X+Z*.49;});
    D.Laminate=true;
    Wind.Rod(Black,Screen(.014,.236),Screen(.12,.549),.012);
    Wind.Bar(Charcoal,Screen(.116,.351),Screen(.147,.831),.029,.024);
    M.Loft(Gun,{{-.989,.961,.271,.117},{-.686,.951,.292,.16},{-.527,.871,.216,.127}},.741);
    M.Press(Paint,P(-.976,0,1.049),P(.339,.581,.319),.093,.526);
    M.Press(Carbon,P(-1.03,0,1.164),P(.269,.57,.093),.033,.499);
    M.Bar(Scarlet,P(-1.15,-.207,1.086),P(-1.15,.207,1.086),.023,.047);
    Stop.Bar(RedHot,P(-1.164,-.207,1.087),P(-1.164,.207,1.087),.019,.053);
    M.Rod(Grey,P(-.817,.201,.351),P(-.591,.201,.354),.097,14);
    Swing.Tube(Gun,P(-.441,.187,.213),P(-1.033,.201,.369),.059,.083,14);
    Swing.Rod(Carbon,P(-1.034,.201,.369),P(-1.059,.201,.379),.059,14);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Lower=Front+Y*S*.094,Upper=Pin+Y*S*.113;
        Lift.Rod(Gun,Lower,Upper,.027,10);
        Lift.Rod(Bright,Lower,FMath::Lerp(Lower,Upper,.451),.034);
        Lift.Bar(Paint,V(.663,.094,.584),V(1.051,.073,.534),.184,.053);
        Swing.Bar(Grey,Rear+Y*S*.106,Pivot+Y*S*.129,.063,.096);
        Swing.Rod(Carbon,Rear+Y*S*.14,V(-.639,.141,.697),.032);
        M.Bar(Stripe,V(-1.086,.206,.813),V(-.343,.271,.606),.049,.033);
        M.Bar(Paint,V(-.274,.244,.221),V(.327,.284,.207),.139,.084);
        M.Bar(Black,V(-.216,.201,.261),V(.299,.251,.251),.173,.037);
        M.Bar(Stripe,V(-.223,.331,.244),V(.31,.356,.229),.017,.021);
        M.Press(Carbon,V(-.841,.206,.611),P(.437,.173,.231),.074);
        M.Bar(Scarlet,V(-1.103,.153,.761),V(-1.031,.237,.777),.039,.047);
        M.Bar(Orange,V(-1.11,.211,.729),V(-1.049,.253,.734),.041,.023);
        M.Bar(Stripe,V(.346,.314,.211),V(.694,.331,.816),.026,.029);
        M.Bar(Ice,V(1.071,.064,.941),V(.871,.279,.991),.061,.059);
        M.Bar(Orange,V(.86,.283,.977),V(.777,.299,1.021),.043,.033);
        M.Bar(Carbon,V(.651,.331,1.041),V(.557,.43,1.116),.051,.041);
        M.Press(Paint,V(.527,.424,1.154),P(.104,.169,.111),.037);
        M.Press(Glass,V(.481,.423,1.149),P(.031,.139,.079),.014);
        M.Bar(Black,V(-.699,.257,1.219),V(-.516,.264,1.57),.054,.093);
        M.Bar(Stripe,V(-.691,.264,1.181),V(-.584,.276,1.561),.029,.041);
        const double Q=.5+.5*S;
        for (int K=0;K<7;K++) Wind.Rod(Carbon,Screen(K/7.,Q),Screen((K+1)/7.,Q),.019);
        Wind.Bar(Carbon,Screen(1.,Q),V(.274,.281,1.609),.049,.047);
        if (D.Kit) M.Press(Paint,V(-.796,.289,.559),P(.587,.229,.327),.061,.411);
    }
    D.BikeRider(Paint,Hip,Head,Grip,Foot);
    D.Eye=Head+P(.129,0,.041);
    D.SmallConsole(Grip);
}

static void Sirocco(FDesign& D)
{
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(31,61,114);
    FMesh& M=D.Add(),&Stop=D.Add(BrakeLamp);
    const P Hip(-.253,0,1.013),Head(.051,0,1.467),Grip(.421,.399,1.177),Foot(-.171,.189,.399);
    const P Pin(.519,0,1.071),Pivot(-.236,0,.509),Front=D.Hub(0),Rear=D.Hub(2);
    FMesh& Bars=D.Handlebar(Pin),&Lift=D.Add(LinkFL,Pin),&Swing=D.Add(LinkRL,Pivot);
    Controls(Bars,Pin,Grip,Paint);
    M.Loft(Paint,{{-.997,1.011,.127,.042},{-.673,.914,.162,.099},
        {-.249,.809,.133,.134},{.031,.814,.179,.184},
        {.376,.879,.194,.187},{.534,.946,.097,.101}},.599);
    M.Loft(Band,{{-.731,.997,.157,.071},{-.51,.929,.169,.066},
        {-.227,.891,.144,.051},{.019,.926,.127,.051},{.173,1.041,.101,.074}},.621);
    M.Loft(Alloy,{{-.239,.387,.119,.101},{.141,.349,.153,.066},
        {.321,.486,.147,.227},{.396,.686,.097,.167}},.43);
    M.Press(Carbon,P(.249,0,.657),P(.161,.396,.323),.046,.441);
    M.Rod(Gun,P(-.079,-.186,.559),P(-.079,.186,.559),.139,14);
    M.Bar(Grey,P(.007,0,.631),P(.109,0,.823),.211,.266);
    M.Rod(Carbon,P(.383,0,.799),Pin,.057);
    M.Rod(Alloy,P(-.371,0,.463),P(-.267,0,.797),.043);
    for (int K=0;K<7;K++)
    {
        const P Coil=P(-.357,0,.507)+P(.011,0,.036)*K;
        M.Ring(Paint,Coil,P(.282,0,.961),.076,.012,14,6);
    }
    Bars.Loft(Paint,{{.431,.864,.114,.056},{.674,.887,.141,.081},
        {.841,.924,.131,.054},{1.119,.904,.083,.029}},.614);
    Bars.Press(White,P(.681,0,1.089),P(.101,.34,.331),.044,.383);
    HistoricGrid::Number(Bars,P(.739,0,1.123),X,Z,.107,61,Carbon);
    D.Add(SteeredBulbs).Bar(Ice,P(.739,-.101,.983),P(.739,.101,.983),.031,.054);
    M.Bar(Scarlet,P(-.994,-.083,1.031),P(-.994,.083,1.031),.031,.044);
    Stop.Bar(RedHot,P(-1.009,-.081,1.032),P(-1.009,.081,1.032),.021,.054);
    M.Tube(Gun,P(.149,.197,.712),P(.353,.239,.61),.047,.059,12);
    M.Rod(Bright,P(.353,.239,.61),P(.113,.231,.546),.061,12);
    M.Rod(Gun,P(.113,.231,.546),P(-.294,.201,.654),.044);
    M.Tube(Alloy,P(-.284,.202,.651),P(-.877,.207,.889),.056,.093,16);
    M.Rod(Black,P(-.876,.206,.89),P(-.927,.206,.914),.071,14);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Joint=Pin+Y*S*.104,Stub=Front+Y*S*.097,Axle=Rear+Y*S*.144;
        Lift.Rod(Bright,Joint,Stub,.028,10);
        Lift.Rod(Gold,Joint,FMath::Lerp(Joint,Stub,.58),.043,10);
        Lift.Bar(White,Stub,FMath::Lerp(Stub,Joint,.397)+X*.031,.071,.076);
        Swing.Bar(Alloy,Pivot+Y*S*.113,Axle,.091,.091);
        Swing.Bar(Grey,Pivot+Y*S*.117+Z*.16,Axle,.047,.039);
        Swing.Rod(Gun,Axle+Y*S*.017,Axle-Y*S*.017,.057,10);
        M.Bar(Alloy,V(-.471,.14,.947),V(-.171,.107,.489),.067,.093);
        M.Bar(Grey,V(-.216,.113,.459),V(.119,.116,.359),.049,.061);
        M.Bar(Alloy,V(.113,.119,.351),V(.343,.159,.807),.053,.074);
        M.Bar(Carbon,V(-.191,.093,.346),V(-.191,.257,.346),.094,.031);
        M.Rod(Grey,V(-.079,.174,.559),V(-.079,.196,.559),.111,16);
        M.Ring(Carbon,V(-.079,.201,.559),Y,.093,.011,12);
        for (int K=0;K<5;K++)
        {
            const P Low=V(.151+.033*K,.204,.553);
            M.Bar(Grey,Low,Low+P(.011,0,.227),.024,.014);
        }
        M.Foil(Paint,V(.071,.174,.977),V(.439,.157,1.029),
            V(.328,.236,.711),V(.166,.221,.781),.057,Y);
        M.Bar(White,V(.093,.217,.929),V(.389,.207,.879),.034,.043);
        M.Bar(Band,V(.13,.236,.871),V(.377,.216,.84),.043,.054);
        M.Foil(White,V(-.669,.163,.906),V(-.377,.169,.881),
            V(-.287,.174,.674),V(-.489,.176,.683),.063,Y);
        HistoricGrid::Number(M,V(-.459,.213,.781),Y*S,Z,.089,61,Black);
        Bars.Bar(Band,V(.531,.279,1.179),V(.516,.457,1.184),.051,.113);
        Bars.Bar(White,V(.536,.289,1.154),V(.551,.44,1.161),.037,.031);
        Bars.Rod(Alloy,V(.516,.454,1.184),V(.419,.439,1.179),.014);
    }
    const P Flag(-.896,-.176,1.554);
    M.Rod(Gun,P(-.757,-.134,.883),Flag,.009,6);
    M.Foil(Orange,Flag,Flag-Z*.143,Flag+P(-.244,-.053,-.119),Flag+P(-.196,-.026,.013),.009,Y);
    if (D.Kit) M.Press(Carbon,P(-.689,0,1.147),P(.34,.341,.163),.041);
    D.BikeRider(Paint,Hip,Head,Grip,Foot);
    D.Eye=Head+P(.124,0,.034);
    D.SmallConsole(Grip);
}

static void Dynamo(FDesign& D)
{
    const auto Paint=D.Paint,GoldLeaf=D.Livery?D.Accent:FFinish(186,133,64,EMat::Metal);
    const FFinish Ivory(246,224,181),Chestnut(97,47,22,EMat::Matte);
    FMesh& M=D.Add();
    const P Hip(-.314,0,.831),Head(.137,0,1.124),Grip(.409,.277,.779),Foot(-.346,.143,.339);
    const P Pin(.476,0,.921),Pivot(-.23,0,.291),Front=D.Hub(0),Rear=D.Hub(2);
    FMesh& Bars=D.Handlebar(Pin),&Lift=D.Add(LinkFL,Pin),&Swing=D.Add(LinkRL,Pivot);
    Controls(Bars,Pin,Grip,GoldLeaf,true);
    const P Motor(.009,0,.356);
    M.Rod(Paint,Pin,P(-.388,0,.818),.031,10);
    M.Rod(Paint,P(-.387,0,.817),Pivot,.031,10);
    M.Rod(Paint,Pivot,P(.241,0,.216),.031,10);
    M.Rod(Paint,P(.241,0,.216),Pin,.032,10);
    M.Rod(GoldLeaf,Pin,P(.511,0,.782),.057,14);
    M.Loft(Paint,{{-.279,.767,.029,.044},{-.186,.766,.076,.091},
        {.313,.811,.099,.099},{.407,.831,.066,.074}},.438);
    M.Loft(Chestnut,{{-.514,.757,.054,.024},{-.476,.746,.166,.044},
        {-.397,.727,.177,.041},{-.331,.697,.133,.033},{-.21,.68,.044,.026}},.631);
    M.Rod(GoldLeaf,P(.247,0,.89),P(.247,0,.949),.051,12);
    M.Rod(Gun,Motor-Y*.121,Motor+Y*.121,.133,18);
    M.Rod(Bright,Motor-Y*.144,Motor+Y*.144,.086,18);
    for (double S:{-1.,1.})
    {
        const P Axle=Rear+Y*S*.069,Stub=Front+Y*S*.073;
        const P Lower=Pivot+Y*S*.057,Upper=Pin+Y*S*.069;
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        Swing.Rod(Paint,Lower,Axle,.019,10);
        Swing.Rod(Paint,V(-.337,.041,.711),Axle,.019,10);
        Swing.Rod(GoldLeaf,Axle-Y*.024,Axle+Y*.024,.054,14);
        Swing.Rod(Grey,Axle+Y*S*.021-Z*.056,Motor+Y*S*.142-Z*.087,.007,5);
        Swing.Rod(Grey,Axle+Y*S*.021+Z*.056,Motor+Y*S*.142+Z*.087,.007,5);
        Lift.Rod(Paint,Stub,Upper,.023,10);
        Lift.Rod(Bright,Stub,V(.644,.081,.943),.014);
        Lift.Rod(GoldLeaf,Upper,V(.644,.081,.943),.022);
        Lift.Rod(GoldLeaf,Stub-Y*.016,Stub+Y*.016,.049,14);
        M.Rod(Grey,V(-.401,.077,.641),V(-.418,.077,.701),.033,10);
        M.Rod(Black,V(-.341,.034,.273),V(-.341,.193,.273),.031);
        M.Bar(GoldLeaf,V(-.217,.082,.813),V(.361,.102,.869),.019,.011);
        M.Bar(Ivory,V(-.199,.084,.736),V(.319,.104,.782),.013,.013);
        M.Sphere(GoldLeaf,V(.176,.11,.831),P(.078,.011,.034),12);
        M.Ring(GoldLeaf,Motor+Y*S*.146,Y,.079,.008,16);
        const P Axis=P(S*.542,0,.833).GetSafeNormal(),Top=Motor+Axis*.393;
        M.Tube(Gun,Motor,Top,.084,.104,14);
        for (int K=0;K<7;K++)
        {
            const P Base=Motor+Axis*(.146+.033*K);
            M.Rod(K%2?Alloy:Grey,Base,Base+Axis*.017,.113,14);
        }
        M.Rod(GoldLeaf,Top-Axis*.051,Top,.113,14);
        M.Rod(Grey,Top,Top+Axis*.019,.081,14);
        for (double U:{-1.,1.})
        {
            M.Rod(Bright,Motor+Y*.124+X*.041*U,Top+Y*.119+X*.039*U,.009);
            M.Rod(Bright,Motor-Y*.124+X*.041*U,Top-Y*.119+X*.039*U,.009);
        }
        M.Rod(Alloy,Top,Top+Y*S*.166,.036);
        M.Rod(Alloy,Top+Y*S*.166,V(.194*S,.166,.266),.034);
        M.Tube(Bright,V(.194*S,.166,.266),V(-.681,.159,.231),.034,.046,10);
        M.Rod(Black,V(-.681,.159,.231),V(-.701,.159,.231),.041);
        M.Rod(Ivory,V(-.534,.067,.616),V(-.534,.122,.616),.119,18);
        HistoricGrid::Number(M,V(-.534,.127,.616),Y*S,Z,.107,12,Black);
        M.Rod(Carbon,V(-.434,.054,.661),V(-.677,.076,.417),.013);
        if (D.Kit) M.Press(Chestnut,V(-.756,.157,.556),P(.367,.146,.234),.056,.49);
    }
    Bars.Rod(Gun,P(.516,0,.919),P(.677,0,.916),.093,14);
    Bars.Rod(GoldLeaf,P(.663,0,.916),P(.711,0,.916),.109,16);
    Bars.Rod(Orange,P(.703,0,.916),P(.723,0,.916),.087,16);
    D.Add(SteeredBulbs).Sphere(FFinish(255,218,161,EMat::Lamp),P(.719,0,.916),P(.031,.081,.081),14);
    M.Rod(Paint,P(-.414,0,.637),P(-.904,0,.796),.021);
    M.Rod(Scarlet,P(-.934,0,.793),P(-.887,0,.793),.041,10);
    D.Add(BrakeLamp).Rod(RedHot,P(-.951,0,.793),P(-.933,0,.793),.047,10);
    D.BikeRider(Chestnut,Hip,Head,Grip,Foot,.963);
    D.Eye=Head+P(.141,0,.041);
    D.SmallConsole(Grip);
}
}

void FDesign::SpecialtyBike()
{
    if (Is(TEXT("maxiscoot"))) Specialty::Arcade(*this);
    else if (Is(TEXT("paddlebike"))) Specialty::Sirocco(*this);
    else Specialty::Dynamo(*this);
}
}
