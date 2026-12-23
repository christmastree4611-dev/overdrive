#include "VehicleFlightRig.h"

namespace OD::Coachwork {
namespace Airframes {
struct FBuilder
{
    FDesign& D;
    FMesh& M;
    FMesh& Wind;
    const double A,B,H;
    const FFinish Paint,Ink,Frame;
    FBuilder(FDesign& In):D(In),M(In.Add()),Wind(In.Add(Outside)),A(In.A),B(In.B),H(In.H),
        Paint(In.Paint),Ink(In.Livery?In.Accent:White),Frame(In.Kit>=2?In.Accent:Carbon) {}

    void Tiltrotor()
    {
        M.Loft(Paint,{{-A,2.831,.146,.227},{-5.319,2.712,.537,.476},
            {-3.993,2.541,.846,.756},{-2.873,2.116,1.147,1.159},
            {-1.049,2.061,1.162,1.196},{2.346,2.117,1.148,1.257},
            {3.918,2.113,1.071,1.166},{4.173,1.963,1.03,.591},
            {4.859,1.719,.983,.507},
            {5.979,1.639,.887,.761},{6.391,1.571,.652,.567},
            {A,1.471,.263,.186}},.641,30);
        M.Loft(Frame,{{-3.241,1.319,.513,.141},{-2.616,1.084,.882,.257},
            {3.697,1.071,.841,.224},{5.761,1.139,.518,.237}},.547,20);
        M.Loft(Paint,{{-2.913,3.16,.351,.133},{-1.527,3.241,.818,.317},
            {.72,3.314,.794,.443},{2.11,3.196,.487,.129}},.598,22);
        Wind.Loft(Glass,{{3.541,2.497,1.049,.673},{4.224,2.463,1.133,.794},
            {4.924,2.363,1.097,.797},{5.617,2.138,.976,.583},{6.146,1.953,.799,.169}},.673,26);
        M.Press(Gun,P(6.657,0,1.313),P(.516,.661,.619),.103,.648);
        M.Sphere(Glass,P(6.897,0,1.319),P(.133,.261,.249),16);
        M.Sphere(Ice,P(6.983,-.047,1.316),P(.061,.087,.091),14);
        M.Bar(Frame,P(4.876,0,3.169),P(6.167,0,2.121),.041,.033);
        M.Bar(Frame,P(4.031,0,3.273),P(4.876,0,3.169),.119,.069);
        Flight::Wing(D,P(.691,0,3.411),6.416,2.377,1.136,-.451,.404,Paint,.134);
        Flight::Tail(D,P(-5.826,0,2.919),2.321,3.762,2.447,false,true);
        Flight::Landing(D,1.483,-1.996,1.519,4.043,D.R,true);
        for (double S:{-1.,1.})
        {
            const P Pivot=TiltMount(S);
            const P Root(.251,S*6.419,3.814);
            M.Sphere(Carbon,Root,P(.644,.577,.456),16);
            M.Rod(Gun,Root-Y*(S*.737),Root+Y*(S*.214),.339,18);
            M.Ring(Alloy,Root+Y*(S*.257),Y,.373,.064,22,5);
            FMesh& Motor=D.Add(S<0.?TiltPodL:TiltPodR,Pivot);
            Motor.Loft(Paint,{{-1.826,0,.263,.249},{-1.317,0,.419,.441},
                {-.36,0,.524,.616},{.619,0,.526,.613},{1.097,0,.337,.319}},.668,22);
            Motor.Rod(Black,-X*1.839,-X*1.866,.227,18);
            Motor.Ring(Alloy,-X*1.854,X,.246,.027,22,5);
            Motor.Rod(Carbon,-X*1.497,-X*1.819,.279,16);
            Motor.Sphere(Gun,P(.673,0,-.427),P(.469,.419,.331),18);
            Motor.Rod(Shadow,P(.937,0,-.431),P(1.066,0,-.431),.241,16);
            Motor.Rod(Alloy,X*.901,X*1.381,.173,16);
            Motor.Sphere(Ink,P(1.467,0,0),P(.34,.267,.267),16);
            Motor.Rod(Ink,P(-.287,S*.416,-.143),P(.077,S*.557,.069),.069);
            for (int I=0;I<5;I++)
            {
                const P Edge(-1.187+I*.131,S*(.437+.021*I),.053);
                Motor.Bar(Frame,Edge-Z*.171,Edge+Z*.171,.049,.044);
            }
            FMesh& Spinner=D.Add(S<0.?TiltBladeL:TiltBladeR,Pivot);
            const double Radius=B-FMath::Abs(Pivot.Y);
            for (int I=0;I<3;I++)
            {
                const FQuat Rot(X,Tau*I/3.);
                auto Tip=[&](double T,double V){
                    const double Reach=Radius*T;
                    const double Sweep=V*Lerp(.211,.133,T)+.217*FMath::Pow(T,6.);
                    return X*1.471+Rot.RotateVector(P(V*.064*(1.-T*.631),S*Sweep,Reach));};
                Spinner.Rod(Grey,X*1.471,Tip(.273,0),.081);
                Spinner.Foil(Frame,Tip(.117,-1.),Tip(.117,1.),Tip(.779,1.),Tip(.779,-1.),.051,X);
                Spinner.Foil(Carbon,Tip(.779,-1.),Tip(.779,1.),Tip(.944,1.),Tip(.944,-1.),.044,X);
                Spinner.Foil(Amber,Tip(.944,-1.),Tip(.944,1.),Tip(1.,1.),Tip(1.,-1.),.046,X);
            }
            M.Bar(Carbon,P(3.691,S*1.093,1.939),P(3.847,S*.966,3.149),.119,.151);
            M.Bar(Carbon,P(4.773,S*1.129,1.951),P(4.543,S*.919,2.973),.079,.091);
            M.Bar(Carbon,P(4.546,S*.923,2.973),P(4.941,S*.713,3.003),.081,.094);
            M.Bar(Carbon,P(4.941,S*.713,3.003),P(6.129,S*.571,2.007),.052,.047);
            M.Bar(Ink,P(3.587,S*1.134,1.866),P(5.491,S*.976,1.791),.091,.123);
            M.Loft(Paint,{{-3.717,1.289,.173,.142,S*1.148},
                {-2.316,1.291,.369,.398,S*1.272},{1.474,1.329,.361,.376,S*1.239},
                {2.86,1.393,.177,.176,S*1.045}},.529,16);
            M.Bar(Ink,P(-2.117,S*1.641,1.311),P(1.333,S*1.601,1.359),.073,.137);
            for (int I=0;I<6;I++)
            {
                const P Center(-2.187+I*.93,S*1.156,2.223);
                M.Press(Frame,Center,P(.611,.073,.786),.073,.611);
                Wind.Press(Glass,Center+Y*(S*.029),P(.516,.069,.687),.067,.547);
                M.Bar(Ink,Center+P(-.449,S*.031,-.594),Center+P(.449,S*.031,-.594),.043,.116);
            }
            for (double End:{-1.,1.})
                M.Bar(Carbon,P(1.539+End*.889,S*1.096,1.419),P(1.539+End*.889,S*1.099,2.871),.096,.069);
            const P Bulb(.668,S*5.933,3.821);
            M.Sphere(S>0.?FFinish(53,255,155,EMat::Lamp):Scarlet,Bulb,P(.174,.104,.109),12);
        }
        M.Press(Ink,P(-1.379,0,3.554),P(.717,.297,.139),.039,.573);
        M.Rod(Grey,P(-2.133,0,3.294),P(-2.417,0,4.111),.037);
        M.Sphere(Scarlet,P(-2.417,0,4.117),P(.099,.091,.091),12);
        D.Cabin(.944,2.196,2.801,4.339,5.547);
        D.GlazedCabin(.949,2.284,3.898);
    }
    void Trike()
    {
        const P Center(0,0,.491),Mast(-.297,0,2.491);
        const P Hip(.107,0,.863),Head(.249,0,1.477),Grip(.589,.347,1.091);
        M.Loft(Paint,{{-1.104,.643,.079,.096},{-.441,.654,.384,.276},
            {.157,.629,.429,.273},{.749,.637,.396,.237},
            {1.16,.656,.353,.337},{1.586,.593,.231,.211},{1.887,.539,.049,.061}},.746,22);
        M.Loft(Carbon,{{-.986,.494,.083,.089},{.631,.441,.363,.108},
            {1.091,.426,.301,.119},{1.494,.449,.123,.077}},.691,18);
        M.Press(Leather,Hip-Z*.016,P(.63,.413,.139),.061,.621);
        M.Press(Carbon,Hip+P(-.169,0,.231),P(.177,.439,.487),.041,.591);
        M.Rod(Gun,Center+P(-.436,0,.063),Mast,.049);
        M.Rod(Alloy,Mast,P(1.537,0,H-.219),.037);
        M.Rod(Carbon,Mast,P(-1.789,0,H-.169),.034);
        M.Rod(Grey,Mast,P(-.349,0,H+.349),.021);
        M.Press(Alloy,P(-.912,0,1.113),P(.493,.513,.437),.067,.447);
        M.Press(Gun,P(-.889,0,1.342),P(.387,.316,.184),.039);
        M.Rod(Grey,P(-.877,0,.783),P(-1.043,0,1.137),.061);
        M.Rod(Frame,P(-1.207,0,1.14),P(-1.411,0,1.14),.123,14);
        Flight::Propeller(D,P(-1.461,0,1.142),.906,3,true);
        Flight::Landing(D,.613,-.586,.823,1.47,D.R);
        for (double S:{-1.,1.})
        {
            auto Wing=[&](double T,double U,double Face){
                const double Nose=1.86-2.021*T;
                const double Extent=Lerp(3.646,1.277,T)-.143*FMath::Sin(T*Half);
                const double Height=H-.237+.101*FMath::Sin(T*Half)-.194*T*T;
                const double Billow=FMath::Sin(U*Half)*(.157-.109*T);
                const double Rib=FMath::Square(FMath::Sin(5.*T*Half))*.047;
                return P(Nose-U*Extent,S*T*B,Height+Billow+Rib+.037*Face);};
            for (int Panel=0;Panel<5;Panel++)
            {
                const FFinish Fabric=Panel==3?Ink:Panel==4?Frame:Paint;
                for (double Side:{-1.,1.})
                {
                    auto Normal=[&](double,double){return Z*Side;};
                    M.Surface(Fabric,6,11,[&](double T,double U){
                        return Wing((Panel+T)*.2,U,Side);},Normal);
                    M.Surface(Ink,6,2,[&](double T,double U){
                        const double V=(Panel+T)*.2;
                        return Wing(V,.647+.174*V+.041*U,Side)+Z*.008*Side;},Normal);
                }
                M.Rod(Alloy,Wing(Panel*.2,0.,-1.),Wing(Panel*.2,1.,-1.),.019);
                M.Rod(Frame,Wing(Panel*.2,0.,0.),Wing((Panel+1)*.2,0.,0.),.043);
                M.Rod(Grey,Wing(Panel*.2,1.,0.),Wing((Panel+1)*.2,1.,0.),.036);
            }
            M.Surface(Frame,9,1,[&](double U,double V){return Wing(1.,U,V*2.-1.);},[&](double,double){return Y*S;});
            const P Vertex(.589,S*.48,1.091);
            M.Rod(Alloy,Mast,Vertex,.034);
            M.Rod(Black,Vertex,Wing(.637,.193,-1.),.009);
            M.Rod(Grey,Vertex,Wing(.96,.161,-1.),.007,5);
            M.Rod(Grey,P(-.349,0,H+.349),Wing(.731,.176,1.),.011);
            M.Rod(Gun,Mast,P(-.556,S*.633,.273),.023);
            M.Rod(Carbon,P(-.937,S*.679,.637),P(-.433,S*.316,.754),.034);
            M.Rod(Frame,P(-.817,S*.161,.616),P(-.966,S*.211,1.041),.033);
            M.Bar(Paint,P(-.897,S*.27,.998),P(-.897,S*.27,1.339),.173,.097);
            for (int I=0;I<4;I++)
                M.Bar(Grey,P(-1.043,S*.299,1.013+I*.091),P(-.743,S*.299,1.013+I*.091),.021,.024);
            M.Rod(Gun,P(.446,S*.294,.756),P(.984,S*.334,.689),.019);
            M.Rod(Alloy,P(.931,S*.184,.689),P(.939,S*.443,.691),.026);
            M.Sphere(Ice,P(1.781,S*.096,.598),P(.083,.046,.049),12);
        }
        M.Rod(Charcoal,P(.589,-.497,1.091),P(.589,.497,1.091),.028,10);
        M.Rod(Amber,P(.589,-.119,1.091),P(.589,.119,1.091),.031);
        Wind.Sphere(Glass,P(1.079,0,.949),P(.113,.307,.137),18,FRotator(-31,0,0));
        Rider(D.Add(Occupant),Ink,Hip,Head,Grip,P(.913,.311,.681),.926);
        D.Eye=Head+P(.107,0,.033);
        D.SmallConsole(P(.686,.131,1.177));
    }
    void Skimmer()
    {
        M.Loft(Paint,{{-1.329,1.447,.219,.227},{-.521,1.352,.516,.509},
            {.317,1.293,.641,.53},{1.257,1.241,.657,.531},
            {2.193,1.221,.612,.443},{2.817,1.176,.447,.319},
            {3.273,1.139,.241,.157},{3.547,1.123,.083,.039}},.654,26);
        M.Loft(Frame,{{-1.447,1.574,.141,.123},{-.213,1.717,.439,.227},
            {.231,1.783,.344,.184}},.571,18);
        M.Loft(Ink,{{-1.221,1.393,.136,.083},{.991,.831,.466,.173},
            {2.513,1.047,.277,.163},{3.327,1.127,.149,.071}},.573,18);
        Flight::Canopy(D,P(1.336,0,1.753),2.461,.634,.751,true);
        Flight::Wing(D,P(.359,0,2.454),B,1.676,.94,-.294,.227,Paint,.126);
        Flight::Tail(D,P(-3.121,0,1.539),1.011,1.931,1.341,true,true);
        M.Press(Gun,P(-.641,0,2.077),P(.843,.68,.721),.149,.537);
        M.Press(Ink,P(-.961,0,2.073),P(.361,.691,.669),.103,.59);
        M.Rod(Carbon,P(-1.026,0,1.981),P(-1.567,0,1.981),.226,18);
        Flight::Propeller(D,P(-1.621,0,1.981),1.06,4,true);
        M.Sphere(Ice,P(3.484,0,1.133),P(.127,.069,.039),12);
        for (double S:{-1.,1.})
        {
            const double Side=S*1.247;
            M.Rod(Gun,P(.031,Side,1.117),P(-3.211,Side,1.544),.071,12);
            M.Rod(Carbon,P(.031,Side,1.117),P(.683,S*.437,1.013),.065,12);
            M.Rod(Grey,P(.031,Side,1.117),P(1.971,Side,.167),.027);
            M.Bar(Carbon,P(-.561,Side,2.453),P(-3.127,Side,1.493),.126,.141);
            M.Bar(Paint,P(-.511,Side,2.444),P(-.684,Side,.264),.129,.169);
            M.Loft(Paint,{{-2.177,.01,.097,.1,Side},
                {-1.079,.029,.294,.196,Side},{-.147,.019,.311,.243,Side},
                {.726,.029,.311,.237,Side},{1.92,.061,.307,.216,Side},
                {2.68,.11,.206,.159,Side},{3.017,.183,.057,.077,Side}},.587,20);
            M.Loft(Frame,{{-2.211,-.006,.097,.041,Side},{-.046,-.117,.282,.156,Side},
                {.96,-.139,.303,.11,Side},{2.619,.129,.173,.074,Side}},.389,16);
            M.Rod(Carbon,P(-.434,Side,.211),P(.133,S*.317,1.117),.061);
            M.Rod(Carbon,P(1.979,Side,.162),P(1.419,S*.434,1.191),.056);
            M.Rod(Alloy,P(-.817,Side,.186),P(1.797,Side,.214),.023);
            M.Rod(Grey,P(1.793,Side,.171),P(-.46,Side,.799),.021);
            M.Rod(Grey,P(-.46,Side,.969),P(1.667,S*.373,.993),.029);
            M.Rod(Frame,P(.546,S*.481,1.101),P(.627,S*3.377,2.593),.034);
            M.Rod(Frame,P(.11,S*.531,1.114),P(-.26,S*3.374,2.591),.036);
            M.Bar(Ink,P(-1.617,Side+S*.179,.064),P(1.636,Side+S*.309,.122),.051,.081);
            M.Bar(Carbon,P(1.083,S*.589,1.716),P(.411,S*.533,2.479),.079,.074);
            M.Bar(Ink,P(1.167,S*.621,1.511),P(2.077,S*.58,1.424),.046,.037);
            M.Bar(Grey,P(-.471,S*.391,2.089),P(-.547,S*.387,2.421),.077,.043);
            M.Bar(Carbon,P(-.076,S*.589,1.526),P(-.426,S*.471,2.409),.061,.097);
            for (int I=0;I<3;I++)
            {
                const P Port(-.621+.149*I,S*.349,2.079);
                M.Bar(Shadow,Port-Z*.093,Port+Z*.093,.041,.067);
            }
        }
    }
    void Airship()
    {
        const double Center=6.846;
        const FFinish Linen(241,234,211,EMat::Matte),Cable(62,75,88,EMat::Metal);
        // Each gore spans two fabric seams. The fuselage swells near the
        // nose, tapers sharply under the fins and has a reinforced keel.
        auto Bag=[&](double U,double V,double Offset=0.){
            const double T=Lerp(-1.,1.,U),Theta=V*Tau;
            const double Radial=FMath::Pow(FMath::Max(0.,1.-T*T),.532)*(.946+.223*T);
            const double Tension=.987+.013*FMath::Square(FMath::Sin(14.*Theta));
            return P(A*T,(B*Radial*Tension+Offset)*FMath::Cos(Theta),
                Center+(4.911*Radial*Tension+Offset)*FMath::Sin(Theta));};
        auto Normal=[](double U,double V){
            return P(U-.5,FMath::Cos(Tau*V),FMath::Sin(Tau*V));};
        for (int I=0;I<14;I++)
        {
            const FFinish Cloth=(I==0||I==6||I==7||I==13)?Paint:
                (I==1||I==5)?Ink:(I==10||I==3)?Frame:Linen;
            M.Surface(Cloth,42,8,[&](double U,double V){return Bag(U,(I+V)/14.);},
                [&](double U,double V){return Normal(U,(I+V)/14.);});
        }
        for (double End:{.174,.816})
        {
            M.Surface(Paint,3,72,[&](double U,double V){return Bag(End+U*.029,V,.061);},
                [&](double,double V){return Normal(End,V);},true);
            M.Surface(Ink,2,72,[&](double U,double V){return Bag(End+.029+U*.007,V,.061);},
                [&](double,double V){return Normal(End,V);},true);
        }
        M.Loft(Frame,{{A-.676,Center,1.231,1.029},{A-.194,Center,.869,.679},
            {A+.106,Center,.274,.247}},.829,26);
        M.Rod(Grey,P(A,0,Center),P(A+.486,0,Center),.103,14);
        M.Sphere(Ice,P(A+.489,0,Center),P(.104,.094,.091),12);
        M.Loft(Paint,{{-4.107,1.241,.29,.203},{-3.299,1.017,.814,.404},
            {-1.481,.837,1.032,.512},{3.877,.778,1.069,.464},
            {4.863,.879,1.013,.381},{5.836,1.039,.777,.289},
            {6.241,1.109,.49,.164}},.577,22);
        Wind.Loft(Glass,{{-3.718,1.611,.541,.309},{-2.917,1.594,.986,.538},
            {-1.367,1.671,1.043,.623},{4.461,1.617,1.071,.551},
            {5.733,1.56,.867,.404},{6.199,1.246,.536,.171}},.383,22);
        M.Press(Frame,P(1.013,0,2.117),P(8.711,2.349,.197),.119,.577);
        M.Press(Linen,P(.964,0,2.334),P(7.797,2.136,.573),.171,.571);
        M.Press(Black,P(1.427,0,.379),P(5.592,1.417,.229),.072);
        D.Cabin(1.019,1.179,1.763,4.971,5.819);
        D.GlazedCabin(.957,1.183,4.157);
        Wind.Block(Gun,P(.684,0,1.163),P(7.739,1.876,.076));
        for (double S:{-1.,1.})
        {
            for (int I=0;I<7;I++)
            {
                const P Chair(-2.327+I*.887,S*.631,1.344);
                Wind.Press(Frame,Chair,P(.423,.414,.31),.041);
                Wind.Press(Gun,Chair+P(-.186,0,.233),P(.123,.374,.399),.031);
                Wind.Press(Linen,Chair+P(-.186,0,.404),P(.137,.347,.129),.031);
                Wind.Block(Ice,Chair+P(.181,0,.659),P(.263,.049,.039));
            }
            for (int I=0;I<9;I++)
            {
                const double At=-2.867+I*.887;
                M.Bar(Grey,P(At,S*1.027,1.031),P(At,S*1.041,2.141),.083,.107);
            }
            M.Bar(Frame,P(4.878,S*1.029,1.199),P(4.617,S*1.027,2.117),.132,.171);
            M.Bar(Frame,P(5.943,S*.677,1.231),P(5.273,S*.733,2.081),.079,.071);
            M.Bar(Ink,P(-2.489,S*1.042,1.106),P(4.389,S*1.081,1.077),.071,.141);
            M.Rod(Gun,P(-1.679,S*.654,.689),P(-2.746,S*1.037,.189),.094,12);
            M.Rod(Gun,P(3.481,S*.717,.61),P(4.417,S*1.037,.189),.087,12);
            M.Rod(Carbon,P(-3.169,S*1.039,.157),P(4.687,S*1.039,.157),.106,12);
            M.Rod(Grey,P(4.687,S*1.039,.157),P(5.133,S*1.031,.297),.101,10);
            for (double T:{.267,.451,.617,.747})
            {
                const P Link=Bag(T,S>0.?.837:.663);
                const P Point(Lerp(-2.867,4.368,(T-.267)/.48),S*1.069,2.146);
                M.Rod(Cable,Point,Link,.023,6);
                M.Sphere(Frame,Link,P(.277,.163,.127),12);
            }
            for (int I=0;I<3;I++)
            {
                const double Start=.41+.067*I;
                auto Mark=[&](double U,double V){
                    const double T=Start+.031*V+.043*(1.-FMath::Abs(2.*U-1.));
                    return Bag(T,S>0.?.051*U-.026:.526-.051*U,.069);};
                M.Surface(I==2?Amber:Ink,12,4,Mark,[&](double,double){return Y*S;});
            }
            const P Hub(-2.471,S*2.187,2.151);
            M.Bar(Frame,P(-1.837,S*.791,1.294),Hub,.143,.296);
            M.Rod(Carbon,P(-.137,S*1.057,1.911),Hub,.107);
            M.Loft(Paint,{{Hub.X+.041,Hub.Z,.296,.296,Hub.Y},
                {Hub.X+.717,Hub.Z,.511,.489,Hub.Y},{Hub.X+1.681,Hub.Z,.219,.201,Hub.Y}},.768,16);
            M.Ring(Frame,Hub,X,1.133,.103,24,7);
            M.Ring(Ink,Hub-X*.041,X,1.127,.094,24,6);
            for (int I=0;I<3;I++)
            {
                const P Direction=FQuat(X,Tau*I/3.).RotateVector(Z);
                M.Rod(Grey,Hub+X*.247,Hub+1.109*Direction,.039);
            }
            FMesh& Fan=D.Add(S<0.?AirFan:AirFanOther,Hub-X*.154);
            Fan.Rod(Grey,-X*.171,X*.31,.131,12);
            for (int I=0;I<5;I++)
            {
                const FQuat Turn(X,Tau*I/5.);
                auto Blade=[&](double U,double V){return Turn.RotateVector(P(.042*V,(.137*V+.09*U*U)*S,U));};
                Fan.Foil(Carbon,Blade(.087,-1.),Blade(.087,1.),Blade(.907,1.),Blade(.907,-1.),.047,X);
                Fan.Foil(Amber,Blade(.907,-1.),Blade(.907,1.),Blade(.98,1.),Blade(.98,-1.),.044,X);
            }
        }
        Wind.Bar(Frame,P(6.206,0,1.31),P(5.219,0,2.097),.063,.067);
        for (int I=0;I<4;I++)
        {
            const P Reach=FQuat(X,I*Half*.5).RotateVector(Z);
            const P NormalPlane=Reach^X;
            const P Root(-11.9,0,Center);
            const P End=Root+Reach*5.473;
            M.Foil(Paint,Root-X*2.997,Root+X*4.126,End-X*.173,End-X*3.059,.213,NormalPlane);
            M.Foil(Ink,End-X*3.028-Reach*.864,End+X*.466-Reach*.864,
                End-X*.119-Reach*.137,End-X*3.071-Reach*.137,.231,NormalPlane);
            FMesh& TrimTab=D.Add(I%2?Elevator:Rudder,Root-X*2.987);
            TrimTab.Foil(Frame,-X*.917,O,Reach*5.413-X*.063,Reach*5.413-X*.727,.171,NormalPlane);
            M.Sphere(I%2?Ice:Scarlet,End-X*2.613,P(.241,.134,.134),12);
        }
    }
    void Build()
    {
        if (D.Is(TEXT("airship"))) Airship();
        else if (D.Is(TEXT("ultralight"))) Trike();
        else if (D.Is(TEXT("pushfloat"))) Skimmer();
        else Tiltrotor();
    }
};
}
void FDesign::AirSpecial()
{
    Airframes::FBuilder(*this).Build();
}
}
