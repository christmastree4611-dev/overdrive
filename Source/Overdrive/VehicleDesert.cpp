#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Badlands {
static void RunningGear(FDesign& D,bool Heavy)
{
    FMesh& M=D.Add();
    const auto Coil=D.Livery?D.Accent:Heavy?FFinish(116,255,165):Amber;
    for (int I=0;I<4;I++)
    {
        const double Sign=I%2?1.:-1.,Side=I<2?1.:-1.;
        const P Tire=D.Hub(I),Base(Tire.X,Sign*(Heavy?.467:.249),D.R*(Heavy?1.133:.939));
        const P Tower=Base+P(-Side*(Heavy?.671:.258),Sign*(Heavy?.094:.037),Heavy?.898:.474);
        const P Frame=Base-X*Side*(Heavy?1.037:.817);
        const double Bar=Heavy?.074:.041;
        M.Rod(Gun,Base+X*.317*Side,Frame,Bar,12);
        M.Rod(Grey,Base+X*.169*Side,Tower,Bar,12);
        M.Rod(Grey,Frame,Tower,Bar,12);
        M.Rod(Heavy?Gun:D.Paint,Tower,P(Tower.X,0,Tower.Z),Bar,12);
        M.Rod(Gun,Frame,Frame*P(1,0,1),Bar,12);
        FMesh& Arms=D.Add(static_cast<EChannel>(LinkFL+I),Base);
        for (double T:{-1.,1.})
        {
            const P Joint=Base+P(Side*(Heavy?-.243:-.126)+(Heavy?.483:.361)*T,0,0);
            Arms.Rod(Heavy?Carbon:Alloy,Joint-Z*Bar*.81,Tire-Z*Bar*1.17,Bar,10);
            Arms.Rod(Heavy?Grey:Gun,Joint+Z*Bar*2.29,Tire+Z*Bar*2.48,Bar*.819,10);
        }
        Arms.Rod(Carbon,Base,Tire,Bar*1.337,12);
        Arms.Rod(Grey,Tire-Z*Bar*1.158,Tire+Z*Bar*2.717,Bar*2.77,12);
        FMesh& Strut=D.Add(static_cast<EChannel>(LinkFL+I),Tower);
        for (double T:{-1.,1.})
        {
            const P Offset=X*(Bar*1.313*T);
            const P Top=Tower+Offset,End=Tire+Offset;
            const P Eyelet=FMath::Lerp(Top,End,Heavy?.682:.766);
            Strut.Rod(Alloy,Top,End,Bar*.727,10);
            Strut.Rod(T>0.?Red:Gold,Top,FMath::Lerp(Top,Eyelet,.611),Bar*1.041,12);
            if (T<0.)
                for (int K=0;K<9;K++)
                    Strut.Rod(Coil,FMath::Lerp(Top,Eyelet,.129+.086*K),FMath::Lerp(Top,Eyelet,.177+.086*K),Bar*1.481,10);
            Strut.Rod(Gun,Eyelet,FMath::Lerp(Top,End,.781),Bar*1.199,10);
        }
    }
}
static void Dervish(FDesign& D)
{
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(255,179,39);
    const P Hip(-.091,0,.594),Head(-.347,0,1.229),Grip(.204,.171,.986),Foot(.776,.143,.557);
    RunningGear(D,false);
    M.Loft(Carbon,{{-2.363,.53,.392,.069},{-1.127,.439,.486,.094},
        {-.631,.354,.527,.093},{.581,.37,.497,.093},{1.173,.407,.346,.063},
        {2.091,.541,.239,.057},{2.434,.606,.141,.051}},.381);
    M.Loft(Paint,{{-.963,.679,.257,.194},{-.621,.619,.444,.213},{-.399,.529,.483,.103},
        {.213,.483,.467,.091},{.471,.643,.411,.207},{.886,.707,.371,.177},
        {1.443,.74,.237,.113},{2.039,.729,.209,.081},{2.501,.679,.139,.047}},.569);
    M.Loft(Ink,{{.703,.884,.067,.019},{1.339,.864,.099,.021},
        {1.793,.833,.097,.019},{2.436,.737,.054,.026}},.519);
    M.Press(Carbon,P(2.447,0,.667),P(.15,.437,.224),.049,.581);
    M.Bar(Black,P(2.439,-.347,.579),P(2.439,.347,.579),.084,.051);
    M.Rod(Carbon,P(-.519,-.374,1.516),P(-.519,.374,1.516),.049,12);
    M.Rod(Black,P(.09,-.324,1.508),P(.09,.324,1.508),.044,12);
    M.Press(Leather,P(-.614,0,.843),P(.171,.567,.756),.096,.377);
    M.Press(Carbon,P(-1.596,0,.626),P(1.117,.776,.501),.117,.522);
    M.Loft(Grey,{{-2.285,.616,.117,.133},{-2.026,.666,.259,.257},
        {-1.417,.683,.348,.257},{-1.187,.691,.207,.173}},.614);
    M.Rod(Bright,P(-1.079,-.438,.971),P(-1.079,.438,.971),.141,18);
    M.Bar(Paint,P(-2.289,-.577,.501),P(-2.289,.577,.501),.084,.084);
    M.Bar(Scarlet,P(-2.418,-.163,.581),P(-2.418,.163,.581),.044,.054);
    M.Bar(Black,P(-2.367,-.236,.581),P(-2.367,.236,.581),.094,.107);
    Stops.Bar(RedHot,P(-2.447,-.147,.581),P(-2.447,.147,.581),.019,.041);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        const P Post=V(-.521,.387,1.514),Top=V(.09,.349,1.507),Nose=V(1.307,.386,.917);
        const P Lower=V(-.697,.519,.413),Rail=V(.531,.477,.43);
        M.Rod(Paint,Post,Top,.046,12);
        M.Rod(Gun,Post,Lower,.044);
        M.Rod(Paint,Top,Nose,.033,12);
        M.Rod(Carbon,Nose,V(1.391,.261,.961),.037,10);
        M.Rod(Gun,Nose,V(2.409,.197,.561),.034);
        M.Rod(Alloy,Nose,V(2.053,.241,.47),.031);
        M.Rod(Carbon,Top,Rail,.037);
        M.Rod(Paint,Post,V(-2.171,.437,.491),.041,12);
        M.Rod(Carbon,V(-2.293,.536,.509),Lower,.041);
        M.Rod(Black,V(-.629,.464,1.039),V(.917,.394,.486),.036);
        M.Rod(Black,Lower,V(.561,.331,1.31),.036);
        M.Rod(Grey,V(-.561,.403,1.314),V(-.654,-.461,.528),.029);
        M.Rod(Black,Lower,Rail,.051);
        M.Rod(Grey,Rail,V(2.467,.177,.607),.034);
        M.Rod(Alloy,V(-.743,.477,.69),V(-.873,.823,.673),.036);
        M.Rod(Alloy,V(-.873,.823,.673),V(.481,.837,.641),.036);
        M.Rod(Alloy,V(.481,.837,.641),V(.771,.38,.666),.036);
        M.Rod(Grey,V(-.267,.826,.654),V(.099,.49,.389),.023);
        M.Foil(Paint,V(-.698,.519,.541),V(.633,.495,.546),V(.49,.423,.867),V(-.613,.471,1.034),.035,Y);
        M.Foil(Ink,V(-.668,.541,.564),V(.567,.51,.569),V(.471,.487,.653),V(-.654,.53,.691),.027,Y);
        HistoricGrid::Number(M,V(-.261,.526,.807),Y*S,Z,.168,91,Carbon);
        M.Rod(Gun,V(.557,.343,1.311),V(.513,.581,1.369),.019);
        M.Press(Paint,V(.486,.591,1.371),P(.147,.169,.091),.037,.763);
        M.Press(Glass,V(.409,.599,1.377),P(.019,.137,.079),.01,.731);
        M.Rod(Black,V(1.523,.231,.877),V(1.799,.226,.861),.089,12);
        M.Rod(Ice,V(1.794,.225,.862),V(1.821,.222,.861),.07,12);
        M.Bar(Ice,V(2.531,.036,.651),V(2.523,.179,.707),.021,.039);
        M.Bar(Black,V(-1.079,.261,.779),V(-1.079,.261,1.103),.051,.051);
        M.Ring(Carbon,V(-1.079,.264,.971),Y,.139,.019,16);
        for (int K=0;K<4;K++)
        {
            const P Pipe=V(-1.363-.143*K,.276,.797);
            M.Rod(Grey,Pipe,Pipe+V(-.069,.149,.193),.047,10);
            M.Rod(Bright,Pipe+V(-.069,.149,.193),V(-2.216,.484,.937),.039,10);
            M.Rod(Gun,Pipe,Pipe+V(0,-.103,.317),.051,10);
            M.Tube(Alloy,Pipe+V(0,-.103,.314),Pipe+V(0,-.119,.379),.047,.063,12);
            M.Rod(Shadow,Pipe+V(0,-.119,.376),Pipe+V(0,-.122,.386),.051,10);
        }
        M.Tube(Gun,V(-2.061,.458,.959),V(-2.483,.476,.916),.114,.084,16);
        M.Rod(Bright,V(-2.416,.476,.927),V(-2.497,.477,.916),.093,16);
        M.Rod(Shadow,V(-2.483,.477,.916),V(-2.514,.477,.914),.079,14);
        M.Bar(Carbon,V(-1.716,.517,.61),V(-2.133,.558,1.296),.059,.103);
        M.Foil(Paint,V(-2.469,0,1.437),V(-1.997,0,1.279),V(-1.971,.944,1.271),V(-2.451,.944,1.427),.064);
        M.Foil(Ink,V(-2.478,0,1.476),V(-2.247,0,1.391),V(-2.227,.934,1.389),V(-2.464,.937,1.469),.023);
        M.Press(Carbon,V(-2.243,.926,1.371),P(.611,.039,.289),.02,.489);
        if (D.Kit) M.Bar(Ink,V(-2.481,.949,1.482),V(-1.994,.949,1.311),.019,.073);
    }
    if (D.Kit)
    {
        M.Rod(Grey,P(-1.146,-.381,.889),P(-1.331,-.443,2.23),.011,8);
        M.Foil(Ink,P(-1.329,-.443,2.221),P(-1.3,-.436,2.047),P(-1.703,-.443,2.187),P(-1.756,-.445,2.222),.013,Y);
    }
    HistoricGrid::Seat(D,M,Hip,Head,Grip,Foot,.986,Paint);
}

