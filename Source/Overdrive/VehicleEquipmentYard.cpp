#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Yard {
static void Harrow(FDesign& D)
{
    FMesh& M=D.Add(),&Braking=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Stripe=D.Livery?D.Accent:FFinish(255,221,156);
    M.Press(Gun,P(-.047,0,.589),P(2.813,.437,.303),.104);
    M.Press(Paint,P(-.571,0,.747),P(1.613,.919,.14),.041);
    M.Loft(Paint,{{-.254,.997,.241,.242},{-.097,.961,.293,.319},
        {.737,.961,.304,.286},{1.26,.893,.311,.28},{1.434,.917,.263,.211}},.527);
    M.Press(Black,P(1.394,0,.882),P(.127,.493,.456),.046,.467);
    for (int K=-5;K<=5;K++)
        M.Bar(Alloy,P(1.467,.039*K,.699),P(1.467,.039*K,1.061),.024,.017);
    M.Rod(Stripe,P(1.472,0,1.036),P(1.491,0,1.036),.052,14);
    M.Press(Gun,P(1.381,0,.547),P(.371,.731,.216),.036);
    M.Press(Grey,P(.267,0,1.24),P(.317,.387,.116),.047);
    M.Rod(Gun,P(.316,.211,.764),P(.316,.211,1.723),.039,10);
    M.Rod(Carbon,P(.316,.211,1.197),P(.316,.211,1.64),.079,14);
    M.Rod(Alloy,P(.316,.211,1.704),P(.276,.211,1.834),.046,10);
    M.Rod(Black,P(.274,.211,1.837),P(.269,.211,1.847),.039);
    M.Rod(Grey,P(-.846,0,.779),P(-.846,0,1.097),.086,14);
    M.Press(Paint,P(-.891,0,.994),P(.479,.451,.089),.043);
    M.Bar(Grey,P(-1.127,0,1.986),P(-1.127,.517,1.986),.074,.07);
    M.Bar(Grey,P(-1.127,0,1.986),P(-1.127,-.517,1.986),.074,.07);
    M.Block(Gun,P(-1.313,0,.475),P(.474,.316,.133));
    M.Ring(Alloy,P(-1.581,0,.459),Z,.081,.022,16);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        const int Slot=S<0.?0:1;
        for (int I:{Slot,Slot+2})
        {
            const P Base=V(I<2?D.W:-D.W,.063,.593);
            FMesh& Arm=D.Add(static_cast<EChannel>(LinkFL+I),Base);
            Arm.Rod(Gun,Base,D.Hub(I),I<2?.069:.106,12);
            Arm.Bar(Grey,Base-X*.214,D.Hub(I),.041,.049);
        }
        // The rolled mudguards follow the rear tyre shoulder.
        auto Hood=[&](double U,double V0)
        {
            const double Angle=.186+2.286*U;
            return V(-D.W+.771*FMath::Cos(Angle),.477+.321*V0,D.R+.741*FMath::Sin(Angle));
        };
        for (int K=0;K<14;K++)
        {
            const double T=K/14.,Next=(K+1)/14.;
            M.Foil(Paint,Hood(T,0),Hood(T,1),Hood(Next,1),Hood(Next,0),.037);
            M.Bar(Stripe,Hood(T,1),Hood(Next,1),.031,.041);
            M.Tri(Paint,Hood(T,0),Hood(Next,0),V(-D.W,.477,.723),Y*S);
        }
        M.Bar(Carbon,V(-1.113,.477,.673),V(-1.127,.488,1.981),.081,.084);
        M.Rod(Black,V(-1.144,.527,1.364),V(-1.239,.527,1.364),.093,10);
        M.Rod(Scarlet,V(-1.241,.527,1.364),V(-1.272,.527,1.364),.076,12);
        Braking.Rod(RedHot,V(-1.274,.527,1.364),V(-1.289,.527,1.364),.068,12);
        M.Bar(Stripe,V(.011,.303,1.137),V(1.339,.3,1.064),.046,.046);
        M.Press(Grey,V(.441,.273,.839),P(.847,.103,.271),.037);
        for (int K=0;K<8;K++)
        {
            const double U=.089+.091*K;
            M.Bar(Carbon,V(U,.331,.759),V(U+.019,.331,.923),.043,.027);
        }
        M.Bar(Gun,V(-.227,.206,.459),V(-.567,.374,.514),.091,.053);
        M.Block(Grey,V(-.369,.446,.519),P(.407,.263,.053));
        M.Rod(Alloy,V(-.41,.369,.593),V(-.413,.327,1.106),.016);
        M.Sphere(Black,V(-.413,.327,1.124),P(.041),10);
        M.Rod(Grey,V(1.114,.191,1.036),V(1.119,.415,1.093),.027);
        M.Rod(Gun,V(1.033,.411,1.091),V(1.217,.411,1.091),.107,14);
        M.Rod(FFinish(255,211,116,EMat::Lamp),V(1.217,.411,1.091),V(1.229,.411,1.091),.093,14);
    }
    if (D.Kit) M.Press(Stripe,P(-.767,0,2.029),P(1.291,1.157,.096),.041);
    HistoricGrid::Seat(D,M,P(-.838,0,1.137),P(-.791,0,1.67),P(-.379,.184,1.443),P(-.224,.274,.816),1.037,Stripe);
}

