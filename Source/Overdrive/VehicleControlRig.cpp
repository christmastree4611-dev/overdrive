#include "VehicleControlRig.h"
#include "VehicleAttitude.h"

namespace OD::Coachwork {
namespace Controls {
const FFinish Ivory(233,221,187),Wood(113,49,28),Brass(204,144,69,EMat::Metal);
const FFinish Cloth(23,29,38,EMat::Matte),Palm(11,13,16,EMat::Rubber),Pad(53,59,68,EMat::Rubber);
const FFinish Cool(71,205,249,EMat::Unlit),Hot(255,69,35,EMat::Unlit),Light(217,234,249,EMat::Unlit);

static P Tick(double T)
{
    const double Angle=(T-.5)*4.419;
    return P(0,FMath::Sin(Angle),FMath::Cos(Angle));
}
}

void FControlRig::Set(const FDesign& D)
{
    Eye=D.Eye;
    Panel=D.DisplayCenter;
    Scale=D.Spec.Ability==TEXT("wingsuit")?0.:D.DisplaySize;
    Reach=FMath::Max(.31,Panel.X-Eye.X);
    Kind=D.Spec.Kind;
    Paint=FFinish(D.Appearance.Suit,EMat::Matte);
    Accent=D.Accent; Accent.Mat=EMat::Matte;
    SpeedLimit=D.Spec.TopSpeed;
    RPM=D.Spec.Redline;
    Limit=FMath::Max(double(D.Spec.Steer),8.);
    IsBike=Kind==EKind::Bike||D.QuadBike()||D.Is(TEXT("ultralight"))||
        D.Spec.Ability==TEXT("jetski")||D.Is(TEXT("snowmobile"))||D.Is(TEXT("foilbike"))||D.Is(TEXT("subescoot"));
    Pedal=D.Bicycle();
    HandlebarMirror=IsBike&&!Pedal&&Kind!=EKind::Plane&&Kind!=EKind::Sub;
    const bool Enclosed=D.HasCabin&&!IsBike&&!D.Spec.Air()&&!D.Spec.Sea()&&Kind!=EKind::Hover;
    MirrorSpace=Enclosed?FMath::Clamp(D.H-Eye.Z-.044,.102,.201):0.;
    Drift=D.Spec.Ability==TEXT("drift")||D.Is(TEXT("drifttruck"));
    WingCar=D.Spec.Ability==TEXT("wings")||D.Spec.Ability==TEXT("trident");
    Sticks=D.Spec.Ability==TEXT("tank")||D.Spec.Ability==TEXT("dozer");
    const bool Race=D.Circuit()||D.Is(TEXT("formula"))||D.Is(TEXT("kart"))||
        D.Is(TEXT("blade"))||D.Is(TEXT("trident"))||D.Is(TEXT("rocket"))||
        (D.Profile&&(D.Profile->Number||D.Profile->Has(TEXT("hyper"))||D.Profile->Has(TEXT("wedge"))));
    const bool Classic=D.PeriodCabin();
    const bool Utility=D.Commercial()||D.Industrial()||Sticks;
    Style=IsBike?EStyle::Bar:D.Spec.Air()?EStyle::Air:D.Spec.Sea()||Kind==EKind::Hover?EStyle::Marine:
        Classic?EStyle::Classic:Race?EStyle::Race:Utility?EStyle::Utility:EStyle::Street;
    const bool Bar=Style==EStyle::Bar;
    const bool Air=Style==EStyle::Air;
    const double Forward=FMath::Clamp(Reach*(Bar?.823:.716),Bar?.391:.336,.621);
    Radius=FMath::Clamp(Forward*(Bar?.679:Air?.296:Classic?.299:.281),Bar?.217:.097,Bar?.349:.173);
    Hand=FMath::Clamp(Forward/.556,.609,.989);
    const double Top=Bar?.416:Air?.377:.414;
    Center=Eye+P(Forward,0,-Forward*Top-(Bar?0.:Radius*(Air?.733:.961)));
    Gauges=!Bar&&Style!=EStyle::Race;
}
P FControlRig::Dial(double Sign) const
{
    if (Style==EStyle::Air||Style==EStyle::Marine) return Panel+Attitude::Center(Sign)*Scale;
    return Panel+P(-.052,.349*Sign,-.019)*Scale;
}
P FControlRig::Grip(double Sign) const
{
    if (Style==EStyle::Bar) return P(-.031,Sign*Radius,.003);
    if (Style==EStyle::Air||Sticks) return P(-.026,.971*Sign,.486)*Radius;
    if (Style==EStyle::Race) return P(-.029,.914*Sign,.573)*Radius;
    return P(-.011,.741*Sign,.671)*Radius;
}
P FControlRig::Wrist(double Sign) const
{
    return Grip(Sign)+P(-.071,Sign*.014,-.034)*Hand;
}

void FControlRig::Glove(FMesh& M,double Sign) const
{
    using namespace Controls;
    const bool Bar=Style==EStyle::Bar;
    const bool Vertical=Style==EStyle::Air||Style==EStyle::Race||Sticks;
    const P At=Grip(Sign),End=Wrist(Sign);
    const P Out=Bar?Z:Vertical?Y*Sign:P(0,Sign*.741,.671);
    const P Along=(Out^X)*Sign;
    const FFinish Shell=Style==EStyle::Classic?Wood:Style==EStyle::Race||Style==EStyle::Street?Paint:Cloth;
    const FFinish Seam=Style==EStyle::Classic?Ivory:Style==EStyle::Race?Accent:White;
    // A single continuous shell over the hand avoids intersecting the
    // gauntlet, palm and knuckle pads where the wrist bends around the rim.
    auto Core=[&](double T){
        return FMath::Lerp(End-X*(.027*Hand),At-X*(.013*Hand),T);};
    auto Normal=[&](double V){
        return Along*FMath::Sin(V*Tau)+Out*FMath::Cos(V*Tau);};
    auto ShellAt=[&](double U,double V){
        const double C=Super(FMath::Cos(V*Tau),.798),T=Super(FMath::Sin(V*Tau),.798);
        const double Width=.039+.016*FMath::Sin(U*2.373);
        const double Rise=.036+.015*FMath::Sin(U*2.397);
        return Core(U)+(Out*(C*Rise)+Along*(T*Width))*Hand;};
    M.Surface(Shell,7,20,ShellAt,[&](double,double V){return Normal(V);},true);
    M.Cap(Shell,Core(0.),Out,Along,.037*Hand,.041*Hand,18,-X,.798);
    M.Cap(Palm,Core(1.),Out,Along,.047*Hand,.051*Hand,18,X,.798);
    auto Inset=[&](FFinish Color,double Begin,double Span,double Track,double Size,double Offset,double Bend){
        auto UV=[&](double U,double V){return Track+Size*(V-.5)+Bend*(U-.5);};
        M.Surface(Color,5,4,[&](double U,double V){
            const double T=UV(U,V);
            return ShellAt(Begin+U*Span,T)+Normal(T)*Hand*Offset;
        },[&](double U,double V){return Normal(UV(U,V));});};
    for (double Side:{-1.,1.})
    {
        Inset(Palm,.04,.857,Side*.201,.086,.0013,-Side*.031);
        Inset(Seam,.073,.721,Side*.159,.009,.0023,-Side*.031);
        Inset(Seam,.257,.269,Side*.049,.033,.0026,-Side*.084);
    }
    for (int I=0;I<4;I++)
    {
        const double Track=(I-1.5)*.061;
        Inset(Pad,.596,.241,Track,.052,.0028,.003);
        Inset(Cloth,.644,.117,Track,.041,.0038,.003);
    }
    // Finger joints fold from the outside of the grip around the far side
    // of the rim. The thumb curls back on the inside of the spoke.
    for (int I=0;I<4;I++)
    {
        const double Length=I==0?.883:I==3?.946:1.;
        P Base=At+Along*((I-1.5)*.022*Hand);
        const P Proximal=Base+(Out*.039-X*.026)*Hand;
        const P Middle=Base+(Out*.034+X*.023)*Hand;
        const P Tip=Base+(Out*.009+X*(.038*Length))*Hand;
        M.Rod(Shell,Proximal,Middle,.013*Hand,7);
        M.Sphere(Pad,Proximal,P(.015)*Hand,8);
        M.Rod(Pad,Middle,Tip,.011*Hand,7);
        M.Rod(Palm,Tip,Base+(X*.019-Out*.021)*Hand,.009*Hand,7);
    }
    const P ThumbBase=At+(-X*.041-Along*.027-Out*.011)*Hand;
    const P ThumbJoint=At+(-X*.031-Along*.046-Out*.029)*Hand;
    const P ThumbTip=At+(-X*.009-Along*.052-Out*.04)*Hand;
    M.Rod(Shell,ThumbBase,ThumbJoint,.022*Hand,9);
    M.Sphere(Shell,ThumbJoint,P(.023)*Hand,9);
    M.Rod(Pad,ThumbJoint,ThumbTip,.018*Hand,8);
    M.Sphere(Pad,ThumbTip,P(.017)*Hand,8);
}
void FControlRig::Sleeve(FMesh& M,bool Upper) const
{
    using namespace Controls;
    const FFinish Fabric=Style==EStyle::Classic?Wood:Style==EStyle::Race?Paint:Cloth;
    const FFinish Stripe=Style==EStyle::Classic?Ivory:Style==EStyle::Race?Accent:Paint;
    if (Upper)
    {
        M.Tube(Fabric,O,X,.084*Hand,.069*Hand,14);
        M.Rod(Stripe,X*.451,X*.524,.081*Hand,12);
        M.Sphere(Pad,X,P(.193,.069,.069)*Hand,12);
        return;
    }
    M.Tube(Fabric,O,X,.067*Hand,.049*Hand,14);
    M.Rod(Stripe,X*.539,X*.639,.063*Hand,14);
    M.Rod(Pad,X*.733,X*.824,.059*Hand,14);
    M.Rod(Black,X*.817,X*.999,.057*Hand,14);
    M.Rod(Stripe,X*.844,X*.909,.059*Hand,14);
    M.Rod(White,X*.913,X*.939,.06*Hand,14);
    for (double Sign:{-1.,1.})
        M.Bar(Stripe,P(.096,Sign*.03*Hand,.059*Hand),P(.713,Sign*.021*Hand,.053*Hand),
            .014*Hand,.008*Hand);
}
void FControlRig::Rim(FMesh& M) const
{
    using namespace Controls;
    const bool Vintage=Style==EStyle::Classic;
    const bool Race=Style==EStyle::Race;
    const bool Marine=Style==EStyle::Marine;
    const FFinish Metal=Vintage?Bright:Marine?Alloy:Gun;
    const FFinish Band=Vintage?Wood:Marine?Grey:Leather;
    const FFinish Plate=Vintage?Brass:Race?Paint:Marine?White:Carbon;
    auto Arc=[&](double U){
        const double Angle=U*Tau;
        const double Y0=FMath::Sin(Angle),Z0=FMath::Cos(Angle);
        if (Race) return P(0,Super(Y0,.573),Super(Z0,.47)*.758)*Radius;
        return P(0,Y0,Vintage||Marine?Z0:FMath::Max(-.864,Z0))*Radius;};
    auto Skin=[&](double U,double V){
        const P Tangent=(Arc(U+.007)-Arc(U-.007)).GetSafeNormal();
        const P Out=(X^Tangent).GetSafeNormal();
        const double Size=Hand*(Vintage?.013:Marine?.014:Race?.018:.0169);
        return Arc(U)+(X*FMath::Cos(V*Tau)+Out*FMath::Sin(V*Tau))*Size;};
    M.Surface(Band,52,8,Skin,[&](double U,double V){return Skin(U,V)-Arc(U);},true);
    if (Vintage)
    {
        for (int I=0;I<12;I++)
        {
            const double T=I/12.;
            M.Sphere(Brass,Arc(T)-X*.013*Hand,P(.0048)*Hand,8);
        }
    }
    else
    {
        for (int I=0;I<28;I++)
        {
            const double T=.024+.034*I;
            const P P0=Arc(T)*.968-X*.0164*Hand;
            const P P1=Arc(T+.013)*.968-X*.0164*Hand;
            M.Rod(Race?White:Paint,P0,P1,.0023*Hand,5);
        }
        M.Bar(Hot,Arc(-.013),Arc(.013),.041*Hand,.04*Hand);
        M.Bar(White,Arc(-.003),Arc(.003),.044*Hand,.042*Hand);
    }
    M.Rod(Gun,X*.019,X*.216,.037*Hand,14);
    M.Rod(Band,-X*.021,X*.047,Radius*.361,22);
    M.Rod(Metal,-X*.027,-X*.016,Radius*.287,22);
    M.Rod(Plate,-X*.033,-X*.026,Radius*.236,20);
    if (Race)
    {
        M.Press(Carbon,-X*.012,P(.052,1.73*Radius,.906*Radius),.018,.544);
        M.Press(Pad,-X*.039,P(.011,1.17*Radius,.817*Radius),.009,.477);
        M.Bar(White,P(-.049,-.037,.017),P(-.049,.037,.017),.009,.007);
    }
    const P Emblem=Race?-X*.048:-X*.036;
    for (double S:{-1.,1.})
    {
        M.Bar(Vintage?Brass:Light,Emblem+P(0,S*.019,.008)*Hand,Emblem+P(0,S*.005,-.01)*Hand,.007,.006);
        const P Inner=Y*S*Radius*.221;
        M.Foil(Metal,Inner-Z*Radius*.197,Inner+Z*Radius*.19,P(.04,S*.961,.199)*Radius,
            P(.04,S*.989,-.011)*Radius,.026*Hand,X);
        if (Vintage)
        {
            for (int I=0;I<3;I++)
            {
                const P Hole=Inner+P(0,S*(.221+.157*I),.021+.019*I)*Radius;
                M.Rod(Black,Hole-X*.016,Hole-X*.011,Radius*(.087-.013*I),10);
            }
        }
        else
        {
            const P Button=Inner+P(0,S*.291,.037)*Radius-X*.021;
            M.Press(Pad,Button,P(.031,.071,.051)*Hand,.011);
            for (int I=-1;I<=1;I++)
            {
                const P Key=Button+P(-.014,S*I*.021,.011)*Hand;
                const FFinish Face=Race?(I==-1?Cool:I?Hot:Amber):I?White:Paint;
                M.Rod(Face,Key-X*.006,Key+X*.004,.008*Hand,8);
            }
            M.Bar(Race?Amber:Grey,Button+P(-.017,-.023,-.009)*Hand,Button+P(-.017,.023,-.009)*Hand,.008,.006);
            const P Paddle=P(.054*Hand,S*Radius*.679,.041*Hand);
            M.Press(Grey,Paddle,P(.024,.033,.121)*Hand,.008);
            M.Press(Carbon,Paddle-X*.011*Hand,P(.019,.029,.083)*Hand,.006);
            M.Bar(White,Paddle+P(-.019,-.01,.024)*Hand,Paddle+P(-.019,.01,.024)*Hand,.007,.004);
            if (S>0.) M.Bar(White,Paddle+P(-.018,0,.014)*Hand,Paddle+P(-.018,0,.034)*Hand,.007,.004);
        }
    }
    M.Foil(Metal,P(0,-.17,-.182)*Radius,P(0,.17,-.182)*Radius,
        P(0,.071,Race?-.739:-.924)*Radius,P(0,-.071,Race?-.739:-.924)*Radius,.023*Hand,X);
    if (!Vintage)
        M.Bar(Paint,P(-.013,0,-Radius*.338),P(-.013,0,-Radius*.759),.014,.024);
}
void FControlRig::Yoke(FMesh& M) const
{
    using namespace Controls;
    M.Rod(Gun,O,X*.247,.033*Hand,14);
    M.Press(Carbon,O,P(.093,.141,.11)*Hand,.021,.492);
    M.Press(Black,-X*.047*Hand,P(.017,.109,.084)*Hand,.006);
    for (double S:{-1.,1.})
    {
        const P At=Grip(S);
        const P Foot=At-Z*.119*Hand;
        const P Peak=At+Z*.079*Hand;
        if (Sticks)
            M.Bar(Grey,Foot,P(.094,S*.166,-.263)*Hand,.041*Hand,.044*Hand);
        else
            M.Bar(Carbon,-Z*.019,Foot,.051*Hand,.061*Hand);
        M.Rod(Gun,Foot,Peak,.027*Hand,12);
        M.Rod(Rubber,At-Z*.061*Hand,At+Z*.054*Hand,.032*Hand,14);
        M.Press(Leather,Peak,P(.079,.068,.053)*Hand,.016);
        M.Rod(S<0.?Hot:Cool,Peak-X*.037*Hand,Peak-X*.046*Hand,.014*Hand,10);
        M.Bar(Alloy,Peak+P(-.039,-.02,.023)*Hand,Peak+P(-.039,.02,.023)*Hand,.011,.007);
    }
}
void FControlRig::Handlebar(FMesh& M) const
{
    using namespace Controls;
    const P Stem(.067,0,-.061);
    M.Rod(Carbon,Stem,Stem+P(.041,0,-.253),.033);
    M.Press(Gun,Stem,P(.103,.206,.091),.027);
    for (double S:{-1.,1.})
    {
        const P At=Grip(S);
        const P Bend(.041,S*Radius*.433,-.048);
        const P Bar=At+P(0,-S*.119,-.011);
        M.Rod(Grey,Stem,Bend,.021,10);
        M.Rod(Pedal?Grey:Alloy,Bend,Bar,.017,10);
        M.Rod(Grey,Bar,At+Y*S*.082,.017,10);
        M.Rod(Rubber,At-Y*S*.073,At+Y*S*.091,.026,14);
        M.Rod(Paint,At+Y*S*.077,At+Y*S*.093,.028,14);
        M.Press(Leather,Bar,P(.093,.069,.109)*Hand,.014,.372);
        M.Press(S<0.?Hot:Cool,Bar+P(-.051,0,.026)*Hand,P(.016,.038,.021)*Hand,.008);
        M.Rod(Grey,Bar,Bar+X*.087,.013);
        M.Rod(Alloy,Bar+X*.087,At+P(.074,S*.071,.021),.01,10);
        M.Sphere(Grey,At+P(.074,S*.071,.021),P(.017),10);
        if (HandlebarMirror)
        {
            const P GlassAt(.197,S*(Radius+.109),.109);
            M.Rod(Gun,Bar,GlassAt,.013,10);
            M.Press(Paint,GlassAt,P(.083,.174,.104),.021,.554);
            M.Press(Grey,GlassAt-X*.04,P(.017,.151,.084),.011,.547);
            M.Press(Glass,GlassAt-X*.047,P(.017,.139,.077),.011,.55);
        }
    }
}
namespace Controls {
struct FScale
{
    double Max;
    int Major;
    FScale(double Range,int Step,int Target)
    {
        const int Space=FMath::Max(Step,FMath::CeilToInt(Range/(Step*Target))*Step);
        Major=FMath::Max(3,FMath::CeilToInt(Range/Space));
        Max=Major*Space;
    }
};
static FScale SpeedRange(double MetersPerSec){return FScale(MetersPerSec*3.6*1.045,10,8);}
static FScale RevRange(double Rpm){return FScale(Rpm*.001,1,7);}
static P Location(double Side)
{
    return P(Side==0.?-.011:-.007,Side*.27,Side==0.?.009:-.028);
}
static double Bezel(double Side){return Side==0.?.137:.096;}

// Small inlaid markings are emitted directly to avoid the body panel area
// threshold. Distances here are fractions of the dial face radius.
static void Gradations(FMesh& M,P Center,double Radius,FScale Range,bool Speedometer,bool Tachometer,double Redline)
{
    const FFinish Ink(40,27,20,EMat::Unlit),Cinnabar(192,35,19,EMat::Unlit);
    const P Face=Center+X*(Radius*.108);
    auto Stroke=[&](P A,P B,double Width,FFinish Color)
    {
        const P Edge=(X^(B-A)).GetSafeNormal()*Width;
        auto& Section=M.Sections.FindOrAdd(EMat::Unlit);
        const int32 Start=FMesh::Point(Section,Face+(A+Edge)*Radius,-X,Color.Color);
        FMesh::Point(Section,Face+(B+Edge)*Radius,-X,Color.Color);
        FMesh::Point(Section,Face+(B-Edge)*Radius,-X,Color.Color);
        FMesh::Point(Section,Face+(A-Edge)*Radius,-X,Color.Color);
        FMesh::Indices(Section,Start,Start+1,Start+2,-X);
        FMesh::Indices(Section,Start,Start+2,Start+3,-X);
    };
    auto Mark=[&](P At,int Value,FFinish Color)
    {
        static constexpr int Code[]={63,6,91,79,102,109,125,7,127,111};
        const int Count=Value>99?3:Value>9?2:1;
        const double Size=Speedometer?.071:.081;
        for (int N=0;N<Count;N++,Value/=10)
        {
            const P Delta=At+Y*(.5*(Count-1)-N)*Size*1.317;
            const int Digits=Code[Value%10];
            const P V=Z*Size,H=Y*Size*.468;
            const P Segments[6]={Delta+V-H,Delta+V+H,Delta+H,Delta-V+H,Delta-V-H,Delta-H};
            for (int I=0;I<7;I++) if (Digits&(1<<I))
                Stroke(Segments[I==6?2:I],Segments[I==6?5:(I+1)%6],Size*.131,Color);
        }
    };
    const int Divisions=Range.Major*5;
    for (int I=0;I<=Divisions;I++)
    {
        const double T=double(I)/Divisions;
        const P Dir=Tick(T);
        const bool Major=I%5==0;
        const FFinish Color=Tachometer&&Range.Max*T>=Redline*.00084?Cinnabar:
            !Speedometer&&!Tachometer&&T<.161?Cinnabar:Ink;
        Stroke(Dir*(Major?.754:.842),Dir*.964,Major?.021:.009,Color);
        if (Major)
        {
            const int Value=FMath::RoundToInt(T*Range.Max);
            if (Speedometer||Tachometer||I==0||I==Divisions||I*2==Divisions) Mark(Dir*.626,Value,Color);
        }
    }
    if (Tachometer)
        for (int I=0;I<3;I++) Stroke(P(0,(I-1)*.069,.193),P(0,(I-1)*.069,.26),.021,Cinnabar);
}
}

void FControlRig::Analogue(FMesh& M) const
{
    using namespace Controls;
    const FFinish Enamel(219,203,167,EMat::Unlit),Edge(106,71,38,EMat::Metal);
    M.Press(Wood,P(.089,0,-.067)*Scale,P(.157,1.021,.219)*Scale,.051*Scale,.413);
    M.Press(Brass,P(.029,0,-.157)*Scale,P(.079,1.031,.023)*Scale,.011*Scale);
    for (int I=0;I<13;I++)
    {
        const double Depth=.024-I*.013;
        const FFinish Grain(I%2?89:132,47,26);
        M.Surface(Grain,24,1,[&](double U,double V)
        {
            return P(.0097,(U-.5)*.918,Depth+.0037*V+.0067*FMath::Sin(U*12.+I*.27)
                +.004*FMath::Sin(U*22.+I*.33))*Scale;
        },[](double,double){return -X;});
    }
    for (double Side:{-1.,0.,1.})
    {
        const P C=Location(Side)*Scale;
        const double R=Bezel(Side)*Scale;
        // A recessed ivory face, rolled edge and three individually driven
        // needles share the same local centres as the underlying instruments.
        M.Rod(Rubber,C+X*R*1.014,C+X*R*.221,R*1.137,38);
        M.Rod(Brass,C+X*R*.427,C+X*R*.17,R*1.089,38);
        M.Ring(Bright,C+X*R*.171,X,R*1.086,R*.041,44,6);
        M.Ring(Edge,C+X*R*.143,X,R*1.001,R*.057,44,6);
        M.Rod(Enamel,C+X*R*.194,C+X*R*.145,R*.988,44);
        M.Ring(Brass,C+X*R*.126,X,R*.743,R*.009,44,4);
        M.Rod(Gun,C-X*R*.079,C+X*R*.124,R*.119,16);
        M.Rod(Brass,C-X*R*.106,C-X*R*.076,R*.074,14);
        const FScale Range=Side==0.?SpeedRange(SpeedLimit):Side<0.?RevRange(RPM):FScale(100.,25,4);
        Gradations(M,C,R,Range,Side==0.,Side<0.,RPM);
    }
    for (double Side:{-1.,1.})
    {
        const P Knob=P(.001,Side*.441,-.064)*Scale;
        M.Rod(Brass,Knob+X*.031*Scale,Knob-X*.009*Scale,.033*Scale,16);
        M.Rod(Pad,Knob-X*.007*Scale,Knob-X*.033*Scale,.022*Scale,12);
        M.Rod(Ivory,Knob-X*.031*Scale,Knob-X*.043*Scale,.027*Scale,14);
        M.Bar(Edge,Knob+P(-.044,-.013,0)*Scale,Knob+P(-.044,.013,0)*Scale,.004*Scale,.009*Scale);
    }
}

void FControlRig::GaugesAndTrim(FMesh& M) const
{
    using namespace Controls;
    if (Style==EStyle::Classic)
    {
        Analogue(M);
        return;
    }
    const bool Classic=Style==EStyle::Classic,Plane=Style==EStyle::Air;
    const FFinish PanelTrim=Classic?Wood:Style==EStyle::Utility?Gun:Cloth;
    const FFinish Edge=Classic?Brass:Plane?Grey:Alloy;
    if (!Gauges)
    {
        if (Style==EStyle::Race)
        {
            for (double S:{-1.,1.})
            {
                const P A(.076,S*.299,-.017);
                M.Press(Carbon,A*Scale,P(.113,.103,.21)*Scale,.021);
                for (int I=0;I<3;I++)
                {
                    const P DialPoint=(A+P(-.062,0,.058*(I-1)))*Scale;
                    M.Rod(Pad,DialPoint+X*.014,DialPoint-X*.017,.026*Scale,10);
                    M.Rod(I==0?Cool:I==1?Light:Hot,DialPoint-X*.017,DialPoint-X*.023,.013*Scale,10);
                }
            }
        }
        return;
    }
    M.Press(PanelTrim,P(.083,0,-.069)*Scale,P(.147,.964,.193)*Scale,.041*Scale,.374);
    if (Style==EStyle::Marine||Plane||Style==EStyle::Utility)
    {
        M.Press(PanelTrim,P(.151,0,-.342)*Scale,P(.291,1.087,.441)*Scale,.041*Scale,.366);
        for (double S:{-1.,1.})
        {
            M.Bar(Plane?Grey:Paint,P(.019,.51*S,-.203)*Scale,P(.021,.47*S,-.137)*Scale,.053*Scale,.041*Scale);
            M.Press(Gun,P(.003,.402*S,-.218)*Scale,P(.024,.199,.087)*Scale,.016);
            for (int K=0;K<3;K++)
            {
                const P Knob=P(-.011,(.352+.051*K)*S,-.216)*Scale;
                M.Rod(Black,Knob,Knob-X*.013*Scale,.021*Scale,10);
                M.Rod(K==2?Cool:White,Knob-X*.011*Scale,Knob-X*.016*Scale,.011*Scale,8);
            }
        }
    }
    M.Press(Edge,P(.02,0,-.133)*Scale,P(.029,.976,.011)*Scale,.006*Scale);
    const double Rad=.093*Scale;
    for (double S:{-1.,1.})
    {
        const P C=Dial(S)-Panel;
        if (Plane||Style==EStyle::Marine)
        {
            Attitude::Housing(M,C,Attitude::Radius*Scale,S<0.,Plane);
            continue;
        }
        M.Rod(PanelTrim,C+X*(Rad*1.19),C+X*(Rad*.129),Rad*1.207,24);
        M.Ring(Edge,C+X*(Rad*.123),X,Rad*1.023,Rad*.059,32,5);
        M.Rod(Classic?Ivory:Palm,C+X*(Rad*.188),C+X*(Rad*.088),Rad*.978,36);
        M.Ring(Classic?Wood:Grey,C+X*(Rad*.081),X,Rad*.563,Rad*.011,26,4);
        for (int I=0;I<=40;I++)
        {
            const P Dir=Tick(I/40.);
            const P Tangent=X^Dir;
            const bool Major=I%5==0;
            const FFinish Mark=I>=33?(S<0.?Hot:Cool):Classic?Black:Light;
            const P From=C+Dir*(Rad*(Major?.677:.793))+X*(Rad*.067);
            const P To=C+Dir*(Rad*.943)+X*(Rad*.067);
            const P Edge0=Tangent*(Rad*(Major?.031:.014));
            auto& Section=M.Sections.FindOrAdd(Mark.Mat);
            const int32 Base=FMesh::Point(Section,From-Edge0,-X,Mark.Color);
            FMesh::Point(Section,From+Edge0,-X,Mark.Color);
            FMesh::Point(Section,To+Edge0,-X,Mark.Color);
            FMesh::Point(Section,To-Edge0,-X,Mark.Color);
            FMesh::Indices(Section,Base,Base+1,Base+2,-X);
            FMesh::Indices(Section,Base,Base+2,Base+3,-X);
        }
        const P Label=C-Z*(Rad*.616)+X*(Rad*.043);
        M.Bar(S<0.?Hot:Cool,Label-Y*(Rad*.207),Label+Y*(Rad*.207),Rad*.031,Rad*.046);
        M.Rod(Grey,C-X*.011,C+X*(Rad*.047),Rad*.134,12);
        M.Rod(Classic?Brass:White,C-X*.014,C-X*.011,Rad*.059,12);
        for (int I=0;I<10;I++)
        {
            const P Stitch=P(.006,S*(.043+.041*I),-.146)*Scale;
            M.Bar(Classic?Ivory:Paint,Stitch-Y*.009*Scale,Stitch+Y*.009*Scale,.009*Scale,.009*Scale);
        }
    }
}
void FControlRig::RearView(FMesh& Mesh) const
{
    // Coordinates on the lens are half-screen units. The image is flipped
    // once, on the mesh, so the capture can be shared with other displays.
    constexpr double HalfWidth=.19,HalfHeight=.059375,Corner=.013;
    Mesh.Surface(FFinish(FColor::White,EMat::Unlit),1,12,[](double U,double V){
        const double H=HalfHeight*(2.*V-1.);
        const double Edge=FMath::Max(0.,FMath::Abs(H)-HalfHeight+Corner);
        const double Radius=FMath::Sqrt(FMath::Max(0.,Corner*Corner-Edge*Edge));
        return P(-.007,(U*2.-1.)*(HalfWidth-Corner+Radius),H);
    },[](double,double){return -X;});
    for (auto& Point:Mesh.Sections.FindChecked(EMat::Unlit).ProcVertexBuffer)
    {
        Point.UV0=FVector2D(.5-Point.Position.Y/(200.*HalfWidth),.5-Point.Position.Z/(200.*HalfHeight));
        Point.Tangent.TangentX=-Y;
    }
    Mesh.Press(Black,P(.002,0,0),P(.014,.396,.134),.003,.213);
    Mesh.Press(Charcoal,P(.017,0,.001),P(.029,.409,.147),.009,.266);
    Mesh.Press(Gun,P(.036,0,.024),P(.014,.067,.053),.009,.348);
    Mesh.Bar(Black,P(.033,0,.027),P(.079,0,.354),.038,.031);
    Mesh.Bar(Charcoal,P(.027,0,.068),P(.067,0,.328),.021,.017);
    Mesh.Press(Rubber,P(.004,0,-.071),P(.017,.089,.016),.004);
    Mesh.Block(FFinish(61,205,166,EMat::Lamp),P(-.009,.027,-.067),P(.006,.014,.004));
}
FTransform FControlRig::RearPose(double Fov) const
{
    const double Lens=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Fov,50.,135.)*.5));
    const double Span=FMath::Min(MirrorSpace*1.954,.342*Lens);
    const P Centerline=Eye+P(Span/Lens,.341*Span,.384*Span);
    return FTransform(FQuat::Identity,Centerline*100.,P(Span));
}
void FControlRig::Build(FMesh (&Meshes)[Count]) const
{
    if (Scale<=0.) return;
    GaugesAndTrim(Meshes[Fascia]);
    FMesh& Wheel=Meshes[Steering];
    if (Style==EStyle::Bar) Handlebar(Wheel);
    else if (Style==EStyle::Air||Sticks) Yoke(Wheel);
    else Rim(Wheel);
    for (double Sign:{-1.,1.})
    {
        Glove(Wheel,Sign);
        Sleeve(Meshes[Sign<0.?CuffLeft:CuffRight],false);
        Sleeve(Meshes[Sign<0.?ArmLeft:ArmRight],true);
        if (Style==EStyle::Air||Style==EStyle::Marine)
        {
            const double R=Attitude::Radius*Scale;
            if (Sign<0.)
                Meshes[Tach].Tri(Attitude::Safety,P(-.099,-.111,.726)*R,P(-.099,.111,.726)*R,
                    P(-.099,0,.947)*R,-X);
            else Attitude::Card(Meshes[Speed],R);
        }
        else if (Gauges&&Style!=EStyle::Classic)
        {
            auto& Needle=Meshes[Sign<0.?Tach:Speed];
            const FFinish Tip=Sign<0.?Controls::Hot:Controls::Cool;
            Needle.Bar(Tip,-Z*(.021*Scale),Z*(.079*Scale),.0045*Scale,.006*Scale);
            Needle.Rod(Tip,Z*(.067*Scale),Z*(.078*Scale),.0043*Scale,8);
        }
    }
    if (Style==EStyle::Classic)
    {
        for (double Side:{-1.,0.,1.})
        {
            FMesh& Needle=Meshes[Side<0.?Tach:Side==0.?Speed:Charge];
            const double R=Controls::Bezel(Side)*Scale;
            Needle.Foil(FFinish(184,36,24,EMat::Unlit),P(0,-.029,-.203)*R,P(0,.029,-.203)*R,
                P(0,.011,.871)*R,P(0,-.011,.871)*R,.029*R,X);
            Needle.Rod(Controls::Brass,-Z*.211*R,-Z*.119*R,.037*R,9);
        }
    }
}
FControlRig::FPose FControlRig::Pose(const FState& State) const
{
    FPose Result;
    const bool Bar=Style==EStyle::Bar;
    const bool Air=Style==EStyle::Air;
    const P Angular=State.Rot.UnrotateVector(State.Omega);
    double Steer=FMath::Clamp(State.Steer/Limit,-1.,1.);
    if (Sticks||Kind==EKind::Hover) Steer=FMath::Clamp(Angular.Z*.791,-1.,1.);
    const double Turn=Drift?1.931:Style==EStyle::Race?1.193:Style==EStyle::Marine?1.244:Sticks?.497:1.573;
    const double Flight=Air?1.:WingCar?Ease(State.Deployed):0.;
    const double Wheel=Lerp(-Turn*Steer,FMath::Clamp(-Angular.X*.221-Angular.Z*.144,-.572,.572),Flight);
    const FQuat Draw=Bar?FQuat(Z,.406*Steer):FQuat(Y,Air?.093:.127)*FQuat(X,Wheel);
    const P Hub=Center+X*(Flight*FMath::Clamp(Angular.Y*.037,-.063,.063));
    Result.Transform[Steering]=FTransform(Draw,Hub*100.);
    Result.Transform[Fascia]=FTransform(Panel*100.);
    for (double Sign:{-1.,1.})
    {
        // Solve a shoulder-to-grip chain with the elbows biased down and out.
        // Holding the glove on the wheel avoids slippage at maximum lock.
        const P End=Hub+Draw.RotateVector(Wrist(Sign));
        const P Start=Eye+P(-.089,Sign*.218,-.204);
        const P Gap=End-Start;
        const P Axis=Gap.GetSafeNormal();
        const P Bias(.136,Sign*.751,-.983);
        const P Plane=(Bias-Axis*(Axis|Bias)).GetSafeNormal();
        const double HalfSpan=Gap.Size()*.5;
        const double Rise=FMath::Sqrt(FMath::Max(.0021,.342*.342-HalfSpan*HalfSpan));
        const P Elbow=FMath::Lerp(Start,End,.493)+Plane*Rise;
        auto Segment=[](P A,P B){
            return FTransform((B-A).ToOrientationQuat(),A*100.,P((B-A).Size(),1.,1.));};
        Result.Transform[Sign<0.?ArmLeft:ArmRight]=Segment(Start,Elbow);
        Result.Transform[Sign<0.?CuffLeft:CuffRight]=Segment(Elbow,End);
        if (Air||Style==EStyle::Marine)
        {
            const FQuat Orientation=Sign<0.?Attitude::Roll(State.Rot.UnrotateVector(Z)):Attitude::Bearing(State.Rot);
            Result.Transform[Sign<0.?Tach:Speed]=FTransform(Orientation,Dial(Sign)*100.);
        }
        else if (Style!=EStyle::Classic)
        {
            const double Fraction=Sign<0.?Sat(State.Rpm/RPM):Sat(State.Vel.Size()/(SpeedLimit*1.118));
            Result.Transform[Sign<0.?Tach:Speed]=FTransform(FQuat(X,(.5-Fraction)*4.419),Dial(Sign)*100.);
        }
    }
    if (Style==EStyle::Classic)
    {
        auto SetNeedle=[&](int Index,double Side,double Fraction)
        {
            const P Base=Panel+Controls::Location(Side)*Scale;
            Result.Transform[Index]=FTransform(FQuat(X,(.5-Sat(Fraction))*4.419),Base*100.);
        };
        SetNeedle(Tach,-1.,State.Rpm*.001/Controls::RevRange(RPM).Max);
        SetNeedle(Speed,0.,State.Vel.Size()*3.6/Controls::SpeedRange(SpeedLimit).Max);
        SetNeedle(Charge,1.,State.Boost);
    }
    return Result;
}
}
