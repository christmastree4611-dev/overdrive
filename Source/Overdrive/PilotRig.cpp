#include "PilotRig.h"

namespace OD::RacingSuit {
using namespace Coachwork;
namespace Pattern {
struct FBand { double Height,Offset,Depth,Width; };
const FFinish Weave(23,30,39,EMat::Matte),Kevlar(39,46,55,EMat::Rubber),Shell(45,55,68);
const FFinish Reflector(210,222,224,EMat::Matte),Lining(14,18,23,EMat::Rubber);
template<int Count> static void Fabric(FMesh& M,FFinish Color,const FBand (&Bands)[Count],int Segments=18)
{
    M.Surface(Color,Count-1,Segments,[&](double U,double V)
    {
        const FBand& B=Bands[FMath::RoundToInt(U*(Count-1))];
        return P(B.Offset+B.Depth*FMath::Cos(Tau*V),B.Width*FMath::Sin(Tau*V),B.Height);
    },[](double,double V){return P(FMath::Cos(Tau*V),FMath::Sin(Tau*V),0);},true);
}
static void Waist(FMesh& M,FFinish Paint)
{
    M.Sphere(Weave,O,P(.157,.189,.131),20);
    M.Press(Lining,P(.003,0,.072),P(.297,.361,.083),.033,.749);
    M.Press(Gun,P(.153,0,.073),P(.037,.104,.071),.011,.396);
    M.Press(Carbon,P(.174,0,.073),P(.014,.079,.054),.006,.451);
    M.Rod(Grey,P(.177,0,.073),P(.187,0,.073),.022,12);
    M.Rod(Paint,P(.185,0,.073),P(.189,0,.073),.014,12);
    for (double S:{-1.,1.})
    {
        M.Block(Leather,P(.093,S*.141,.061),P(.077,.049,.113),FRotator(0,S*31.,0));
        M.Bar(Kevlar,P(-.126,S*.129,.023),P(.039,S*.187,-.017),.043,.047);
        M.Press(Leather,P(-.081,S*.156,.069),P(.107,.071,.131),.027,.376);
        M.Press(Shell,P(-.081,S*.162,.096),P(.111,.077,.058),.015,.481);
        M.Bar(Paint,P(-.116,S*.199,.096),P(-.037,S*.199,.096),.011,.013);
    }
}
static void Jacket(FMesh& M,FFinish Paint,FFinish Stripe)
{
    static constexpr FBand Cut[]={{.035,.001,.121,.158},{.132,.004,.127,.154},
        {.178,-.002,.119,.143},{.21,-.007,.122,.149},{.264,-.006,.121,.153},
        {.336,.003,.134,.176},{.386,.006,.146,.188},{.428,.004,.143,.203},
        {.469,-.005,.132,.211},{.498,-.012,.117,.191},{.529,-.006,.099,.14},{.552,0,.083,.087}};
    Fabric(M,Paint,Cut,28);
    M.Tube(Lining,Z*.514,Z*.683,.086,.078,18);
    M.Ring(Stripe,Z*.538,Z,.094,.013,20,5);
    M.Ring(Kevlar,Z*.555,Z,.084,.008,20,5);
    M.Bar(Gun,P(.134,0,.112),P(.123,0,.256),.017,.019);
    M.Bar(Weave,P(.123,0,.256),P(.156,0,.412),.014,.018);
    M.Bar(Weave,P(.156,0,.412),P(.072,0,.546),.019,.019);
    M.Rod(Alloy,P(.151,0,.424),P(.162,0,.462),.008,7);
    M.Press(Weave,P(-.126,0,.359),P(.064,.27,.249),.031,.577);
    M.Press(Kevlar,P(-.149,0,.363),P(.037,.223,.216),.016,.466);
    M.Press(Leather,P(-.142,0,.195),P(.051,.235,.116),.021,.761);
    for (int I=0;I<4;I++)
    {
        M.Press(Shell,P(-.166,0,.151+.029*I),P(.028,.193+.009*I,.024),.011,.532);
        M.Press(Weave,P(-.167,0,.273+.057*I),P(.017,.187,.017),.005,.509);
    }
    for (double S:{-1.,1.})
    {
        M.Sphere(Weave,P(-.006,S*.137,.254),P(.091,.033,.145),14);
        M.Bar(Lining,P(-.021,S*.16,.125),P(-.031,S*.178,.361),.027,.044);
        M.Bar(Stripe,P(.071,S*.169,.455),P(.158,S*.011,.374),.024,.033);
        M.Bar(Weave,P(.084,S*.162,.395),P(.147,S*.018,.339),.019,.021);
        M.Bar(Stripe,P(-.119,S*.153,.439),P(-.013,S*.186,.499),.028,.023);
        M.Bar(Stripe,P(-.013,S*.186,.499),P(.084,S*.156,.451),.031,.023);
        M.Bar(Lining,P(-.119,S*.12,.334),P(-.113,S*.111,.452),.047,.056);
        M.Rod(Grey,P(-.149,S*.117,.431),P(-.162,S*.117,.431),.013,8);
        M.Rod(Grey,P(-.148,S*.103,.307),P(-.161,S*.103,.307),.012,8);
        M.Bar(Reflector,P(-.178,S*.092,.428),P(-.178,0,.369),.024,.021);
        M.Bar(Paint,P(-.178,S*.092,.364),P(-.178,0,.308),.024,.021);
        M.Bar(Weave,P(-.104,S*.144,.345),P(-.097,S*.111,.213),.043,.056);
        for (int I=0;I<5;I++)
        {
            const double Level=.183+.024*I;
            M.Rod(Black,P(-.053,S*(.156+.003*I),Level),P(.017,S*.172,Level-.007),.007,6);
        }
        M.Bar(Stripe,P(.115,S*.041,.121),P(.066,S*.139,.196),.014,.021);
    }
    M.Press(Black,P(.126,-.086,.364),P(.019,.084,.043),.007,.422);
    for(int I=0;I<3;I++)
        M.Bar(I==2?Paint:White,P(.139,-.111+I*.019,.351),P(.139,-.095+I*.019,.377),.005,.009);
}
static void Pants(FMesh& M,double Sign,FFinish Paint,FFinish Stripe)
{
    static constexpr FBand Cut[]={{.03,0,.081,.085},{-.061,.009,.104,.094},
        {-.164,.014,.101,.092},{-.217,.015,.093,.084},{-.313,.013,.081,.076},
        {-.362,.006,.074,.067},{-.434,0,.071,.064}};
    Fabric(M,Weave,Cut);
    M.Bar(Kevlar,P(0,Sign*.091,-.019),P(0,Sign*.069,-.358),.039,.069);
    M.Bar(Paint,P(.022,Sign*.106,-.044),P(.021,Sign*.082,-.332),.033,.017);
    M.Bar(Stripe,P(-.019,Sign*.107,-.096),P(-.019,Sign*.084,-.299),.014,.021);
    M.Tube(Leather,-Z*.309,-Z*.391,.088,.079,18);
    for(int I=0;I<4;I++)
    {
        const double Height=-.294-I*.017;
        M.Bar(Kevlar,P(.087,-.053,Height),P(.087,.053,Height),.019,.011);
    }
    M.Sphere(Black,P(.009,0,-.427),P(.083,.078,.079),16);
    M.Press(Shell,P(.067,0,-.422),P(.069,.139,.157),.031,.612);
    M.Press(Paint,P(.092,0,-.429),P(.032,.131,.112),.014,.611);
    M.Bar(Stripe,P(.108,-.047,-.413),P(.108,.047,-.413),.007,.012);
    M.Rod(Gun,P(.038,Sign*.071,-.414),P(.038,Sign*.082,-.414),.027,10);
}
static void ShinPad(FMesh& M,double Sign,FFinish Paint,FFinish Stripe)
{
    static constexpr FBand Cut[]={{.011,0,.069,.071},{-.072,-.008,.077,.073},
        {-.157,-.016,.073,.069},{-.218,-.013,.065,.061},{-.293,-.007,.057,.052},
        {-.398,.004,.046,.048},{-.429,0,.046,.052}};
    Fabric(M,Weave,Cut);
    M.Tube(Kevlar,P(-.009,0,-.194),-Z*.414,.076,.061,16);
    M.Tube(Stripe,P(-.009,0,-.194),P(-.007,0,-.22),.079,.078,18);
    M.Tube(Paint,P(-.007,0,-.234),P(-.007,0,-.271),.076,.075,18);
    M.Press(Leather,P(.051,0,-.31),P(.047,.099,.156),.026,.619);
    M.Bar(Carbon,P(.024,Sign*.069,-.063),P(.018,Sign*.06,-.192),.033,.033);
    M.Bar(Paint,P(.023,Sign*.078,-.063),P(.031,Sign*.069,-.166),.023,.012);
    for (int I=0;I<4;I++) M.Block(Shell,P(.078,0,-.267-I*.026),P(.011,.067,.016));
    M.Bar(Gun,P(-.047,Sign*.053,-.276),P(-.047,Sign*.047,-.375),.021,.022);
}

static void Boots(FMesh& Back,FMesh& Tip,double Sign,FFinish Paint,FFinish Stripe)
{
    Back.Press(Rubber,P(.012,0,-.058),P(.179,.128,.039),.016,.496);
    Back.Press(Kevlar,P(.017,0,-.025),P(.169,.126,.069),.023,.557);
    Back.Sphere(Black,P(-.007,0,.004),P(.069,.064,.081),14);
    Back.Rod(Grey,P(.008,Sign*.054,.011),P(.008,Sign*.066,.011),.027,12);
    Back.Rod(Paint,P(.008,Sign*.066,.011),P(.008,Sign*.072,.011),.021,12);
    Back.Bar(Stripe,P(-.059,Sign*.051,.026),P(.068,Sign*.067,-.038),.014,.017);
    Back.Bar(Paint,P(.019,Sign*.059,.036),P(.093,Sign*.059,-.008),.012,.018);
    Back.Bar(Kevlar,P(.036,0,.029),P(.102,0,-.006),.104,.039);
    for (int I=0;I<4;I++)
    {
        const P Lace(.052+I*.013,0,.047-I*.009);
        Back.Rod(Leather,Lace-Y*.037,Lace+Y*.037,.007,6);
    }
    // The toe centre coincides with the ball of the foot. Its local frame
    // remains flat during push-off while the heel rises around this joint.
    Tip.Press(Rubber,P(.041,0,-.006),P(.103,.126,.029),.012,.619);
    Tip.Press(Weave,P(.036,0,.021),P(.119,.129,.062),.022,.584);
    Tip.Press(Kevlar,P(.047,0,.038),P(.098,.124,.032),.013,.733);
    Tip.Bar(Paint,P(.014,Sign*.062,.027),P(.073,Sign*.059,.011),.013,.018);
    for (double D:{-1.,1.})
        Tip.Bar(Stripe,P(.089,0,.029),P(.069,D*.051,.018),.009,.013);
    for (int I=0;I<3;I++) Tip.Block(Leather,P(.007+.032*I,0,-.019),P(.014,.091,.011));
}
static void Sleeve(FMesh& Top,FMesh& Lower,double Sign,FFinish Paint,FFinish Stripe)
{
    static constexpr FBand Upper[]={{.082,0,.042,.047},{.056,-.007,.071,.079},
        {0,0,.089,.088},{-.069,-.002,.084,.077},{-.121,.003,.078,.071},
        {-.18,.007,.077,.066},{-.216,.001,.07,.063},{-.281,-.007,.057,.056}};
    static constexpr FBand Fore[]={{.009,0,.058,.056},{-.063,-.006,.067,.061},
        {-.117,-.003,.063,.057},{-.186,.001,.052,.048},{-.242,0,.044,.044}};
    Fabric(Top,Paint,Upper,16);
    Fabric(Lower,Weave,Fore,16);
    Top.Sphere(Paint,P(0,Sign*.014,.002),P(.086,.082,.091),16);
    Top.Sphere(Shell,P(-.006,Sign*.071,.014),P(.073,.037,.064),12);
    Top.Sphere(Paint,P(-.013,Sign*.087,.031),P(.051,.024,.044),12);
    Top.Bar(Stripe,P(-.057,Sign*.091,-.007),P(.041,Sign*.096,-.037),.014,.021);
    Top.Tube(Stripe,-Z*.093,-Z*.123,.084,.081,18);
    Top.Tube(Weave,-Z*.177,-Z*.198,.083,.079,16);
    Top.Bar(Weave,P(-.068,Sign*.039,-.21),P(-.06,Sign*.031,-.26),.041,.033);
    Top.Sphere(Leather,-Z*.279,P(.071,.063,.069),16);
    Top.Sphere(Kevlar,P(-.023,Sign*.027,-.274),P(.066,.049,.061),12);
    Lower.Tube(Stripe,-Z*.071,-Z*.091,.074,.072,16);
    Lower.Tube(Paint,-Z*.101,-Z*.116,.069,.068,16);
    Lower.Tube(Kevlar,-Z*.161,-Z*.246,.058,.045,16);
    Lower.Bar(Paint,P(.019,Sign*.058,-.117),P(.011,Sign*.043,-.231),.024,.015);
    Lower.Tube(Lining,-Z*.201,-Z*.229,.057,.052,16);
    Lower.Tube(Stripe,-Z*.211,-Z*.219,.0575,.056,16);
    Lower.Press(Gun,P(-.014,Sign*.052,-.212),P(.043,.017,.038),.007);
    Lower.Press(Glass,P(-.014,Sign*.061,-.212),P(.033,.007,.026),.003);
    Lower.Press(Ice,P(-.014,Sign*.066,-.212),P(.021,.004,.005),.002);
}
static void Gauntlet(FMesh& M,double Sign,FFinish Paint,FFinish Stripe)
{
    M.Sphere(Lining,P(-.009,0,.019),P(.059,.037,.083),14);
    M.Sphere(Leather,P(.009,0,-.025),P(.049,.043,.036),12);
    M.Press(Paint,P(-.011,.031*Sign,.008),P(.093,.019,.071),.011,.659);
    M.Bar(Stripe,P(-.046,Sign*.043,.022),P(0,Sign*.043,-.008),.008,.011);
    for (int I=0;I<4;I++)
    {
        const double Digit=I==0?.912:I==3?.819:1.;
        const double Offset=.033-.024*I;
        const P Knuckle(Offset,Sign*.031,-.015+.003*I);
        const P Mid(Offset+.004,Sign*.011,-.053*Digit);
        const P Pad(Offset+.007,-Sign*.018,-.037*Digit);
        M.Sphere(Kevlar,Knuckle,P(.015,.02,.021),10);
        M.Tube(Black,Knuckle,Mid,.014,.012,8);
        M.Rod(Leather,Mid,Pad,.012,8);
        M.Sphere(Lining,Mid,P(.013,.014,.013),8);
        M.Rod(I==0?Stripe:Paint,Knuckle+P(0,Sign*.019,.004),Knuckle+P(0,Sign*.019,-.011),.006,6);
    }
    M.Sphere(Kevlar,P(.039,-Sign*.021,.026),P(.024,.026,.041),10);
    M.Rod(Leather,P(.047,-Sign*.018,.044),P(.04,-Sign*.041,-.017),.018);
}
}

void BuildSuit(FMesh (&Meshes)[Parts],const FPilotLook& Style)
{
    const FFinish Paint(Style.Suit,EMat::Matte);
    const FFinish Stripe=Paint.Color.R>158&&Paint.Color.G>158&&Paint.Color.B>158?Pattern::Kevlar:Pattern::Reflector;
    Pattern::Waist(Meshes[Hips],Paint);
    Pattern::Jacket(Meshes[Chest],Paint,Stripe);
    HelmetShell(Meshes[Helmet],FFinish(Style.Suit),Style.Visor,O,1.,true);
    for (int Side=0;Side<2;Side++)
    {
        const int Start=Side*SideCount;
        const double Sign=Side?1.:-1.;
        Pattern::Pants(Meshes[Thigh+Start],Sign,Paint,Stripe);
        Pattern::ShinPad(Meshes[Calf+Start],Sign,Paint,Stripe);
        Pattern::Boots(Meshes[Heel+Start],Meshes[Toe+Start],Sign,Paint,Stripe);
        Pattern::Sleeve(Meshes[Arm+Start],Meshes[Cuff+Start],Sign,Paint,Stripe);
        Pattern::Gauntlet(Meshes[Hand+Start],Sign,Paint,Stripe);
    }
}

void FPose::Set(int Index,P At,FQuat Q)
{
    Bone[Index]=FTransform(Q.GetNormalized(),At*100.);
}
P FPose::Bend(int Index,P Start,P Goal,P Pole,double A,double B)
{
    const P Axis=(Goal-Start).GetSafeNormal(.000001,-Z);
    const double Length=FMath::Clamp((Goal-Start).Size(),FMath::Abs(A-B)+.007,A+B-.001);
    const double Along=(Length*Length+A*A-B*B)/(2.*Length);
    const P Direction=P::VectorPlaneProject(Pole,Axis).GetSafeNormal(.00001,X);
    const P Middle=Start+Axis*Along+Direction*FMath::Sqrt(FMath::Max(.00001,A*A-Along*Along));
    const P End=Start+Axis*Length;
    Set(Index,Start,FQuat::FindBetweenNormals(-Z,(Middle-Start).GetSafeNormal()));
    Set(Index+1,Middle,FQuat::FindBetweenNormals(-Z,(End-Middle).GetSafeNormal()));
    return End;
}
void FPose::Sleeve(int Index,P Start,P Palm,P Pole,const FHandTarget& Grip,double Sign)
{
    if (Grip.Attached)
    {
        // The weapon and its muzzle own the grip transform. Bring the wrist
        // and shoulder to it, including the travel of the supporting hand.
        const P Wrist=Grip.Grip+Grip.Frame.RotateVector(P(-.031,Sign*.009,.041));
        const P Reach=Wrist-Start;
        const double Extra=FMath::Clamp(Reach.Size()-.517,0.,.081);
        Start+=Reach.GetSafeNormal()*Extra;
        const P End=Bend(Index,Start,Wrist,Pole,.282,.241);
        Set(Index+2,Grip.Grip,Grip.Frame);
        if ((Wrist-End).SizeSquared()>.001)
        {
            const P Elbow=Bone[Index+1].GetTranslation()*.01;
            const P Lower=Wrist-Elbow;
            Set(Index+1,Elbow,FQuat::FindBetweenNormals(-Z,Lower.GetSafeNormal()));
            Bone[Index+1].SetScale3D(P(1.,1.,Lower.Size()/.241));
        }
        return;
    }
    const P End=Bend(Index,Start,Palm,Pole,.282,.286);
    const FQuat CuffQ=Bone[Index+1].GetRotation();
    const FQuat Relax=FRotator(-7.,Sign*5.,-Sign*6.).Quaternion();
    Set(Index+2,End,CuffQ*Relax);
}
void FPose::Evaluate(const FSample& S)
{
    const double Breath=FMath::Sin(S.Time*(2.47+S.Exhausted*.371))*(.006+.004*S.Exhausted);
    const double Pace=Sat(S.Speed/8.15);
    const double Motion=S.Wave;
    const double Tilt=FMath::Cos(S.Phase),Sway=FMath::Sin(S.Phase);
    const double Stride=Motion*(1.-S.Leap);
    const double Drop=.287*S.Crouch+.16*S.Landing;
    const double Hover=Sat(S.Wet);
    const double CrawlRate=Ease(S.Speed*.497);
    const double Bounce=Stride*(.019+.029*Pace)*FMath::Cos(2.*S.Phase+.981);
    const double Load=FMath::Clamp(S.PitchLoad,-1.,1.);
    const double Sweep=FMath::Clamp(S.RollLoad+.453*S.TurnRate,-1.,1.);
    const double Balance=FMath::Sin(S.Time*1.381)*.011*(1.-Motion)*(1.-S.Aim);
    const double Rock=S.Seated?0.:Stride*(.012+.016*Pace)*Sway;
    const double Bob=-.085*S.Crouch-.034*S.Landing;
    P Hip(Bob,Balance+Rock,.923-(.043+.026*Pace)*Motion-Drop+Bounce+.021*S.Leap);
    Hip=FMath::Lerp(Hip,P(-.104-.342*CrawlRate,.026*Sway,
        -.499+.308*CrawlRate+.017*FMath::Sin(2.*S.Phase)),Hover);
    if (S.Seated) Hip=P(-.05,0,.804);
    const double Twist=Stride*(7.+3.*Pace)*Tilt;
    const FQuat PelvisQ=FRotator(-4.*S.Crouch,-Twist*.729,-Stride*Sway*3.1).Quaternion();
    const double SideRoll=Stride*Sway*2.7+Sweep*9.2*Motion+S.TurnRate*2.43;
    const double Lean=-3.1-Pace*14.-S.Crouch*17.-S.Landing*16.-S.Exhausted*5.8-Load*5.9+S.Recoil*4.1;
    const FQuat Spine=S.Seated?FRotator(-5.+Breath*119.,S.Glance*.13,0).Quaternion():
        FRotator(Lerp(Lean,-11.-57.*CrawlRate+Sway*4.,Hover),
            Lerp(Twist*(1.-.673*S.Aim)-S.Aim*11.+S.Glance*.121,14.*Tilt,Hover),
            Lerp(SideRoll,-21.*Sway,Hover)).Quaternion();
    const double Rate=(.78+.172*S.Speed)*FMath::Min(1.,.63*S.Speed);
    const double Stance=FMath::Clamp(.6-.064*S.Speed,.18,.52);
    const double Travel=FMath::Min(.377,.5*S.Speed*Stance/FMath::Max(.26,Rate));
    const P Floor=S.Floor.GetSafeNormal(.001,Z);
    const FQuat Slope=FQuat::FindBetweenNormals(Z,Floor);
    const P Ball(.097,0,-.054);
    struct FFootfall
    {
        P Target;
        FQuat Boot,Tip;
        double Lift=0.,Reach=0.;
    } Feet[2];
    for (int I=0;I<2;I++)
    {
        const double Side=I?1.:-1.;
        FFootfall& Foot=Feet[I];
        const double Cycle=FMath::Fmod(S.Phase/Tau+(I?0.:.5),1.);
        const double Ground=Sat(Cycle/Stance);
        const double Swing=Sat((Cycle-Stance)/(1.-Stance));
        const double Recovery=Swing-.137*Pace*FMath::Sin(Swing*Half);
        const double Reach=Foot.Reach=Cycle<Stance?1.-2.*Ground:-FMath::Cos(Recovery*Half);
        const double Raise=Foot.Lift=Stride*FMath::Sin(Half*Swing);
        const double Plant=FMath::Max(1.-Ease(Swing/.22),Ease((Swing-.747)/.253));
        const double Impact=1.-Ease(Ground/.341);
        const double PlantRoll=Ease((Ground-.57)/.43);
        const double Strike=(9.+9.*Pace)*Impact-(22.+19.*Pace)*PlantRoll;
        const double Flight=Lerp(-(22.+19.*Pace),12.+6.*Pace,Ease((Swing-.153)/.709));
        const double Pitch=Stride*(Cycle<Stance?Strike:Flight);
        const double ToePitch=Pitch<0.?Pitch*(1.-Plant):Pitch;
        const FQuat Q=FRotator(Pitch,Side*(4.7+4.*S.Crouch),0).Quaternion();
        const FQuat Tip=FRotator(ToePitch,Side*(4.7+4.*S.Crouch),0).Quaternion();
        P Track=S.Travel*(Reach*Travel);
        Track.Y+=Side*(.112+.064*S.Crouch+.017*Raise);
        if (Track.Y*Side<.056)
        {
            // During a side step the recovering foot crosses ahead of the
            // planted one, leaving space for both knees and the heel.
            const double SideSlip=Sat((.056-Track.Y*Side)/.123);
            Track.Y=.056*Side;
            Track.X+=Lerp(-.046,.153,Ease((Raise-.036)/.331))*SideSlip;
        }
        Track.Z=FMath::Clamp(-(Floor.X*Track.X+Floor.Y*Track.Y)/FMath::Max(.4,Floor.Z),-.276,.276);
        const P Pivot=Pitch<0.?P(.097,0,-.078):P(-.061,0,-.078);
        const P Roll=(Pivot-Q.RotateVector(Pivot))*Plant;
        P Ankle=Track+Slope.RotateVector(Z*.078+Roll);
        Ankle.Z+=Raise*(.098+.213*Pace);
        Foot.Boot=Slope*Q;
        Foot.Tip=Slope*Tip;
        if (S.Seated)
        {
            Ankle=P(.46,Side*.172,.365);
            Foot.Boot=Foot.Tip=FRotator(0,Side*4.,0).Quaternion();
        }
        else
        {
            if (S.Leap>.001)
            {
                const double Tuck=Sat(.53+S.Lift*.46);
                Ankle=FMath::Lerp(Ankle,P(.189*Side-.094+Tuck*.106,Side*.147,.256+.143*Tuck+Side*.126),S.Leap);
                const auto LeapQ=FRotator(-26.+Side*16.,Side*8.,0).Quaternion();
                Foot.Boot=FQuat::Slerp(Foot.Boot,LeapQ,S.Leap);
                Foot.Tip=FQuat::Slerp(Foot.Tip,LeapQ,S.Leap);
            }
            if (Hover>.001)
            {
                const double Flutter=Side*FMath::Sin(S.Phase*2.);
                const P Scull(-.141+.119*Flutter,Side*(.227+.117*Flutter),-.717+Flutter*.049);
                const P FlutterKick(-.764-.043*Motion,Side*.131,Flutter*(.097+.038*Pace)-.061);
                Ankle=FMath::Lerp(Ankle,Hip+FMath::Lerp(Scull,FlutterKick,CrawlRate),Hover);
                const FQuat SwimQ=FRotator(-61.+Flutter*11.,Side*7.,-Side*4.).Quaternion();
                Foot.Boot=FQuat::Slerp(Foot.Boot,SwimQ,Hover);
                Foot.Tip=FQuat::Slerp(Foot.Tip,SwimQ,Hover);
            }
        }
        Foot.Target=Ankle;
        if (S.Grounded&&!S.Seated&&Hover<.01)
        {
            const P Root=Hip+PelvisQ.RotateVector(Y*(Side*.098));
            const double Span=(Root-Ankle).SizeSquared2D();
            const double Available=FMath::Sqrt(FMath::Max(.071,.856*.856-Span));
            Hip.Z-=FMath::Max(0.,Root.Z-Ankle.Z-Available);
        }
    }
    Set(Hips,Hip,S.Seated?FQuat::Identity:PelvisQ);
    Set(Chest,Hip,Spine);
    const P Neck=Hip+Spine.RotateVector(P(.026,0,.731+Breath));
    const FQuat HeadQ=S.Seated?FRotator(-4.+3.*FMath::Sin(S.Time*.6),S.Glance,0).Quaternion():
        FRotator(Lerp(S.Pitch*(.357+.329*S.Aim)+S.Recoil*3.7-2.4*S.Crouch,8.,Hover),
            S.Glance+Stride*Tilt*2.41+Balance*137.,SideRoll*.376-Hover*9.*Sway).Quaternion();
    Set(Helmet,Neck,HeadQ);
    for (int I=0;I<2;I++)
    {
        const int Start=I*SideCount;
        const double Side=I?1.:-1.;
        const FFootfall& Foot=Feet[I];
        const P Root=Hip+(S.Seated?Y*(Side*.098):PelvisQ.RotateVector(Y*(Side*.098)));
        const P BendDir=S.Seated?P(1,Side*.19,1):
            FMath::Lerp(P(1,Side*(.081+.162*S.Crouch),0),-Z,Hover*CrawlRate);
        const P Ankle=Bend(Thigh+Start,Root,Foot.Target,BendDir,.436,.424);
        Set(Heel+Start,Ankle,Foot.Boot);
        Set(Toe+Start,Ankle+Foot.Boot.RotateVector(Ball),Foot.Tip);
        const P Shoulder=Hip+Spine.RotateVector(P(0,Side*.202,.452+Breath));
        const double Counter=FMath::Clamp(.351*(Foot.Reach-Feet[1-I].Reach)+
            .379*Side*FMath::Cos(S.Phase-.413),-1.,1.);
        P Palm=Shoulder+P(.061+.103*Pace-(.217+.12*Pace)*Motion*Counter,
            Side*(.049+.011*Foot.Lift+.137*S.Leap+.027*S.Crouch),
            -.512+.274*Pace-.117*Motion*Counter+.18*S.Leap);
        const double Stroke=S.Phase+(I?0.:Half);
        const P Crawl(.486*FMath::Cos(Stroke),Side*(.127+.167*FMath::Abs(FMath::Sin(Stroke))),.349*FMath::Sin(Stroke));
        const P Tread(.231+.204*FMath::Cos(Stroke),Side*.24,-.179+.133*FMath::Sin(Stroke));
        Palm=FMath::Lerp(Palm,Shoulder+FMath::Lerp(Tread,Crawl,CrawlRate),Hover);
        if (S.Seated) Palm=P(.316,Side*.176,.93);
        const P Elbow=S.Seated?P(-1,Side*.56,-1.):S.Palms[I].Attached?P(-.41,Side*.43,-1.):
            FMath::Lerp(P(-1,Side*.332,-.431),P(-.314,Side,.214),Hover);
        Sleeve(Arm+Start,Shoulder,Palm,Elbow,S.Palms[I],Side);
    }
}
}