static void Frazil(FDesign& D)
{
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:White;
    const P Seat(-.166,0,.829),Head(.157,0,1.446),Fork(.436,0,1.087),Grip(.394,.343,1.17);
    FMesh& M=D.Add(),&Stops=D.Add(BrakeLamp),&Bar=D.Handlebar(Fork);
    Outrigger::Track(D);
    M.Loft(Carbon,{{-1.354,.461,.093,.047},{-1.116,.492,.169,.04},
        {-.414,.514,.176,.093},{-.189,.51,.174,.146},{.151,.563,.171,.237},{.34,.764,.138,.164}},.41);
    M.Loft(Paint,{{-1.383,.519,.121,.037},{-1.111,.541,.166,.047},
        {-.536,.66,.167,.181},{-.294,.709,.181,.177},{.071,.773,.184,.149},
        {.364,.897,.171,.103},{.463,.964,.093,.041}},.471);
    M.Loft(Leather,{{-.803,.727,.103,.028},{-.537,.837,.151,.067},
        {-.179,.819,.143,.071},{.161,.867,.143,.064},{.347,.961,.106,.041}},.467);
    M.Press(Scarlet,P(-1.359,0,.489),P(.054,.191,.043),.019);
    Stops.Press(RedHot,P(-1.386,0,.497),P(.031,.163,.039),.013);
    M.Rod(Grey,P(.031,-.18,.561),P(.031,.18,.561),.139,18);
    M.Rod(Carbon,P(.033,-.19,.561),P(.033,.19,.561),.111,16);
    M.Rod(Ink,P(.033,-.197,.561),P(.033,.197,.561),.058,12);
    M.Rod(Gun,P(.299,0,.783),Fork,.061);
    M.Loft(Paint,{{.454,.931,.126,.137},{.539,.929,.153,.169},
        {.633,.923,.126,.097},{.711,.913,.109,.054}},.469);
    M.Bar(Black,P(.696,-.124,.947),P(.696,.124,.947),.093,.103);
    M.Bar(Ice,P(.739,-.098,.963),P(.739,.098,.963),.016,.031);
    M.Bar(Ice,P(.741,-.049,.928),P(.741,.049,.928),.017,.019);
    const P Base=D.Hub(0);
    FMesh& Upright=D.Add(LinkFL,Fork),&Ski=D.Add(SkiL,Base);
    const P Pivot(-.24,0,.523);
    FMesh& Stay=D.Add(LinkRL,Pivot);
    auto Edge=[](double U,double V){
        const double Lift=Ease((U-.649)/.351);
        return P(-.422+1.013*U,V*.141*(1.-.719*Lift),-.256+.014*V*V+.281*Lift*Lift+.091*Ease((.189-U)/.189));};
    Ski.Surface(Paint,26,8,[&](double U,double V){return Edge(U,V*2.-1.);},[](double,double){return Z;});
    Ski.Surface(Gun,26,8,[&](double U,double V){return Edge(U,V*2.-1.)-Z*.021;},[](double,double){return -Z;});
    Ski.Rod(Black,P(-.344,0,-.253),P(.326,0,-.259),.019);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        const P Tip=Base+Y*.083*S,Top=Fork+Y*.073*S,Palm=Grip*P(1,S,1);
        Upright.Rod(Bright,Tip,Top,.026,12);
        Upright.Rod(Gold,FMath::Lerp(Tip,Top,.359),Top,.039,12);
        Upright.Rod(Grey,Tip,FMath::Lerp(Tip,Top,.147),.039,10);
        Upright.Rod(Black,Top,Fork,.037,10);
        Upright.Rod(Grey,Tip,Base,.051,10);
        Upright.Bar(Ink,Tip+Y*.017*S,FMath::Lerp(Tip,Top,.277)+Y*S*.021,.061,.104);
        Ski.Surface(Ink,26,1,[&](double U,double T){return Edge(U,S)-Z*.019*T;},[&](double,double){return Y*S;});
        Ski.Bar(Grey,V(0,.078,.024),V(-.193,.079,-.244),.043,.039);
        Ski.Bar(Black,V(0,.067,.011),V(.221,.081,-.231),.026,.041);
        Ski.Bar(Ink,V(.191,.066,-.241),V(.427,.039,.063),.024,.037);
        Ski.Rod(Ink,V(.427,.039,.063),V(.576,.027,.003),.019,10);
        Bar.Rod(Alloy,Fork,Palm,.021);
        Bar.Rod(Black,Palm-Y*.098*S,Palm+Y*.054*S,.027);
        Bar.Rod(Grey,Palm-Y*.129*S,Palm+X*.074,.01,7);
        Bar.Press(Paint,Palm+X*.081,P(.047,.236,.107),.019,.661);
        Bar.Bar(Ink,Palm+V(.107,.081,.017),Palm+V(.107,-.073,-.024),.013,.039);
        M.Rod(Grey,V(-.113,.114,.459),V(-.113,.286,.459),.031);
        M.Press(Charcoal,V(-.179,.214,.439),P(.314,.131,.051),.017,.414);
        M.Foil(Ink,V(-.501,.167,.571),V(-.073,.167,.671),V(.104,.179,.848),V(-.37,.163,.784),.024,Y);
        M.Foil(Paint,V(-.043,.168,.586),V(.34,.152,.714),V(.467,.149,.954),V(.144,.176,.821),.043,Y);
        M.Bar(Carbon,V(.009,.198,.687),V(.379,.18,.863),.019,.054);
        M.Bar(White,V(.108,.206,.702),V(.324,.189,.813),.011,.023);
        const P Back=V(-1.019,.164,.743);
        M.Tube(Grey,V(-.309,.144,.561),Back,.047,.079,12);
        M.Rod(Gun,Back,Back-X*.066,.073,14);
        M.Rod(Shadow,Back-X*.061,Back-X*.071,.057,12);
        M.Bar(Grey,Back,V(-1.121,.127,.516),.033,.041);
        M.Bar(Carbon,V(-.917,.139,.746),V(-.498,.164,.641),.04,.116);
        Stay.Bar(Gun,Pivot+Y*.074*S,V(-.773,.126,.117),.073,.044);
        Stay.Rod(Red,Pivot+Y*.117*S,V(-.609,.091,.183),.034);
        if (D.Kit) M.Rod(Ink,V(-1.331,.161,.536),V(-.863,.177,.594),.036);
    }
    D.BikeRider(Paint,Seat+Z*.127,Head,Grip,P(-.129,.227,.512),.993);
    D.Eye=Head+P(.127,0,.037);
    D.SmallConsole(Grip);
}