static void Trowel(FDesign& D)
{
    FMesh& M=D.Add(),&Wind=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:Charcoal;
    const P Root=SkidPivot(),Jaw=SkidJaw();
    M.Press(Carbon,P(-.153,0,.644),P(2.234,1.297,.769),.136,.493);
    M.Press(Paint,P(-.387,0,.894),P(1.883,1.277,.269),.067);
    M.Loft(Paint,{{-1.369,.873,.409,.167},{-1.239,1.016,.616,.343},
        {-.991,1.096,.67,.431},{-.496,1.146,.539,.413}},.461);
    M.Press(Band,P(-1.334,0,1.056),P(.147,1.133,.461),.054);
    for (int J=-3;J<=3;J++)
        M.Bar(Grey,P(-1.411,-.391,1.064+.051*J),P(-1.411,.391,1.064+.051*J),.023,.021);
    M.Bar(Gun,P(-1.403,-.597,.661),P(-1.403,.597,.661),.213,.214);
    Wind.Loft(Glass,{{-.604,1.511,.419,.437},{-.451,1.561,.513,.543},
        {.367,1.563,.516,.543},{.613,1.436,.494,.417},
        {.754,1.227,.441,.176}},.273);
    M.Press(Carbon,P(-.047,0,2.077),P(1.249,1.179,.146),.051);
    M.Press(Paint,P(-.067,0,2.174),P(1.167,1.091,.076),.033);
    D.Cabin(.481,1.154,1.751,-.014,.619,true);
    D.GlazedCabin(.476,1.127,-.447,true);
    FMesh& Arms=D.Add(MiniArms,Root),&Bucket=D.Add(MiniBucket,Jaw);
    Bucket.Block(Band,P(.196,0,-.154),P(.637,1.811,.096));
    Bucket.Block(Gun,P(-.027,0,.117),P(.127,1.811,.644),FRotator(14,0,0));
    Bucket.Bar(Paint,P(-.113,-.913,.431),P(-.113,.913,.431),.151,.103);
    for (int J=-4;J<=4;J++)
        Bucket.Bar(Alloy,P(.336,.204*J,-.157),P(.586,.204*J,-.181),.119,.067);
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        D.TrackRun(M,S,.6675,S*.72,.337);
        const P Pin=Root+Y*(S*.631),Knuckle=SkidElbow(S)-Root,Foot=Jaw-Root+Y*(S*.686);
        M.Block(Paint,Pin-Z*.269,P(.299,.243,.719));
        M.Rod(Grey,Pin-Y*.153,Pin+Y*.153,.127,14);
        M.Rod(Alloy,Pin+Y*S*.14,Pin+Y*S*.167,.081,12);
        Arms.Bar(Paint,Pin-Root,Knuckle,.186,.217);
        Arms.Bar(Paint,Knuckle,Foot,.161,.211);
        Arms.Bar(Band,V(.126,.729,-.043),Knuckle+Y*S*.099,.046,.077);
        Arms.Bar(Band,Knuckle+Y*S*.099,Foot+Y*S*.093,.057,.057);
        Arms.Rod(Grey,Knuckle-Y*.119,Knuckle+Y*.109,.134,14);
        Arms.Rod(Alloy,Knuckle+Y*S*.109,Knuckle+Y*S*.136,.063,12);
        Arms.Rod(Carbon,Foot-Y*.131,Foot+Y*.133,.129,14);
        Arms.Rod(Grey,Foot+Y*S*.129,Foot+Y*S*.164,.093,12);
        Arms.Rod(Alloy,Foot+V(-.351,0,.319),Foot+V(-.146,0,.214),.036);
        Bucket.Foil(Gun,V(-.097,.881,.429),V(.104,.881,.344),V(.477,.881,-.149),V(-.07,.881,-.129),.081,Y);
        Bucket.Bar(Amber,V(.099,.933,.321),V(.427,.933,-.129),.027,.069);
        const P Ram=SkidCylinder(S);
        FMesh& Jack=D.Add(S<0.?MiniRamL:MiniRamR,Ram);
        Jack.Rod(Carbon,O,X*.464,.061,12);
        Jack.Rod(Alloy,X*.433,X,.039,10);
        M.Bar(Grey,V(.719,.481,1.019),V(.426,.517,2.074),.081,.093);
        M.Bar(Gun,V(-.546,.507,1.006),V(-.523,.541,2.079),.091,.081);
        M.Bar(Band,V(-.449,.513,1.094),V(.76,.504,1.049),.041,.067);
        for (int K=0;K<8;K++)
        {
            M.Rod(Gun,V(-.403+.111*K,.524,1.179),V(-.369+.111*K,.524,2.043),.013,6);
            M.Rod(Gun,V(-.469,.521,1.193+.107*K),V(.446,.521,1.193+.107*K),.011,6);
        }
        M.Press(Grey,V(.519,.4,2.069),P(.176,.254,.166),.036);
        M.Press(Ice,V(.611,.4,2.071),P(.041,.217,.121),.017);
        M.Press(Scarlet,V(-1.417,.489,1.134),P(.031,.099,.191),.012);
        Stop.Press(RedHot,V(-1.441,.489,1.139),P(.027,.103,.169),.012);
        if (D.Kit) M.Bar(Alloy,V(-.91,.646,.827),V(.939,.643,.819),.399,.067);
    }
}

