#include "VehicleFlightRig.h"
#include "VehicleMirrors.h"

namespace OD::Coachwork {
namespace Endurance {
static void Vacua(FDesign& D)
{
    FMesh& M=D.Add(),&Wind=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    FMesh& Blades=D.Add(FanGlow),&Seals=D.Add(FanSkirt);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(239,214,147);
    M.Loft(Carbon,{{-2.227,.143,.967,.047},{-1.974,.141,.989,.076},
        {-1.501,.129,.671,.091},{1.637,.139,.706,.076},
        {2.064,.126,.977,.059},{2.271,.101,.734,.031}},.347);
    M.Loft(Paint,{{-2.201,.487,.676,.373},{-1.836,.467,.707,.359},
        {-1.131,.421,.636,.334},{-.467,.371,.557,.287},
        {.509,.334,.556,.241},{.981,.319,.467,.221},
        {1.641,.266,.341,.147},{2.164,.239,.296,.094}},.614);
    Wind.Loft(Glass,{{-1.339,.701,.426,.131},{-.699,.789,.523,.193},
        {-.201,.791,.513,.243},{.296,.736,.497,.243},{.761,.671,.451,.167},
        {1.391,.477,.396,.069}},.769,24);
    M.Loft(Carbon,{{-1.753,.791,.371,.119},{-1.339,.844,.394,.137},
        {-.463,.969,.383,.071},{-.114,1.004,.297,.061},{.246,.969,.234,.041}},.583);
    D.Cabin(.484,.541,.807,.103,.883,true);
    D.GlazedCabin(.456,.521,-.499,true);
    M.Press(Paint,P(-2.121,0,.49),P(.231,1.953,.727),.071);
    M.Press(Shadow,P(-2.229,0,.491),P(.109,1.934,.679),.043,.47);
    M.Bar(Scarlet,P(-2.289,-.817,.846),P(-2.289,.817,.846),.017,.033);
    Stop.Bar(RedHot,P(-2.303,-.817,.846),P(-2.303,.817,.846),.019,.049);
    Blades.Bar(Plasma,P(-2.291,-.933,.166),P(-2.291,.933,.166),.019,.029);
    M.Bar(Gun,P(1.997,-.914,.161),P(1.997,.914,.161),.143,.089);
    M.Loft(Carbon,{{1.324,.184,.739,.047},{1.911,.199,.971,.093},
        {2.199,.187,.941,.08},{2.263,.171,.849,.071}},.391);
    M.Press(Shadow,P(2.167,0,.234),P(.041,.539,.167),.017);
    for (int K=-5;K<=5;K++)
        M.Bar(Grey,P(2.197,.043*K,.186),P(2.19,.043*K,.286),.011,.013);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const P Intake=V(-2.297,.369,.489);
        M.Rod(Carbon,Intake+X*.143,Intake,.334,28);
        M.Ring(Bright,Intake,X,.329,.021,32);
        M.Rod(Shadow,Intake+X*.044,Intake-X*.014,.312,32);
        M.Ring(Band,Intake-X*.017,X,.296,.009,24);
        Blades.Ring(Plasma,Intake-X*.029,X,.293,.013,24);
        FMesh& Fan=D.Add(S<0.?FanWheelL:FanWheelR,Intake-X*.029);
        Fan.Rod(Gun,-X*.016,X*.06,.087,16);
        Fan.Tube(Paint,-X*.011,-X*.091,.081,.034,16);
        for (int K=0;K<9;K++)
        {
            auto Point=[&](double Offset,double Length,double Depth){
                return FQuat(X,Tau*(K+Offset)/9.).RotateVector(Z*Length)+X*Depth;};
            Fan.Foil(Alloy,Point(0.,.051,.019),Point(.611,.051,-.011),
                Point(.246,.281,-.031),Point(-.131,.281,.006),.011,X);
            Fan.Bar(Paint,Point(.249,.281,-.031),Point(-.131,.281,.006),.017,.013);
        }
        // Each side pod has separate front and rear fender arches and a
        // narrow waist. A second articulated skirt seals the underfloor.
        auto Skin=[&](double U,double T)
        {
            const double V0=FMath::Abs(U*D.A);
            const double Ridge=Bell((V0-D.W)/.631);
            const double Shoulder=U<0.?Lerp(.436,.817,Ease(-U*2.316)):
                .439-.273*Ease(U);
            const double Rise=FMath::Max(Shoulder+.043,.323+Ridge*.499);
            const double Height=Lerp(Shoulder,Rise,Ease(T*1.537))-.057*T*T;
            const double Width=Lerp(.457,.911+.106*Ridge,T);
            return V(U*D.A,Width,Height);
        };
        M.Surface(Paint,64,9,[&](double U,double T){return Skin(U*2.-1.,T);},[](double,double){return Z;});
        M.Surface(Paint,12,3,[&](double U,double T)
        {
            const P Top=Skin(1.,U);
            return FMath::Lerp(Top,V(2.224,Top.Y*S,.126),T);
        },[](double,double){return X;});
        M.Surface(Gun,16,2,[&](double U,double T)
        {
            const P Top=Skin(.521+.479*U,.011);
            return FMath::Lerp(Top,V(Top.X,.289,.191),T);
        },[&](double,double){return -Y*S;});
        M.Surface(Band,64,2,[&](double U,double T){return Skin(U*2.-1.,.417+.081*T)+Z*.011;},[](double,double){return Z;});
        for (int J=0;J<72;J++)
        {
            auto Row=[&](double T){
                const double U=T/36.-1.;
                P Upper=Skin(U,1.);
                const double Offset=FMath::Abs(U*D.A)-D.W;
                const bool Wheel=FMath::Abs(Offset)<.416;
                const double Low=Wheel?D.R+FMath::Sqrt(FMath::Max(0.,.168-Offset*Offset)):.17;
                return P(Upper.X,Upper.Y,FMath::Min(Upper.Z,Low));};
            const P Lower=Row(J),Next=Row(J+1);
            M.Quad(Paint,Lower,Next,Skin((J+1)/36.-1.,1.),Skin(J/36.-1.,1.),Y*S);
            M.Quad(Carbon,Lower,Next,Next-Y*S*.219,Lower-Y*S*.221,-Z);
        }
        M.Foil(Gun,V(-.897,.949,.191),V(.891,.926,.151),V(.751,.919,.434),V(-.864,.927,.481),.051,Y);
        HistoricGrid::Number(M,V(-.031,.973,.324),Y*S,Z,.123,26,Carbon);
        M.Bar(Band,V(-.841,.967,.179),V(.843,.961,.167),.041,.029);
        Seals.Block(Rubber,V(0,.954,.14),P(1.711,.049,.129));
        Blades.Bar(Plasma,V(-.846,.986,.136),V(.849,.986,.141),.019,.021);
        M.Bar(Band,V(-1.739,.957,.741),V(-.554,.391,.933),.057,.061);
        M.Bar(Carbon,V(-.719,.463,.919),V(-.639,.541,.523),.044,.053);
        for (int J=0;J<4;J++)
        {
            const double T=.549+.039*J;
            M.Bar(Carbon,Skin(T,.471)+Z*.047,Skin(T,.901)+Z*.031,.057,.051);
        }
        M.Loft(Gun,{{1.714,.404,.171,.061,S*.724},{1.931,.354,.209,.116,S*.733},
            {2.214,.269,.193,.096,S*.716},{2.256,.224,.189,.071,S*.711}},.511);
        auto Headlight=[&](double U,double T){
            return Skin(.757+.241*U,.714-.317*U+.146*T)+Z*.019;};
        M.Surface(Carbon,14,4,Headlight,[](double,double){return Z;});
        M.Surface(Ice,14,2,[&](double U,double T){
            return Headlight(U,.184+.431*T)+Z*.011;},[](double,double){return Z;});
        M.Bar(Ice,V(2.267,.693,.273),V(2.269,.897,.257),.033,.037);
        M.Bar(Band,V(2.274,.197,.099),V(2.291,.771,.103),.041,.019);
        WingMirror::Race(D,M,V(.708,.587,.553),V(.941,.816,.799),D.Eye,P(.173,.206,.097),Paint);
        M.Bar(Scarlet,V(-2.289,.851,.269),V(-2.289,.862,.714),.031,.051);
        Stop.Bar(RedHot,V(-2.311,.853,.267),V(-2.311,.863,.711),.024,.059);
        if (D.Kit) M.Foil(Band,V(-2.243,.911,.674),V(-1.614,.97,.719),
            V(-2.014,.936,1.016),V(-2.263,.921,1.066),.041,Y);
    }
}

static void Skylance(FDesign& D)
{
    FMesh& M=D.Add(),&Wind=D.Add(Outside);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(212,84,27);
    M.Loft(Paint,{{-5.931,1.459,.221,.214},{-4.826,1.437,.494,.414},
        {-2.674,1.416,.784,.617},{-.497,1.422,.986,.737},
        {1.117,1.311,.839,.637},{2.993,1.336,.629,.439},
        {4.346,1.381,.411,.311},{5.213,1.419,.249,.217},
        {6.376,1.411,.031,.031}},.651,22);
    M.Loft(Carbon,{{-1.719,1.113,.793,.421},{.634,1.064,.804,.457},
        {2.687,1.229,.613,.364},{4.241,1.344,.448,.217},
        {5.579,1.393,.197,.119},{6.393,1.391,.024,.026}},.703);
    Wind.Loft(Glass,{{.994,1.836,.541,.103},{1.386,2.031,.609,.341},
        {2.101,2.091,.579,.419},{2.681,2.029,.556,.441},
        {3.193,1.947,.486,.341},{3.971,1.713,.429,.106}},.781);
    M.Loft(Paint,{{-.513,2.057,.316,.077},{.681,2.083,.466,.251},
        {1.169,2.106,.558,.264},{1.477,2.071,.511,.273}},.764);
    D.Cabin(.557,1.787,2.183,2.393,3.249,true);
    D.GlazedCabin(.531,1.831,1.719,true);
    Flight::Wing(D,P(-.611,0,1.464),D.B,4.743,1.271,-2.671,-.113,Paint,.093,true);
    Flight::Landing(D,1.197,-2.631,1.396,3.085,.341);
    const P Center=GyroBase();
    M.Rod(Gun,Center-Z*.147,Center+Z*.139,.531,18);
    M.Ring(Stripe,Center+Z*.137,Z,.444,.027,20);
    FMesh& Mast=D.Add(GyroMast,Center);
    Mast.Rod(Alloy,O,Z*1.451,.111,16);
    Mast.Rod(Grey,O,Z*.643,.226,16);
    Mast.Rod(Stripe,Z*.593,Z*.731,.237,16);
    Mast.Rod(Grey,Z*1.131,Z*1.451,.161,14);
    FMesh& Blades=D.Add(GyroBlade,Center);
    Blades.Rod(Gun,-Z*.146,Z*.106,.273,18);
    Blades.Sphere(Paint,Z*.097,P(.387,.387,.103),16);
    for (int K=0;K<4;K++)
    {
        auto V=[&](double Along,double Across,double Rise=0.){
            return FQuat(Z,Tau*K*.25).RotateVector(P(Along,Across,Rise));};
        Blades.Rod(Alloy,V(.194,0),V(1.169,0),.076);
        Blades.Foil(Carbon,V(.691,-.186),V(.731,.157),V(4.951,.121,.03),V(4.996,-.119,.031),.049);
        Blades.Foil(Stripe,V(4.981,-.119,.031),V(4.949,.121,.03),
            V(5.434,.003,.057),V(5.467,-.237,.063),.043);
    }
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Bar(Carbon,V(1.684,.571,2.193),V(1.563,.627,1.783),.059,.071);
        Wind.Bar(Gun,V(1.757,.071,2.497),V(1.691,.547,2.234),.033,.031);
        M.Loft(Paint,{{-5.183,1.431,.367,.414,S*.849},
            {-4.004,1.391,.547,.496,S*.917},{-1.049,1.321,.621,.591,S*1.084},
            {.947,1.314,.543,.497,S*1.114},{1.849,1.273,.393,.437,S*1.069}},.584);
        const P Intake=V(1.886,1.069,1.277);
        M.Press(Shadow,Intake,P(.167,.687,.758),.07,.557);
        M.Bar(Stripe,Intake+V(.076,.266,-.293),Intake+V(.091,.33,.276),.041,.069);
        M.Foil(Paint,V(.276,.591,1.581),V(3.067,.347,1.476),
            V(-.371,2.301,1.574),V(-1.819,2.617,1.514),.089);
        M.Foil(Carbon,V(-5.864,.991,1.673),V(-3.219,.916,1.794),
            V(-5.449,1.797,3.041),V(-6.337,1.806,3.063),.143,Y);
        M.Foil(Stripe,V(-6.119,1.601,2.837),V(-5.083,1.691,2.834),
            V(-5.444,1.807,3.093),V(-6.346,1.811,3.086),.161,Y);
        M.Foil(Paint,V(-5.813,.881,1.534),V(-4.337,.974,1.479),
            V(-5.739,2.516,1.636),V(-6.313,2.739,1.703),.074);
        D.Add(Elevator,V(-5.819,.926,1.504)).Foil(Gun,O,P(-.397,0,.04),
            V(-.591,1.819,.217),V(-.431,1.817,.197),.076);
        M.Rod(Scarlet,V(-6.231,1.811,3.089),V(-6.371,1.811,3.093),.043);
        M.Foil(Carbon,V(-3.876,4.689,1.327),V(-2.911,4.606,1.339),
            V(-3.567,4.813,1.743),V(-4.076,4.839,1.797),.041,Y);
        const P Exhaust=V(-5.861,.846,1.446);
        M.Tube(Grey,Exhaust,Exhaust+X*.946,.363,.46,18);
        M.Rod(Shadow,Exhaust-X*.031,Exhaust+X*.036,.329,16);
        M.Ring(Plasma,Exhaust-X*.033,X,.293,.019,24);
        M.Rod(Orange,Exhaust-X*.039,Exhaust,.159,14);
        FMesh& Flare=D.Add(Flame,Exhaust-X*.037);
        Flare.Tube(Ice,O,-X*1.331,.281,.14,14);
        Flare.Tube(Plasma,-X*1.33,-X*2.613,.144,.009,14);
    }
}

