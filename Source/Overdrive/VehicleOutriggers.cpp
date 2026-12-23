#include "VehicleDesign.h"

namespace OD::Coachwork {
namespace Outrigger {
static void Spring(FMesh& M,P Foot,P Head,FFinish Coat,double Size)
{
    const P Axis=(Head-Foot).GetSafeNormal();
    const P T=(Axis^X).GetSafeNormal(),U=(Axis^T).GetSafeNormal();
    M.Rod(Alloy,Foot,Head,.39*Size,10);
    M.Rod(Gun,FMath::Lerp(Foot,Head,.46),Head,.71*Size,10);
    auto Coil=[&](double A){
        const double Angle=Tau*6.*A;
        return FMath::Lerp(Foot,Head,.283+.587*A)+Size*(T*FMath::Sin(Angle)+U*FMath::Cos(Angle));};
    M.Surface(Coat,48,5,[&](double A,double B){
        const P N=((Coil(A)-Foot)^Axis).GetSafeNormal();
        const P V=Axis^N;
        return Coil(A)+Size*.207*(Axis*FMath::Sin(Tau*B)+V*FMath::Cos(Tau*B));
    },[&](double A,double B){
        return Axis*FMath::Sin(Tau*B)+(Axis^(((Coil(A)-Foot)^Axis).GetSafeNormal()))*FMath::Cos(Tau*B);
    },true);
}
static void Arch(FMesh& M,P Hub,double Radius,double Span,double Left,double Right,FFinish Shade,FFinish Edge)
{
    auto Profile=[&](double T,double V){
        const double Side=V*2.-1.;
        return Hub+P(FMath::Cos(T),0,FMath::Sin(T))*(Radius-.027*FMath::Pow(Side,4.))+Y*Span*Side;};
    M.Surface(Shade,24,8,[&](double U,double V){return Profile(Lerp(Left,Right,U),V);},
        [&](double U,double){double T=Lerp(Left,Right,U);return P(FMath::Cos(T),0,FMath::Sin(T));});
    for (double S:{-1.,1.})
    {
        M.Surface(Edge,24,1,[&](double U,double V){
            const double T=Lerp(Left,Right,U);
            return Profile(T,(S+1.)*.5)-P(FMath::Cos(T),0,FMath::Sin(T))*V*.041;
        },[&](double,double){return Y*S;});
    }
}
static void Recurve(FDesign& D)
{
    FMesh& M=D.Add();
    const auto Paint=D.Paint,Accent=D.Accent;
    const P Hip(-.219,0,.347),Head(-.281,0,1.039),Grip(.108,.157,.698),Foot(.633,.131,.323);
    M.Loft(Carbon,{{-.917,.329,.233,.079},{-.547,.294,.411,.164},{.121,.273,.446,.147},
        {.948,.273,.373,.149},{1.449,.267,.421,.101},{1.701,.276,.251,.069}},.459);
    M.Loft(Paint,{{.181,.523,.381,.103},{.522,.479,.394,.224},{1.041,.431,.344,.229},
        {1.322,.397,.382,.181},{1.579,.359,.449,.121},{1.686,.347,.322,.097},
        {1.703,.346,.249,.061}},.669);
    M.Loft(Paint,{{-1.273,.765,.138,.06},{-1.153,.736,.202,.086},{-.849,.683,.278,.157},
        {-.648,.68,.349,.228},{-.469,.643,.359,.219}},.527);
    M.Loft(Carbon,{{-1.003,.849,.124,.03},{-.722,.906,.209,.177},{-.481,.949,.241,.217}},.71);
    M.Loft(Paint,{{-.977,.896,.094,.036},{-.77,.937,.189,.143},{-.497,.98,.21,.207}},.782);
    M.Loft(Carbon,{{1.371,.184,.551,.019},{1.655,.147,.568,.022},{1.738,.172,.33,.018}},.456);
    M.Press(Shadow,P(1.692,0,.325),P(.061,.467,.123),.019,.75);
    for (int I=-4;I<=4;++I) M.Block(Gun,P(1.723,I*.046,.325),P(.009,.014,.117));
    M.Press(Leather,Hip-Z*.088,P(.471,.403,.113),.033);
    M.Bar(Black,Hip-X*.127,P(-.477,0,.989),.421,.129);
    M.Ring(Rubber,Grip*P(1,0,1),X,Grip.Y,.023,24);
    M.Rod(Grey,P(.103,0,.698),P(.361,0,.579),.032);
    FMesh& Window=D.Add(Outside);
    Window.Loft(Glass,{{.227,.739,.398,.133},{.32,.698,.4,.122},{.522,.67,.308,.074}},.61);
    const P Rear=D.Hub(2);
    FMesh& RearHugger=D.Add(RearGuard,Rear);
    RearHugger.Press(Black,P(-.375,0,-.099),P(.021,.213,.095),.008);
    RearHugger.Bar(Carbon,P(-.375,0,-.081),P(-.381,0,.073),.034,.041);
    RearHugger.Press(Scarlet,P(-.392,0,-.081),P(.019,.173,.024),.009);
    Arch(RearHugger,O,.401,.179,.408,3.119,Carbon,Paint);
    RearHugger.Rod(Black,-Y*.179,Y*.179,.051);
    RearHugger.Rod(Amber,-Y*.144,-Y*.159,.163,22);
    RearHugger.Rod(Gun,-Y*.157,-Y*.173,.105,20);
    FMesh& RearFrame=D.Add(LinkRL,P(-.549,0,.367));
    FMesh& RearSpring=D.Add(LinkRL,P(-.549,0,.647));
    for (double S:{-1.,1.})
    {
        const P F=D.Hub(S<0.?0:1);
        const P Post=F-Y*.117*S;
        for (double X0:{-.347,.178})
            for (double Z0:{-.077,.074})
                M.Rod(Gun,Post+Z*Z0,P(Post.X+X0,.285*S,Post.Z+Z0),.021);
        Spring(M,Post+P(-.092,0,-.063),P(.938,.293*S,.578),Amber,.041);
        M.Rod(Alloy,Post-Z*.126,Post+Z*.139,.023);
        FMesh& Cover=D.Add(S<0.?SkiL:SkiR,F);
        Cover.Rod(Carbon,-Y*.117*S,P(0,0,.409),.017);
        Arch(Cover,O,.427,.138,.853,2.783,Paint,Carbon);
        M.Bar(Paint,P(-.849,.236*S,.616),P(.533,.382*S,.619),.071,.113);
        M.Bar(Paint,P(-.718,.305*S,.308),P(.581,.406*S,.559),.067,.078);
        M.Bar(Gun,P(-.651,.341*S,.584),P(.417,.427*S,.239),.043,.059);
        M.Bar(Carbon,P(-.27,.38*S,.309),P(.031,.394*S,.603),.047,.057);
        const P End(-.501,.218*S,1.17);
        M.Rod(Gun,P(-.483,.226*S,.694),End,.039);
        M.Rod(Alloy,End,P(-.476,0,1.219),.041);
        M.Bar(Gun,P(-.89,.178*S,.754),End,.042,.047);
        const P Swing=Rear+Y*.154*S,Motor(-.549,.228*S,.367);
        RearFrame.Bar(Alloy,Swing,Motor,.043,.102);
        RearFrame.Bar(Gun,Swing,Motor+Z*.148,.048,.047);
        Spring(RearSpring,Swing+X*.223,Motor+Z*.28,Paint,.038);
        for (double Z0:{-.153,.153}) if (S<0.)
            RearFrame.Rod(Gun,Swing+Z*Z0,Motor+Z*(.659*Z0),.012);
        const P Exit(-1.263,S*.319,.591);
        M.Rod(Grey,Motor,Exit,.062,12);
        M.Tube(Gun,FMath::Lerp(Motor,Exit,.319),Exit,.094,.078,16);
        M.Rod(Alloy,Exit,Exit-X*.026,.082,16);
        M.Rod(Shadow,Exit-X*.021,Exit-X*.029,.067,16);
        M.Bar(Carbon,P(.109,.36*S,.616),P(.277,.587*S,.764),.026,.024);
        M.Sphere(Paint,P(.264,.584*S,.761),P(.074,.124,.058),12);
        M.Sphere(Glass,P(.215,.586*S,.769),P(.034,.114,.051),12);
        M.Loft(Carbon,{{1.147,.391,.069,.042,.374*S},{1.465,.384,.16,.098,.47*S},
            {1.664,.349,.094,.066,.43*S}},.572);
        M.Press(Shadow,P(1.652,.442*S,.363),P(.081,.242,.121),.017,.641);
        M.Bar(Ice,P(1.699,.349*S,.379),P(1.691,.523*S,.397),.027,.026);
        M.Rod(Grey,P(1.684,.489*S,.349),P(1.703,.489*S,.349),.036,12);
        M.Rod(Ice,P(1.702,.489*S,.349),P(1.709,.489*S,.349),.027,12);
        M.Bar(Ice,P(1.695,.529*S,.394),P(1.682,.555*S,.324),.026,.021);
        M.Bar(Orange,P(1.549,.598*S,.284),P(1.586,.582*S,.313),.024,.023);
        M.Bar(Scarlet,P(-1.289,.047*S,.759),P(-1.253,.166*S,.801),.033,.031);
        D.Add(BrakeLamp).Bar(RedHot,P(-1.306,.048*S,.742),P(-1.264,.177*S,.787),.033,.025);
        for (int K=0;K<3;K++)
            M.Bar(Shadow,P(.707+K*.091,S*.303,.623-K*.007),P(.732+K*.091,S*.114,.697-K*.007),.041,.019);
        for (int K=0;K<4;K++)
            M.Bar(Gun,P(-.956+K*.087,S*.076,.957+K*.047),P(-.961+K*.087,S*.136,.924+K*.046),.031,.017);
        if (D.Livery)
        {
            M.Bar(Accent,P(.506,.083*S,.704),P(1.043,.083*S,.662),.089,.012);
            M.Bar(Accent,P(1.041,.083*S,.662),P(1.622,.073*S,.475),.079,.018);
        }
        if (D.Kit)
            M.Foil(Accent,P(1.242,S*.361,.189),P(1.628,S*.337,.163),
                P(1.576,S*.741,.209),P(1.398,S*.716,.247),.017);
    }
    if (D.Kit>=2) for (double S:{-1.,1.})
    {
        M.Bar(Gun,P(-1.009,S*.112,.787),P(-1.373,S*.241,.958),.039,.04);
        M.Foil(Accent,P(-1.524,0,.987),P(-1.278,0,.939),
            P(-1.311,S*.618,.969),P(-1.566,S*.612,1.015),.033);
        M.Press(Carbon,P(-1.432,S*.607,1.009),P(.287,.021,.117),.019);
    }
    Rider(D.Add(Occupant),Paint,Hip,Head,Grip,Foot,.952);
    D.Eye=Head+P(.133,0,.038);
    D.SmallConsole(Grip);
}

static void Sidecar(FDesign& D)
{
    FMesh& M=D.Add();
    FMesh& Stops=D.Add(BrakeLamp);
    FMesh& Visor=D.Add(Outside);
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:Carbon;
    const P F=D.Hub(0),R=D.Hub(2),W=D.Hub(1);
    const double Offset=F.Y;
    const P Hip(-.348,Offset,.604),Head(.158,Offset,1.064);
    const P Grip(.414,.249,.731),Boot(-.338,.232,.269);
    M.Loft(Carbon,{{-1.06,.264,.109,.051,.167},{-.849,.21,.459,.07,.139},
        {-.55,.183,.639,.087,.071},{-.07,.183,.71,.083,.061},{.807,.182,.687,.08,.046},
        {1.027,.183,.436,.051,.017}},.321,20);
    M.Loft(Paint,{{-1.02,.738,.09,.041,Offset},{-.799,.714,.188,.092,Offset},
        {-.507,.633,.211,.117,Offset},{-.297,.542,.17,.091,Offset},
        {-.024,.537,.193,.193,Offset},{.338,.517,.239,.348,Offset},
        {.676,.544,.253,.339,Offset},{.954,.589,.247,.181,Offset},
        {1.069,.562,.206,.071,Offset}},.687,20);
    M.Sphere(Leather,Hip-Z*.079,P(.244,.183,.063),16);
    Arch(D.Add(RearGuard,R),O,.359,.128,.737,2.779,Ink,Paint);
    Arch(D.Add(SkiL,F),O,.368,.117,-.114,2.944,Carbon,Paint);
    M.Press(Carbon,P(-.068,Offset,.349),P(.778,.406,.399),.089,.562);
    M.Loft(Paint,{{-.513,.319,.24,.068,Offset},{-.179,.324,.27,.169,Offset},
        {.128,.339,.284,.188,Offset},{.371,.407,.241,.208,Offset}},.422,20);
    M.Loft(Paint,{{-.579,.345,.079,.061,.617},{-.202,.443,.138,.23,.689},
        {.035,.508,.159,.219,.686},{.315,.483,.17,.174,.659},
        {.541,.359,.196,.123,.599},{.889,.29,.217,.091,.499},
        {1.047,.263,.16,.039,.428}},.623);
    M.Loft(Paint,{{.247,.394,.213,.094,.226},{.461,.39,.298,.141,.248},
        {.774,.357,.311,.148,.217},{1.035,.282,.289,.066,.186},
        {1.089,.268,.203,.037,.131}},.573,20);
    M.Loft(Carbon,{{.278,.512,.183,.024,.284},{.486,.531,.216,.043,.311},
        {.762,.484,.198,.052,.314},{1.013,.341,.131,.023,.336}},.661,18);
    M.Loft(Ink,{{-.895,.286,.063,.089,.562},{-.687,.273,.056,.106,.579},
        {-.205,.286,.069,.103,.597}},.385);
    M.Loft(Paint,{{-.877,.272,.07,.033,.026},{-.736,.312,.1,.056,.039},
        {.319,.363,.061,.107,.059}},.459);
    M.Press(Leather,P(-.441,.284,.34),P(.711,.436,.132),.041);
    Visor.Loft(Glass,{{.227,.854,.134,.057,Offset},{.396,.856,.192,.111,Offset},
        {.625,.832,.199,.106,Offset},{.923,.693,.166,.054,Offset}},.647,20);
    FMesh& Hinge=D.Add(LinkFR,P(-.407,.627,.317));
    Hinge.Rod(Gun,P(-.407,.627,.317),W,.041,12);
    Hinge.Rod(Grey,W,W+Y*.107,.041,12);
    D.Add(LinkFR,P(.319,.624,.337)).Rod(Gun,W,P(.319,.624,.337),.052,12);
    FMesh& Fork=D.Add(LinkFL,P(.414,Offset,.731));
    FMesh& Swingarm=D.Add(LinkRL,P(-.149,Offset,.313));
    FMesh& Damper=D.Add(LinkRL,P(-.369,Offset,.511));
    M.Rod(Grey,P(.394,.306,.348),P(.412,Offset,.721),.067);
    for (double S:{-1.,1.})
    {
        const P Front=F+Y*.112*S,Rear=R+Y*.131*S;
        const P Bar(Grip.X,Offset+S*Grip.Y,Grip.Z);
        Fork.Rod(Carbon,Front,Bar,.027,10);
        Fork.Rod(Alloy,FMath::Lerp(Front,Bar,.366),Bar,.034);
        M.Rod(Gun,Bar,P(.484,Offset,.743),.021);
        M.Rod(Rubber,Bar,Bar-Y*.086*S,.025);
        Swingarm.Rod(Gun,Rear,P(-.149,Rear.Y,.313),.056);
        Damper.Rod(Alloy,Rear,P(-.369,Rear.Y,.511),.026);
        Swingarm.Rod(Alloy,Rear-Y*.019*S,Rear+Y*.028*S,.043,10);
        M.Rod(Grey,P(-.352,Offset,.263),P(-.352,Offset+.286*S,.263),.029,8);
        const P Exhaust(-1.001,Offset+.184*S,.496);
        M.Rod(Grey,Exhaust,P(-.226,Offset+.241*S,.263),.036,12);
        M.Tube(Gun,P(-.538,Offset+.213*S,.352),Exhaust,.064,.057,12);
        M.Rod(Bright,Exhaust,Exhaust-X*.023,.059,12);
        M.Rod(Shadow,Exhaust-X*.017,Exhaust-X*.028,.047,12);
        M.Bar(Scarlet,P(-1.026,Offset+.014*S,.742),P(-1.002,Offset+.118*S,.728),.021,.043);
        Stops.Bar(RedHot,P(-1.033,Offset+.008*S,.733),P(-1.009,Offset+.119*S,.718),.023,.037);
        M.Bar(Orange,P(-.884,.561+.047*S,.305),P(-.897,.554+.047*S,.229),.031,.033);
        const P Lamp(1.079,Offset+.113*S,.572);
        M.Rod(Carbon,Lamp-X*.026,Lamp+X*.006,.057,16);
        M.Rod(Grey,Lamp,Lamp+X*.009,.043,14);
        M.Rod(Ice,Lamp+X*.004,Lamp+X*.014,.036,14);
        M.Bar(Carbon,P(1.063,Offset+.046*S,.619),P(.966,Offset+.192*S,.706),.049,.033);
        M.Bar(White,P(1.069,Offset+.044*S,.623),P(.974,Offset+.193*S,.715),.031,.014);
        M.Bar(Ink,P(.589,Offset+.255*S,.721),P(.859,Offset+.252*S,.65),.027,.041);
        M.Bar(White,P(.629,Offset+.256*S,.659),P(.976,Offset+.234*S,.58),.029,.04);
        for (int K=0;K<4;K++)
            M.Bar(Black,P(-.097+K*.076,Offset+.285*S,.302),P(-.132+K*.076,Offset+.269*S,.418),.024,.029);
    }
    M.Rod(Scarlet,P(-.864,.026,.266),P(-.892,.026,.266),.059,12);
    M.Rod(Ice,P(1.019,.434,.257),P(1.067,.434,.264),.038,12);
    M.Ring(Alloy,P(1.07,.434,.264),X,.044,.007,18);
    for (int I=0;I<6;I++)
        M.Bar(Carbon,P(1.081,.019+.05*I,.261),P(1.09,.019+.05*I,.31),.022,.018);
    M.Bar(Carbon,P(-.257,.782,.567),P(-.03,.814,.673),.101,.041);
    M.Bar(Carbon,P(-.03,.814,.673),P(.277,.783,.578),.093,.036);
    for (int I=0;I<4;I++)
        M.Bar(White,P(.163+I*.043,.836-I*.013,.481),P(.111+I*.043,.835-I*.011,.568),.021,.026);
    M.Press(Carbon,P(-.834,.319,.252),P(.183,.291,.074),.021);
    M.Press(Scarlet,P(-.924,.319,.271),P(.027,.269,.026),.008);
    Stops.Press(RedHot,P(-.94,.317,.271),P(.019,.256,.031),.008);
    M.Rod(Gun,P(.151,.076,.503),P(.151,.532,.503),.022);
    if (D.Livery)
    {
        M.Bar(D.Accent,P(.348,.261,.591),P(.697,.248,.563),.101,.009);
        M.Bar(D.Accent,P(.697,.248,.563),P(1.019,.191,.376),.089,.014);
    }
    if (D.Kit)
    {
        M.Foil(Ink,P(.591,-.549,.257),P(1.018,-.499,.191),
            P(.951,-.832,.261),P(.727,-.833,.277),.019);
        M.Press(Carbon,P(.821,-.822,.301),P(.236,.026,.117),.021);
    }
    // The passenger braces both hands against the same grab bar as the
    // moving body leans into either bend. Elbows live in the torso frame.
    const P Seat=PassengerHip(),Helmet(.369,0,.443);
    FMesh& Person=D.Add(SidecarCrew,Seat);
    FMesh& Legs=D.Add(Occupant);
    Rider(Person,Ink,O,Helmet,O,O,.817,false,false);
    for (double S:{-1.,1.})
    {
        const P Elbow=PassengerElbow(S);
        const P Palm=PassengerBar(S);
        const P Shoulder(.271,.129*S,.288);
        Person.Tube(Ink,Shoulder,Elbow,.069,.047);
        Person.Sphere(Paint,Elbow,P(.053),10);
        FMesh& Arm=D.Add(S<0.?SidecarArmL:SidecarArmR);
        Arm.Tube(Carbon,O,X*.303,.052,.031,10);
        Arm.Rod(White,X*.142,X*.187,.047,8);
        Legs.Sphere(Rubber,Seat+Palm,P(.052,.039,.047),10);
        M.Rod(Alloy,Seat+Palm,P(.326,Seat.Y+.213*S,.391),.017);
        const P Knee=Seat+P(.166,.101*S,-.117);
        const P Shoe=Seat+P(-.27,.069*S,-.096);
        Legs.Tube(Leather,Seat+Y*.09*S,Knee,.072,.061);
        Legs.Tube(Charcoal,Knee,Shoe,.056,.042);
        Legs.Sphere(Black,Shoe,P(.127,.058,.05),10);
    }
    Rider(D.Add(Occupant),Paint,Hip,Head,Grip,Boot,.891);
    D.Eye=Head+P(.116,0,.043);
    D.SmallConsole(Grip);
}

void Track(FDesign& D)
{
    // A complete tread path uses identical pitches on the two straight runs
    // and both pulleys. All four sections share one physical drive phase.
    const double HalfRun=4.5*SledPitch;
    const bool Narrow=D.Is(TEXT("snowbike"));
    const int First=D.Parts.Num();
    const P Base(Narrow?-D.W:-.891,0,SledRadius+.027);
    const auto Face=D.Rims==2?Gold:D.Rims==3?Carbon:D.Paint;
    FMesh& Rail=D.Add(SledFrame);
    for (double S:{-1.,1.})
    {
        const P Hub=Base+S*X*HalfRun;
        FMesh& DrumMesh=D.Add(S<0.?SledRear:SledFront,Hub);
        DrumMesh.Rod(Rubber,-Y*.182,Y*.182,SledRadius-.012,24);
        for (double Sign:{-1.,1.})
        {
            const P Rim=Y*Sign*.183;
            DrumMesh.Rod(Gun,Rim-Y*.012*Sign,Rim+Y*.01*Sign,.142,22);
            DrumMesh.Ring(Grey,Rim+Y*.009*Sign,Y,.121,.011,20,6);
            DrumMesh.Rod(Black,Rim,Rim+Y*Sign*.014,.109,20);
            DrumMesh.Rod(Face,Rim,Rim+Y*Sign*.026,.043,12);
            for (int I=0;I<7;I++)
            {
                const double T=I*Tau/7.;
                const P Outer=Rim+P(.122*FMath::Cos(T),.017*Sign,.122*FMath::Sin(T));
                DrumMesh.Bar(Grey,Rim+Y*Sign*.014,Outer,.019,.027);
            }
        }
        for (int I=0;I<12;I++)
        {
            const double T=I*Tau/12.;
            const P Lug=P(FMath::Sin(T),0,FMath::Cos(T))*SledRadius;
            DrumMesh.Block(Charcoal,Lug,P(.048,.411,.053),FRotator(-I*30.,0,0));
        }
        FMesh& Run=D.Add(S<0.?SledBottom:SledTop,Base+Z*S*SledRadius);
        Rail.Block(Rubber,Base+Z*(S*(SledRadius-.022)),P(HalfRun*2.+.003,.372,.028));
        for (int I=-4;I<=4;I++)
            Run.Block(Charcoal,X*(SledPitch*I),P(.051,.411,.053));
        const P RailHub=Base+P(0,S*.197,-.061);
        Rail.Press(Grey,RailHub,P(.772,.037,.062),.023);
        for (int I=-1;I<=1;I++)
        {
            const P Roll=RailHub+P(I*.187,0,.003);
            Rail.Rod(Rubber,Roll-Y*.079*S,Roll,.081,14);
            Rail.Rod(Alloy,Roll-Y*.016*S,Roll+Y*.019*S,.047,10);
            Rail.Rod(Gun,Roll,Roll+Y*.023*S,.03,10);
        }
        Rail.Bar(Gun,RailHub-X*.284,Base+P(.233,S*.179,.214),.061,.049);
        Rail.Bar(Carbon,RailHub+X*.184,Base+P(-.212,S*.179,.231),.044,.067);
        Spring(Rail,RailHub-X*.201,Base+P(.221,S*.219,.216),Face,.031);
    }
    if (Narrow)
        for (int I=First;I<D.Parts.Num();I++)
            for (auto& Pair:D.Parts[I]->Mesh.Sections)
            {
                auto& Section=Pair.Value;
                Section.SectionLocalBox=FBox(ForceInit);
                for (auto& Point:Section.ProcVertexBuffer)
                {
                    Point.Position.Y*=.667;
                    Point.Normal.Y/=.667;
                    Point.Normal.Normalize();
                    Point.Tangent.TangentX.Y*=.667;
                    Point.Tangent.TangentX.Normalize();
                    Section.SectionLocalBox+=Point.Position;
                }
            }
}
static void Bracken(FDesign& D)
{
    const auto Paint=D.Paint,Ink=D.Livery?D.Accent:Carbon;
    FMesh& M=D.Add();
    const P Seat(-.383,0,.711),Head(-.148,0,1.328),Grip(.299,.343,1.103);
    Track(D);
    M.Loft(Gun,{{-1.498,.417,.246,.021},{-1.119,.453,.262,.059},{-.637,.471,.284,.071},
        {-.231,.471,.293,.108},{.011,.389,.317,.161},{.475,.373,.349,.161},
        {.807,.526,.361,.167},{1.017,.613,.191,.092}},.417);
    M.Loft(Paint,{{-1.44,.464,.243,.021},{-.893,.507,.249,.049},{-.611,.534,.171,.066},
        {-.17,.526,.216,.099},{.062,.623,.293,.249},{.341,.636,.387,.296},
        {.613,.633,.412,.27},{.946,.638,.294,.173},{1.081,.649,.097,.043}},.479);
    M.Loft(Leather,{{-1.143,.598,.133,.043},{-.867,.609,.203,.087},{-.51,.597,.177,.103},
        {-.174,.621,.157,.113},{.026,.654,.143,.056}},.497);
    M.Loft(Carbon,{{.171,.846,.224,.083},{.357,.864,.357,.174},
        {.601,.851,.309,.141},{.889,.786,.237,.041}},.557);
    D.Add(Outside).Loft(Glass,{{.284,1.091,.27,.096},{.416,1.011,.306,.114},
        {.607,.961,.304,.069},{.736,.893,.263,.031}},.781,16);
    M.Press(Black,P(-1.374,0,.379),P(.091,.539,.211),.027);
    M.Press(Scarlet,P(-1.424,0,.439),P(.029,.389,.063),.013);
    D.Add(BrakeLamp).Press(RedHot,P(-1.442,0,.427),P(.021,.356,.037),.009);
    M.Rod(Grey,P(.184,0,.703),P(.307,0,1.107),.031);
    for (double S:{-1.,1.})
    {
        const P Palm=Grip*P(1,S,1);
        M.Rod(Grey,P(.266,0,1.081),Palm,.021);
        M.Rod(Rubber,Palm-Y*.1*S,Palm+Y*.071*S,.027);
        M.Press(Paint,Palm+P(.061,0,.01),P(.053,.198,.093),.023,.747);
        M.Bar(Carbon,P(-1.389,.223*S,.504),P(-.749,.223*S,.567),.041,.042);
        M.Bar(Alloy,P(-1.399,.221*S,.467),P(-1.411,.219*S,.594),.023,.027);
        M.Press(Charcoal,P(-.373,.294*S,.406),P(1.157,.217,.063),.023);
        for (int I=0;I<7;I++)
            M.Bar(Grey,P(-.837+I*.139,.241*S,.437),P(-.819+I*.139,.388*S,.437),.042,.016);
        for (int I=0;I<4;I++)
            M.Bar(Shadow,P(.263+I*.084,.403*S,.583),P(.337+I*.084,.398*S,.749),.047,.038);
        M.Bar(Ink,P(.19,.371*S,.476),P(.717,.417*S,.577),.049,.033);
        M.Bar(Carbon,P(1.063,.032*S,.713),P(.886,.305*S,.805),.087,.107);
        M.Bar(Ice,P(1.094,.046*S,.719),P(.923,.316*S,.814),.041,.041);
        M.Bar(Ice,P(.915,.319*S,.812),P(.86,.343*S,.753),.029,.033);
        for (int I=0;I<3;I++)
            M.Bar(Grey,P(1.041,.022*S,.578-I*.04),P(.938,.233*S,.584-I*.028),.027,.016);
        M.Bar(Carbon,P(.769,.261*S,.468),P(1.077,.119*S,.604),.051,.061);
        if (D.Livery)
        {
            M.Bar(Ink,P(-1.417,.256*S,.469),P(-.923,.259*S,.517),.021,.067);
            M.Bar(Ink,P(.626,.41*S,.593),P(.827,.341*S,.758),.047,.061);
        }
        const P Base(D.W,.587*S,D.R);
        const double ArmSpan=TruckLink(D.B).Y;
        const P Pivot=Base-Y*S*ArmSpan;
        FMesh& Support=D.Add(S<0.?ArmFL:ArmFR,Pivot);
        for (double Fore:{-.448,-.113})
            Support.Rod(Alloy,P(Fore,0,.04),P(0,S*ArmSpan,.04),.028,10);
        Support.Bar(Grey,P(-.362,0,.091),Y*S*ArmSpan+Z*.084,.029,.039);
        M.Rod(Gun,Pivot-X*.116,P(.736,.317*S,.557),.051);
        M.Rod(Grey,Pivot-X*.466,P(.473,.326*S,.467),.057);
        Spring(M,Base,P(.626,.297*S,.689),Gold,.037);
        FMesh& Runner=D.Add(S<0.?SkiL:SkiR,Base);
        Runner.Rod(Grey,P(-.037,0,.131),P(.013,0,-.176),.037,10);
        Runner.Rod(Gun,P(.152,0,-.183),P(.037,0,-.117),.022);
        Runner.Rod(Gun,P(-.189,0,-.183),P(.037,0,-.117),.024);
        auto Ski=[&](double U,double V){
            const double Side=V*2.-1.,Curl=FMath::Pow(Ease((U-.592)/.508),1.792);
            return P(-.548+1.103*U,.094*Side*(1.-.473*Curl),
                -.228+.219*Curl+.019*Side*Side+.063*Ease((.173-U)/.173));};
        Runner.Surface(Paint,22,6,Ski,[](double,double){return Z;});
        Runner.Surface(Carbon,22,6,[&](double U,double V){return Ski(U,V)-Z*.011;},
            [](double,double){return -Z;});
        for (double Side:{0.,1.})
            Runner.Surface(Gun,22,1,[&](double U,double V){return Ski(U,Side)-Z*.013*V;},
                [&](double,double){return Y*(2.*Side-1.);});
        Runner.Bar(Ink,P(.136,0,-.22),P(.456,0,.033),.04,.044);
        Runner.Rod(Ink,P(.456,0,.033),P(.544,0,-.014),.021,10);
    }
    M.Rod(Carbon,P(1.083,-.153,.607),P(1.083,.153,.607),.03);
    M.Rod(Alloy,P(-1.411,-.229,.594),P(-1.411,.229,.594),.023);
    if (D.Kit)
    {
        M.Press(Carbon,P(-1.14,0,.673),P(.38,.47,.196),.051,.533);
        M.Press(Paint,P(-1.14,0,.774),P(.389,.477,.051),.041);
        for (double S:{-1.,1.})
            M.Press(Gun,P(-1.14,S*.144,.778),P(.399,.044,.068),.013);
    }
    Rider(D.Add(Occupant),Ink,Seat,Head,Grip,P(-.291,.327,.501),.946);
    D.Eye=Head+P(.117,0,.036);
    D.SmallConsole(Grip);
}
}
void FDesign::Outriggers()
{
    if (Is(TEXT("trike"))) Outrigger::Recurve(*this);
    else if (Is(TEXT("sidecar"))) Outrigger::Sidecar(*this);
    else Outrigger::Bracken(*this);
}
}