static void Clockmaker(FDesign& D)
{
    FMesh& M=D.Add(),&Wind=D.Add(Outside),&Stop=D.Add(BrakeLamp);
    const auto Paint=D.Paint,Band=D.Livery?D.Accent:FFinish(255,207,58);
    M.Press(Gun,P(-.151,0,2.174),P(5.981,1.81,.386),.066);
    M.Press(Paint,P(-.613,0,2.427),P(4.661,2.041,.47),.169);
    M.Loft(White,{{-2.809,3.044,.579,.449},{-2.543,3.064,.966,.657},
        {-2.239,3.07,1.09,.767},{.034,3.07,1.081,.766},
        {.476,3.109,.964,.681},{.711,3.147,.69,.466}},.801,24);
    for (double U:{-2.171,-.239})
    {
        M.Ring(Grey,P(U,0,3.061),X,.883,.041,30);
        for (double S:{-1.,1.})
        {
            M.Bar(Grey,P(U,S*.977,2.477),P(U,S*1.119,3.216),.079,.064);
            M.Bar(Alloy,P(U,S*1.119,3.216),P(U,S*.883,3.607),.081,.067);
            M.Bar(Grey,P(U,S*.883,3.611),P(U,S*.411,3.831),.079,.064);
        }
    }
    M.Rod(Gun,P(-1.158,0,3.701),P(-1.158,0,3.966),.33,18);
    M.Rod(Band,P(-1.158,0,3.939),P(-1.158,0,4.037),.364,18);
    M.Press(Paint,P(1.846,0,2.557),P(2.269,2.111,.391),.074);
    Wind.Loft(Glass,{{.819,3.396,.807,.557},{.991,3.367,.916,.724},
        {2.451,3.339,.933,.729},{2.811,3.167,.877,.543},
        {2.934,2.929,.856,.314}},.197);
    M.Press(Carbon,P(1.757,0,4.039),P(2.131,2.054,.137),.046);
    M.Press(Paint,P(1.776,0,4.127),P(2.213,2.077,.111),.041);
    D.Cabin(.899,2.796,3.593,1.934,2.869);
    D.GlazedCabin(.896,2.671,1.133);
    M.Press(Band,P(2.991,0,2.373),P(.227,1.576,.267),.057);
    M.Press(Gun,P(-2.893,0,2.419),P(.229,3.309,.244),.069);
    M.Rod(Carbon,P(-3.103,0,2.413),P(-3.098,0,3.266),.083,14);
    M.Bar(Grey,P(-3.099,0,3.196),P(-2.714,0,3.513),.127,.157);
    for (int K=0;K<4;K++)
    {
        const double S=K%2?1.:-1.;
        const P Hub=D.Hub(K),Bar=Hub*P(1,0,0)+Z*2.219,Anchor=Bar+Y*S*1.177;
        M.Bar(Gun,Bar,Anchor,.311,.241);
        M.Bar(Paint,Bar+P(.534,0,.216),Anchor,.174,.187);
        M.Rod(Grey,Anchor-Z*.551,Anchor+Z*.151,.149,12);
        FMesh& Post=D.Add(static_cast<EChannel>(LinkFL+K),Anchor);
        Post.Rod(Alloy,Anchor,Hub-Y*S*.331,.084,14);
        Post.Rod(Gun,Hub-Y*S*.337,Hub,.204,14);
        Post.Bar(Carbon,Hub-Y*S*.336,Anchor+X*.221,.113,.119);
    }
    for (double S:{-1.,1.})
    {
        auto V=[&](double U,double Out,double Up){return P(U,S*Out,Up);};
        M.Bar(Band,V(-2.589,.989,3.193),V(.341,1.039,3.201),.123,.093);
        M.Bar(Carbon,V(.871,.903,2.643),V(.896,.914,4.027),.109,.107);
        M.Bar(Paint,V(2.947,.849,2.636),V(2.581,.917,4.099),.137,.154);
        M.Bar(Grey,V(1.567,.939,2.697),V(1.433,.936,4.057),.064,.079);
        M.Rod(Gun,V(2.491,.824,3.886),V(2.366,1.237,3.894),.033);
        M.Press(Carbon,V(2.331,1.253,3.806),P(.177,.157,.387),.071);
        M.Press(Glass,V(2.249,1.253,3.799),P(.043,.146,.334),.021);
        M.Press(Ice,V(2.886,.661,4.087),P(.057,.346,.119),.013);
        M.Press(Ice,V(3.047,.919,2.564),P(.071,.217,.151),.033);
        M.Press(Scarlet,V(-3.026,.944,2.431),P(.073,.157,.143),.027);
        Stop.Press(RedHot,V(-3.061,.944,2.431),P(.041,.157,.149),.017);
        const P Hinge=V(-2.896,1.571,2.467);
        M.Rod(Carbon,Hinge-Z*.169,Hinge+Z*.357,.096,12);
        FMesh& Boom=D.Add(S<0.?SprayL:SprayR,Hinge);
        auto Beam=[](double T,bool High){return P(4.224*T,0,High?.427-.237*T:0.);};
        for (int J=0;J<13;J++)
        {
            const double T=J/13.,Next=(J+1)/13.;
            Boom.Bar(Paint,Beam(T,true),Beam(Next,true),.064,.063);
            Boom.Bar(Gun,Beam(T,false),Beam(Next,false),.069,.067);
            Boom.Bar(Band,Beam(T,J%2>0),Beam(Next,J%2==0),.047,.046);
            Boom.Rod(Carbon,Beam(T,false)-Z*.057,Beam(Next,false)-Z*.057,.022,7);
            Boom.Tube(Grey,Beam(T,false),Beam(T,false)-Z*.116,.024,.043,8);
            Boom.Rod(Band,Beam(T,false)-Z*.113,Beam(T,false)-Z*.147,.041,8);
        }
        Boom.Bar(Band,Beam(1.,false),Beam(1.,true),.057,.057);
        Boom.Sphere(Orange,Beam(1.,true),P(.051,.059,.061),10);
    }
    for (double U:{.371,.849})
        M.Bar(Grey,P(U,-1.189,.794),P(U,-1.191,2.351),.06,.063);
    for (int K=0;K<6;K++)
        M.Block(Gun,P(.601,-1.193,.831+.291*K),P(.534,.214,.067));
}
}

void FDesign::EquipmentYard()
{
    if (Is(TEXT("orchard"))) Yard::Harrow(*this);
    else if (Is(TEXT("miniloader"))) Yard::Trowel(*this);
    else Yard::Clockmaker(*this);
}
}