static void Taffy(FDesign& D)
{
    FMesh& M=D.Add(),&Wind=D.Add(Outside);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(255,206,28);
    M.Loft(Paint,{{-3.876,1.199,.097,.076},{-3.381,1.221,.211,.166},
        {-1.894,1.207,.266,.219},{-.797,1.067,.559,.399},
        {-.381,.974,.769,.514},{.781,.899,.873,.524},
        {1.676,.853,.773,.393},{2.331,.851,.559,.343},
        {2.814,.906,.287,.191},{2.916,.936,.067,.076}},.943,24);
    M.Loft(Band,{{-3.414,1.113,.217,.057},{-1.776,1.071,.317,.094},
        {-.419,.916,.773,.119},{.681,.749,.897,.176},
        {1.649,.659,.711,.143},{2.317,.713,.533,.124},
        {2.746,.833,.36,.114}},.97);
    Wind.Loft(Glass,{{-.474,1.117,.606,.284},{.061,1.364,.799,.631},
        {.806,1.434,.907,.714},{1.491,1.371,.917,.704},
        {1.979,1.303,.824,.606},{2.591,1.173,.471,.397},
        {2.771,1.044,.31,.187}},.936,26);
    M.Loft(Paint,{{-1.341,1.434,.217,.191},{-.993,1.633,.439,.336},
        {-.529,1.643,.559,.473},{.073,1.899,.573,.251},
        {.631,2.034,.474,.147},{1.303,2.071,.374,.051}},.751);
    D.Cabin(.761,1.219,1.626,1.463,2.297);
    D.GlazedCabin(.769,1.123,.609);
    Wind.Bar(Carbon,P(1.296,0,2.109),P(2.317,0,1.777),.049,.073);
    Wind.Bar(Band,P(2.317,0,1.777),P(2.831,0,1.166),.049,.057);
    M.Rod(Grey,P(0,0,1.837),P(0,0,2.469),.087,14);
    M.Rod(Gun,P(0,0,2.161),P(0,0,2.346),.219,16);
    FMesh& Disk=D.Add(MainRotor,P(0,0,2.477));
    Disk.Rod(Gun,-Z*.123,Z*.071,.167,14);
    Disk.Sphere(Paint,Z*.063,P(.279,.286,.103),16);
    for (int J=0;J<3;J++)
    {
        auto Blade=[&](double U,double V0){return FQuat(Z,Tau*J/3.).RotateVector(P(U,V0,.011*U));};
        Disk.Bar(Gun,O,Blade(.773,0),.197,.081);
        Disk.Foil(Carbon,Blade(.514,-.147),Blade(.546,.117),
            Blade(3.706,.081),Blade(3.737,-.137),.051);
        Disk.Foil(Band,Blade(3.706,.081),Blade(3.737,-.137),
            Blade(4.156,-.263),Blade(4.227,-.087),.044);
    }
    const P Spinner(-3.773,0,1.541);
    M.Ring(Paint,Spinner,Y,.519,.084,30);
    M.Ring(Band,Spinner,Y,.432,.038,30);
    M.Rod(Gun,Spinner-Y*.117,Spinner+Y*.117,.119,14);
    FMesh& RudderFan=D.Add(TailRotor,Spinner);
    for (int K=0;K<7;K++)
    {
        const P Direction=FQuat(Y,Tau*K/7.).RotateVector(X);
        RudderFan.Bar(Grey,Direction*.071,Direction*.391,.059,.077);
        RudderFan.Bar(Band,Direction*.367,Direction*.406,.066,.081);
    }
    M.Foil(Paint,P(-4.009,0,1.969),P(-3.524,0,1.906),P(-3.951,0,2.336),P(-4.211,0,2.361),.093,Y);
    M.Sphere(Scarlet,P(-4.087,0,2.337),P(.084,.056,.054),10);
    M.Foil(Carbon,P(-3.677,0,1.106),P(-3.134,0,1.074),P(-3.497,0,.691),P(-3.873,0,.623),.076,Y);
    M.Rod(Grey,P(2.381,0,.739),P(2.581,0,.719),.124,14);
    M.Rod(Ice,P(2.579,0,.719),P(2.647,0,.703),.111,14);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Rod(Carbon,V(-1.486,.294,1.597),V(-.596,.291,1.633),.159,16);
        M.Ring(Alloy,V(-1.476,.294,1.597),X,.153,.022,16);
        M.Bar(Paint,V(.291,.803,1.073),V(.226,.593,2.021),.081,.119);
        M.Bar(Carbon,V(1.374,.917,1.117),V(1.416,.714,1.846),.039,.046);
        M.Bar(Paint,V(1.416,.714,1.846),V(1.056,.257,2.107),.063,.076);
        M.Bar(Band,V(.477,.853,1.367),V(.716,.894,1.369),.026,.037);
        M.Bar(Gun,V(-.367,.391,.643),V(-.589,.717,.057),.089,.077);
        M.Bar(Gun,V(1.271,.541,.601),V(1.556,.717,.057),.083,.074);
        M.Rod(Alloy,V(-1.017,.717,.056),V(1.899,.717,.056),.051,12);
        M.Rod(Paint,V(1.899,.717,.056),V(2.294,.717,.243),.054,12);
        M.Foil(Paint,V(-2.994,.104,1.217),V(-2.419,.114,1.254),
            V(-2.761,1.118,1.314),V(-3.137,1.156,1.319),.051);
        if (M.Entry) HistoricGrid::Number(M,V(-2.793,.549,1.296),Z,X,.153,M.Entry,Carbon);
        M.Bar(Band,V(-2.757,1.133,1.314),V(-3.129,1.164,1.32),.043,.067);
        const P Nozzle=V(-.667,1.881,.744);
        M.Foil(Band,V(-.861,.217,.787),V(.346,.219,.721),
            V(.147,1.919,.713),V(-.491,1.917,.761),.096);
        M.Tube(Paint,Nozzle+X*.19,Nozzle+X*.971,.137,.103,16);
        M.Sphere(Paint,Nozzle+X*.993,P(.137,.106,.103),12);
        M.Tube(Carbon,Nozzle+X*.191,Nozzle,.137,.067,14);
        M.Ring(S>0.?Ice:Scarlet,Nozzle+X*.026,X,.071,.017,16);
    }
}
}
void FDesign::RaceFlight()
{
    if (Is(TEXT("fanracer"))) Endurance::Vacua(*this);
    else if (Is(TEXT("gyrostrike"))) Endurance::Skylance(*this);
    else Endurance::Taffy(*this);
}
}