static void Rampart(FDesign& D)
{
    RunningGear(D,true);
    FMesh& M=D.Add(),&Windows=D.Add(Outside),&Stops=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:FFinish(119,252,192);
    M.Loft(Gun,{{-2.586,1.401,.453,.119},{-1.841,1.26,.587,.191},{-1.127,1.166,.677,.209},
        {1.119,1.166,.677,.209},{1.897,1.247,.583,.192},{2.603,1.427,.516,.153}},.393);
    M.Loft(Paint,{{-2.634,1.991,.579,.271},{-2.411,1.937,.923,.447},{-1.461,1.901,.983,.524},
        {1.587,1.934,.981,.511},{2.314,1.974,.909,.414},{2.621,2.043,.694,.274}},.443,22);
    M.Loft(Ink,{{-2.631,2.361,.589,.156},{-2.353,2.363,.96,.177},
        {1.719,2.394,.966,.161},{2.321,2.337,.879,.146},{2.631,2.239,.491,.113}},.449,20);
    M.Loft(Paint,{{-2.547,2.669,.683,.47},{-2.33,2.714,.924,.661},{-1.77,2.706,.94,.69},
        {.717,2.777,.907,.659},{1.264,2.814,.911,.571},{1.397,2.783,.897,.506}},.419,20);
    M.Loft(Ink,{{-2.411,3.281,.641,.094},{-2.181,3.357,.911,.103},
        {1.296,3.389,.927,.111},{1.836,3.299,.881,.099},{2.193,3.196,.689,.069}},.437);
    Windows.Loft(Glass,{{1.367,2.843,.914,.426},{2.023,2.841,.871,.391},
        {2.279,2.747,.854,.312},{2.491,2.644,.733,.146}},.377);
    Windows.Bar(White,P(2.091,0,3.231),P(2.489,0,2.504),.051,.061);
    M.Press(Black,P(2.577,0,1.903),P(.211,1.531,.537),.147,.591);
    M.Bar(Bright,P(2.687,-.584,1.769),P(2.687,.584,1.769),.051,.046);
    M.Bar(Bright,P(2.682,-.586,2.036),P(2.682,.586,2.036),.049,.044);
    for (int K=-5;K<=5;K++)
    {
        const double Out=K*.099;
        const bool Upper=(K%2==0);
        const double Edge=Upper?2.049:1.762;
        M.Foil(White,P(2.698,Out-.091,Edge),P(2.698,Out+.091,Edge),
            P(2.713,Out+.021,Edge+(Upper?-.176:.164)),P(2.711,Out-.019,Edge+(Upper?-.176:.164)),.023,X);
    }
    M.Rod(Gun,P(2.649,-1.077,1.491),P(2.649,1.077,1.491),.081,14);
    M.Rod(Carbon,P(-2.644,-1.074,1.496),P(-2.644,1.074,1.496),.079,14);
    M.Press(Grey,P(-2.413,0,2.51),P(.369,1.597,1.494),.119,.467);
    M.Press(Paint,P(-2.592,0,2.517),P(.063,1.504,1.431),.029,.429);
    M.Press(Glass,P(-2.633,0,2.871),P(.046,1.347,.561),.019,.519);
    M.Bar(Grey,P(-2.679,0,1.826),P(-2.679,0,3.194),.024,.046);
    for (double S:{-1.,1.})
    {
        auto V=[&](double Long,double Out,double Up){return P(Long,S*Out,Up);};
        M.Bar(Carbon,V(-2.284,.641,1.291),V(2.236,.641,1.314),.093,.111);
        M.Bar(White,V(-2.413,.947,2.491),V(1.837,.946,2.491),.041,.054);
        M.Bar(White,V(-2.417,.957,2.234),V(1.827,.966,2.234),.061,.059);
        M.Bar(Ink,V(1.806,.947,2.371),V(2.589,.553,2.218),.176,.144);
        M.Bar(Paint,V(1.926,.831,3.231),V(2.413,.769,2.46),.091,.081);
        M.Bar(Grey,V(1.584,.887,2.367),V(1.566,.864,3.291),.084,.079);
        M.Bar(Carbon,V(1.603,.849,2.409),V(2.353,.793,2.496),.069,.089);
        for (int I=0;I<4;I++)
        {
            const P Window=V(-1.891+I*1.016,.911,2.893);
            M.Press(Charcoal,Window,P(.961,.111,.648),.051,.456);
            M.Press(Glass,Window+Y*.039*S,P(.884,.069,.593),.033,.449);
            M.Bar(Grey,Window+V(-.439,.076,-.061),Window+V(.436,.076,-.061),.026,.041);
            if (D.Kit)
                for (int J=-1;J<=1;J++) M.Bar(Grey,Window+V(.243*J,.093,-.289),Window+V(.243*J,.093,.284),.036,.041);
        }
        for (int I=0;I<6;I++)
        {
            const P Star=V(-1.84+.67*I,.991,2.019);
            M.Foil(Ink,Star-X*.156,Star+Z*.191,Star+X*.159,Star-Z*.191,.024,Y);
            M.Foil(White,Star+V(-.104,.018,0),Star+V(0,.018,.129),Star+V(.103,.018,0),Star+V(0,.018,-.127),.017,Y);
        }
        HistoricGrid::Number(M,V(.141,1.026,2.046),Y*S,Z,.326,13,Carbon);
        for (double Axle:{-D.W,D.W})
        {
            auto Arc=[&](double U,double R){
                const double T=1.57+(U-.5)*1.801;
                return V(Axle+R*FMath::Cos(T),1.,.918+R*FMath::Sin(T));};
            M.Surface(Carbon,20,1,[&](double U,double T){return Arc(U,.971+.091*T);},
                [&](double,double){return S*Y;});
            M.Surface(Gun,20,1,[&](double U,double T){return Arc(U,.993)+Y*S*(.183*T-.07);},
                [](double,double){return Z;});
        }
        M.Bar(Grey,V(1.614,.969,2.674),V(1.66,1.231,2.897),.041,.039);
        M.Press(Paint,V(1.673,1.241,2.921),P(.224,.193,.307),.059,.599);
        M.Press(Glass,V(1.553,1.231,2.923),P(.029,.159,.247),.014,.541);
        M.Bar(Carbon,V(2.111,.347,1.313),V(2.616,.961,1.481),.103,.119);
        M.Bar(Carbon,V(-2.113,.341,1.367),V(-2.621,.961,1.484),.103,.117);
        M.Rod(Bright,V(2.426,.641,2.169),V(2.666,.709,2.147),.189,20);
        M.Rod(Gun,V(2.649,.704,2.149),V(2.69,.723,2.142),.153,18);
        M.Rod(Ice,V(2.686,.721,2.143),V(2.709,.727,2.141),.122,16);
        M.Bar(Orange,V(2.476,.819,1.896),V(2.527,.833,2.033),.057,.073);
        M.Press(Scarlet,V(-2.564,.791,2.149),P(.129,.199,.371),.054,.579);
        Stops.Press(RedHot,V(-2.637,.787,2.149),P(.043,.144,.267),.023);
        M.Rod(Grey,V(-.863,.356,1.277),V(-.613,.919,1.212),.141,16);
        M.Tube(Bright,V(-.579,.873,1.222),V(-.903,1.291,1.433),.099,.139,16);
        M.Rod(Shadow,V(-.897,1.289,1.431),V(-.921,1.317,1.445),.107,16);
        if (D.Kit)
        {
            M.Bar(Paint,V(-1.763,.714,3.249),V(-2.117,.739,3.654),.081,.146);
            M.Foil(Ink,V(-2.549,0,3.774),V(-1.928,0,3.578),V(-1.891,1.271,3.574),V(-2.523,1.297,3.776),.063);
        }
    }
    D.Cabin(.834,2.464,2.889,1.756,2.527);
    D.GlazedCabin(.819,2.516,1.411);
}
}

void FDesign::DesertSpecial()
{
    if (Is(TEXT("sandrail"))) Badlands::Dervish(*this);
    else if (Is(TEXT("snowbike"))) Badlands::Frazil(*this);
    else Badlands::Rampart(*this);
}
}
