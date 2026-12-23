#include "VehicleDesign.h"
#include "VehicleMirrors.h"

namespace OD::Coachwork {
namespace Vale {
const FFinish Cream(242,222,168),Soot(23,29,34,EMat::Matte),Steel(107,121,124,EMat::Metal);
const FFinish Straw(231,176,62),Reflective(254,213,33,EMat::Lamp);

static void Ram(FDesign& D,EChannel Channel,double Size,FFinish Color)
{
    // The finished linkage is transformed into the line between the two moving pins.
    FMesh& M=D.Add(Channel);
    M.Tube(Color,O,X*.537,Size,Size*.993,10);
    M.Rod(Gun,X*.477,X*.548,Size*1.073,10);
    M.Rod(Bright,X*.537,X*.966,Size*.611,10);
    for (double U:{.022,.966})
        M.Rod(Grey,X*U-Y*Size,X*U+Y*Size,Size*1.119,8);
}

static void Hazard(FMesh& M,P Center,double Width,double Height,double Facing)
{
    M.Block(Charcoal,Center,P(.062,Width,Height));
    for (int Index=0;Index<6;Index++)
    {
        const double Dy=Width*.15;
        const P Corner=Center+P(Facing*.033,Dy*(Index-3)-Dy*.163,-.433*Height);
        M.Quad(Index%2?Cream:Red,Corner,Corner+Y*Dy,Corner+P(0,Dy*1.429,Height*.866),
            Corner+P(0,Dy*.429,Height*.866),X*Facing);
    }
}

static void PickupLamps(FDesign& D,FMesh& M,double Tail,double Track,double Z0,double Width)
{
    FMesh& Stop=D.Add(BrakeLamp);
    FMesh& Backup=D.Add(ReverseLamp);
    for (double Side:{-1.,1.})
    {
        const P Axis(Tail,Side*Track,Z0);
        const P Extent=Y*Side*Width;
        M.Press(Soot,Axis,P(.134,1.091*Width,.197),.036);
        M.Bar(Scarlet,Axis-X*.073-Extent*.036,Axis-X*.073+Extent*.416,.023,.113);
        Stop.Bar(RedHot,Axis-X*.093-Extent*.046,Axis-X*.093+Extent*.419,.031,.124);
        M.Bar(Orange,Axis-X*.073-Extent*.253,Axis-X*.073-Extent*.079,.023,.109);
        M.Bar(Alloy,Axis-X*.073-Extent*.416,Axis-X*.073-Extent*.283,.023,.109);
        Backup.Bar(Ice,Axis-X*.094-Extent*.423,Axis-X*.094-Extent*.273,.031,.114);
    }
}

static void Lighthouse(FDesign& D,FMesh& M,P At,double Size)
{
    M.Rod(Soot,At-Z*(Size*.173),At+Z*(Size*.019),Size,10);
    M.Tube(Amber,At,At+Z*(Size*.933),Size*.83,Size*.733,12);
    M.Rod(Soot,At+Z*(Size*.933),At+Z*Size,Size*.76,12);
    FMesh& Beacon=D.Add(RotaryBeacon,At+Z*(Size*.511));
    Beacon.Rod(Orange,X*(Size*.514),X*(Size*.914),Size*.344,9);
    Beacon.Rod(Reflective,X*(Size*.914),X*(Size*.947),Size*.279,9);
}

// Cab with a wraparound front screen, return panes and overhead task lighting.
// The central operator's cell straddles both moving halves of the articulated tractor.
static void Pavilion(FDesign& D,FMesh& M,double Center,double Floor,double Roof,double Width,bool Forward)
{
    FMesh& G=D.Add(Outside);
    const double Bias=Forward?.087:-.163;
    const double Length=Forward?.943:.861;
    const double Fore=Center+Length,Back=Center-Length;
    const double Sill=Floor+.294;
    const double Crown=Roof-.136;
    const double Height=Crown-Sill;
    auto Screen=[&](double U,double V){
        const double K=V*2.-1.;
        return P(Fore+Bias*U-.207*K*K,K*Width*(.984-.076*U),Sill+Height*U);};
    G.Surface(Glass,5,16,Screen,[](double,double V){return X+Y*(V-.5);});
    D.WindshieldTrim(G,Screen);
    G.Quad(Glass,P(Back,-Width,Sill),P(Back,Width,Sill),
        P(Back+.093,Width*.914,Crown),P(Back+.093,-Width*.914,Crown),-X);
    M.Press(Gun,P(Center,0,Floor+.087),P(2.*Length+.011,Width*2.036,.219),.059,.489);
    M.Press(D.Paint,P(Center,0,Sill-.091),P(2.*Length+.083,Width*2.123,.221),.062,.447);
    M.Press(Charcoal,P(Center,0,Crown+.019),P(2.*Length+.304,Width*2.187,.132),.049,.459);
    M.Press(Forward?Cream:D.Paint,P(Center,0,Crown+.113),P(2.*Length+.337,Width*2.224,.126),.044,.327);
    M.Press(Grey,P(Center-.111,0,Crown+.179),P(1.066,Width*1.231,.073),.047,.496);
    for (double Sign:{-1.,1.})
    {
        auto At=[&](double Ax,double Side,double Level){return P(Ax,Sign*Width*Side,Level);};
        const P S0=Screen(0.,Sign<0.?0.:1.), S1=Screen(1.,Sign<0.?0.:1.);
        const P B0=At(Back,1.,Sill),B1=At(Back+.093,.914,Crown);
        G.Quad(Glass,B0,S0,S1,B1,Y*Sign);
        M.Bar(Charcoal,S0,S1,.079,.074);
        M.Bar(Soot,B0,B1,.134,.136);
        M.Bar(D.Paint,B0+Y*(Sign*.069),B1+Y*(Sign*.069),.029,.123);
        M.Rod(Gun,At(Back+.364,.998,Sill),At(Back+.359,.913,Crown),.031);
        M.Rod(Alloy,At(Back+.483,1.02,Sill+.257),At(Back+.489,1.017,Sill+.434),.026);
        const P Arm=FMath::Lerp(S0,S1,.921);
        const P Size(.114,.231,.357);
        const P Mirror=WingMirror::Station(At(Fore+.095,1.296,Crown-.339),
            P(Center-.069,0.,Crown-.317),S0,S1,Size,.051);
        const P Elbow=Mirror+P(.076,Sign*-.057,.256);
        M.Rod(Gun,Arm,Elbow,.026);
        M.Rod(Charcoal,Arm-Z*.117,Elbow-Z*.047,.021);
        M.Rod(Gun,Elbow,Mirror+P(.034,0,.077),.029);
        WingMirror::Fit(D,M,Mirror,Size,Soot);
        const P Pod=At(Fore+.126,.784,Crown+.013);
        M.Press(Soot,Pod,P(.156,.372,.132),.024);
        for (int K=-1;K<=1;K++)
        {
            const P Socket=Pod+Y*K*.106;
            M.Rod(Grey,Socket,Socket+X*.089,.055,9);
            M.Rod(Ice,Socket+X*.089,Socket+X*.093,.043,10);
        }
        M.Block(Orange,At(Back-.017,1.087,Crown+.069),P(.137,.062,.081));
        M.Bar(Grey,At(Back-.076,1.043,Sill-.261),At(Fore-.084,1.051,Sill-.259),.157,.051);
    }
    Lighthouse(D,M,P(Center-.471,Width*.841,Roof+.059),.116);
    M.Rod(Gun,P(Center-.39,-.249,Roof+.027),P(Center-.59,-.249,Roof+.52),.012);
    D.Cabin(Width*.946,Sill+.124,Crown-.317,Center-.069,Fore-.193,true);
    D.GlazedCabin(Width*.926,Sill+.11,Back+.059,true);
}

static void MachineAxle(FMesh& M,P Hub)
{
    M.Rod(Gun,Hub,Hub*P(1,-1,1),.147,12);
    M.Sphere(Charcoal,Hub*P(1,0,1),P(.261,.329,.234),12);
    for (double S:{-1.,1.})
    {
        const P Pin(Hub.X,Hub.Y*S*.773,Hub.Z);
        M.Rod(Grey,Pin-Z*.168,Pin+Z*.168,.111,9);
        M.Rod(Grey,Pin+Z*.101,Pin+P(-.176,-S*.26,.267),.054);
    }
}

static void HeaderUnit(FDesign& D)
{
    const P Pin=HeaderPin();
    const P Axis=CutterAxis()-Pin;
    const P Hub=AugerAxis()-Pin;
    FMesh& Box=D.Add(CropHeader,Pin);
    FMesh& Wheel=D.Add(CropReel,CutterAxis());
    FMesh& Screw=D.Add(CropAuger,AugerAxis());
    auto Base=[&](double Ax,double Width,double Level){return P(Ax,Width,Level)-Pin;};
    Box.Press(Soot,Base(2.214,0,.697),P(1.223,1.166,.621),.111,.372);
    Box.Block(Gun,Base(3.461,0,.173),P(1.714,5.453,.126));
    Box.Block(D.Paint,Base(2.692,0,.507),P(.184,5.451,.736));
    Box.Block(Soot,Base(4.291,0,.161),P(.184,5.537,.097));
    Box.Rod(Gun,Hub-2.706*Y,Hub+2.706*Y,.157,12);
    // Staggered replaceable knives. Each point is a solid triangular wedge.
    for (int K=-29;K<=29;K++)
    {
        const P Low=Base(4.339,K*.091,.141);
        const P Nose=Low+P(K%2?.246:.193,0,-.041);
        const P Side=Y*.044;
        Box.Tri(Bright,Low-Side,Nose,Low+Side,Z);
        Box.Tri(Gun,Low+Side,Nose,Low-Side,-Z);
        Box.Tri(Grey,Low+Side,Nose,Low+Z*.04,Y);
        Box.Tri(Grey,Low-Side,Nose,Low+Z*.04,-Y);
    }
    for (double Sign:{-1.,1.})
    {
        Ram(D,Sign<0.?HeaderRamL:HeaderRamR,.067,Straw);
        const P Offset=Y*(Sign*2.741);
        const P Support=Base(2.621,Sign*2.743,.859);
        const P Pivot=Axis+Offset;
        Box.Block(D.Paint,Base(3.064,Sign*2.717,.446),P(1.011,.193,.59));
        Box.Foil(D.Paint,Base(3.047,Sign*2.737,.127),Base(4.681,Sign*2.737,.107),
            Base(4.317,Sign*2.737,.392),Base(3.151,Sign*2.737,.73),.17,Y);
        Box.Bar(Cream,Base(4.163,Sign*2.737,.463),Base(4.667,Sign*2.737,.143),.199,.076);
        Box.Bar(Charcoal,Support,Pivot,.156,.173);
        Box.Rod(Grey,Support+Z*.161,Pivot+Z*.041,.039);
        Box.Rod(Straw,Pivot-Y*(Sign*.066),Pivot+Y*(Sign*.116),.143,12);
        Box.Rod(Gun,Pivot+Y*(Sign*.116),Pivot+Y*(Sign*.131),.086,10);
        Hazard(Box,Base(2.574,Sign*2.347,.689),.523,.216,-1.);
        Box.Rod(Alloy,Base(2.626,Sign*2.717,.621),Base(2.532,Sign*2.717,1.37),.017,6);
        Box.Rod(Orange,Base(2.541,Sign*2.717,1.289),Base(2.532,Sign*2.717,1.394),.042,6);
        // The left and right helical flights feed the throat in opposite directions.
        auto Flight=[&](double U,double V){
            const double A=U*Tau*3.73;
            return P(FMath::Cos(A)*V,Sign*(.384+U*2.246),FMath::Sin(A)*V);};
        for (double Face:{-1.,1.})
            Screw.Surface(Steel,65,2,[&](double U,double V){return Flight(U,.153+.158*V)+Y*(Face*.012);},
                [&](double,double){return Y*Face;});
        Screw.Surface(D.Paint,65,1,[&](double U,double V){return Flight(U,.311)+Y*(V*.024-.012);},
            [&](double U,double){return Flight(U,.3)*P(1,0,1);});
    }
    Wheel.Rod(Soot,-Y*2.823,Y*2.823,.079,12);
    for (int K=0;K<6;K++)
    {
        const double Angle=Tau*K/6.;
        const P Out(FMath::Cos(Angle),0,FMath::Sin(Angle));
        const P Blade=Out*.534;
        Wheel.Rod(Gun,Blade-Y*2.636,Blade+Y*2.636,.035,7);
        for (int J=-2;J<=2;J++)
        {
            const P Stem=Y*(J*1.303);
            Wheel.Bar(Soot,Stem,Stem+Blade,.054,.063);
            Wheel.Bar(Grey,Stem+Blade,Stem+FQuat(Y,Tau/6.).RotateVector(Blade),.037,.031);
        }
        for (int J=-13;J<=13;J++)
        {
            const P Tine=Blade+Y*(J*.191);
            Wheel.Rod(Grey,Tine,Tine+Out*.164+(Y^Out)*.053,.009,4);
        }
        Screw.Bar(Steel,Out*.174-Y*.367,Out*.174+Y*.367,.089,.081);
    }
}

static void HarvestLoad(FDesign& D,EChannel Slot,double Length,double Width,double Height)
{
    FMesh& M=D.Add(Slot);
    const FFinish Chaff(222,163,61,EMat::Matte),Husk(175,111,37,EMat::Matte),Tip(245,206,98,EMat::Matte);
    auto Crown=[&](double U,double V){
        const double Ax=2.*U-1.,Side=2.*V-1.;
        const double Slope=(1.-Side*Side)*(1.-Ax*Ax);
        const double Dimple=.027*FMath::Sin(Ax*21.+Side*13.)+.014*FMath::Cos(Side*23.);
        if (Slot==CropFill)
        {
            const double Edge=1.+Dimple*.437;
            const double Travel=Ax*FMath::Sqrt(1.-.371*Side*Side)*Edge;
            const double Across=Side*FMath::Sqrt(1.-.371*Ax*Ax)*Edge;
            return P(Travel*Length*.5,Across*Width*.5,
                Height*(.079+1.141*FMath::Pow(FMath::Max(0.,Slope),.537)+Dimple));
        }
        return P(Ax*Length*.5,Side*Width*.5,Height*(.813+.421*Slope+Dimple));};
    M.Surface(Chaff,29,21,Crown,[](double,double){return Z;});
    for (int K=0;K<2;K++)
    {
        const double Sign=K?1.:-1.;
        M.Surface(Husk,19,1,[&](double U,double V){return Crown(K,U)*P(1.,1.,V);},
            [&](double,double){return X*Sign;});
        M.Surface(Husk,23,1,[&](double U,double V){return Crown(U,K)*P(1.,1.,V);},
            [&](double,double){return Y*Sign;});
    }
    // Baked highlights on small chaff clusters avoid a flat, uniformly yellow surface.
    for (int K=1;K<=167;K++)
    {
        const P Top=Crown(.033+(K*83%167)*.00559,.032+(K*97%167)*.00559);
        const double Angle=Tau*double((K*11)%137)/137.;
        const P Long=P(FMath::Cos(Angle),FMath::Sin(Angle),0)*(.014+(K%4)*.004);
        const P Across=(Long^Z)*.691;
        const P Peak=Top+Z*Height*.031;
        M.Tri(Tip,Top-Long,Top-Across,Peak,Z);
        M.Tri(Husk,Top+Long,Top+Across,Peak,Z);
    }
    if (Slot==CropFill)
    {
        // Sight glasses on each cheek follow the same volume as the hopper.
        FMesh& Meter=D.Add(CropMeter);
        for (double Side:{-1.,1.})
            Meter.Block(Reflective,P(.707,Side*1.449,.299),P(.076,.019,.597));
    }
}

// Attach optional equipment to the same frame as its hardpoints. A conventional
// rear-deck mount would float during steering articulation or when tipping a bed.
static void Workshop(FDesign& D,FMesh& M,FMesh& Tail,P Roof,double RoofWidth,P WingBase,double SpanY,P Pipe)
{
    const FFinish Signal=D.Options.Finish==4?Carbon:D.Accent;
    const bool Small=D.Is(TEXT("tipper"));
    const bool TractorBody=D.Is(TEXT("hinge"));
    const bool CombineBody=D.Is(TEXT("combine"));
    const double R=Small?.059:.091;
    const int Pack=D.Options.Addons;
    if (Pack==1||D.Kit)
    {
        for (double Side:{-1.,1.})
        {
            const P Deck=Roof+Y*(Side*RoofWidth*.83);
            const double Run=Small?.347:.491;
            M.Bar(Signal,Deck-X*Run,Deck+X*Run,.083,.091);
            M.Bar(Gun,Deck-X*Run-Z*.04,Deck+X*Run-Z*.04,.119,.041);
            M.Rod(Alloy,Deck+P(Run,0,-.081),Deck+P(Run,0,.116),.023);
            M.Rod(Gun,Deck+P(Run,0,.117),Deck+P(Run-.047,0,.433),.014);
        }
    }
    if (Pack==2||D.Kit>=3)
    {
        const P Rail=Roof+P(Small?.343:.443,0,.086);
        for (double Side:{-1.,1.})
        {
            const P Mount=Rail+Y*Side*RoofWidth*.647;
            M.Bar(Steel,Mount-Z*.143,Mount,.051,.057);
        }
        M.Bar(Carbon,Rail-Y*RoofWidth*.921,Rail+Y*RoofWidth*.921,.111,.076);
        for (int K=-3;K<=3;K++)
        {
            const P Tip=Rail+P(.031,K*RoofWidth*.244,R*.919);
            M.Rod(Carbon,Tip-X*R,Tip,R,11);
            M.Rod(Ice,Tip,Tip+X*R*.139,R*.793,12);
        }
    }
    if (Pack==4)
    {
        const P Foot=Roof+Z*.096;
        const double Width=RoofWidth*.603;
        for (double Side:{-1.,1.})
        {
            M.Block(Gun,Foot+P(0,Side*Width*.831,-.109),P(.606,.097,.203));
            M.Bar(Carbon,Foot+P(-.384,Side*Width,.063),Foot+P(.384,Side*Width,.063),.04,.049);
        }
        M.Press(Steel,Foot,P(.754,Width*2.14,.057),.019);
        M.Press(FFinish(131,85,54,EMat::Matte),Foot+Z*.147,P(.571,Width*1.786,.273),.069,.64);
        for (double Side:{-1.,1.})
            M.Press(Charcoal,Foot+P(0.,Side*Width*.411,.153),P(.592,.059,.288),.049,.561);
    }
    if (D.Options.Glow)
    {
        const FFinish Tones[]={Black,FFinish(52,104,255,EMat::Neon),FFinish(33,255,134,EMat::Neon),
            FFinish(255,39,31,EMat::Neon),FFinish(189,39,255,EMat::Neon)};
        for (double Side:{-1.,1.})
        {
            const P Anchor=TractorBody?P(0,.911*Side,2.032):CombineBody?P(0,.726*Side,.493):
                Small?P(.167,Side*.693,.433):P(-.102,Side*.689,.709);
            const double Run=Small?.394:.734;
            M.Bar(Charcoal,Anchor-X*Run,Anchor+X*Run,.111,.074);
            M.Bar(Tones[D.Options.Glow],Anchor+P(-Run,.036*Side,-.037),Anchor+P(Run,.036*Side,-.037),.043,.037);
        }
    }
    const int Grade=D.Options.Wing?D.Options.Wing:Pack==3?3:0;
    if (Grade)
    {
        FMesh& Frame=Small||D.Is(TEXT("dray"))?M:Tail;
        const double Rise=(Grade<=2?.061:.281)*(Small?.596:1.);
        const P Top=WingBase+Z*Rise;
        const double Depth=(Grade==1?.133:.263)*(Small?.728:1.);
        for (double Side:{-1.,1.})
        {
            const P Place=WingBase+Y*(Side*SpanY*.621);
            Frame.Bar(Gun,Place-Z*.133,Place+Z*Rise,.043,.101);
            if (Grade>1) Frame.Block(Signal,Top+Y*Side*SpanY,P(Depth,.026,Grade==4?.234:.139));
        }
        Frame.Block(Grade==1?D.Paint:Carbon,Top,P(Depth,SpanY*2.,.048),FRotator(-9.,0.,0.));
        Frame.Bar(Signal,Top+P(-Depth*.51,-SpanY,.019),Top+P(-Depth*.51,SpanY,.019),.022,.039);
        if (Grade==4) Frame.Block(D.Paint,Top-Z*.109,P(Depth*.89,SpanY*2.,.037),FRotator(-13.,0.,0.));
    }
    if (D.Options.Exhaust)
    {
        const bool SideExit=D.Options.Exhaust==4;
        for (double Side:{-1.,1.})
        {
            const P Anchor=Pipe*P(1,Side,1);
            const double Radius=R*(D.Options.Exhaust==3?.677:.914);
            for (int K=0;K<(D.Options.Exhaust==3?2:1);K++)
            {
                const P Start=Anchor+Y*(Side*Radius*2.31*K);
                const P Bend=Start+P(-.134,0,-.073);
                const P Tip=Bend+(SideExit?Y*Side*.337:-X*.231);
                const P Out=(Tip-Bend).GetSafeNormal();
                Tail.Rod(Gun,Start,Bend,Radius,9);
                Tail.Tube(D.Options.Exhaust==2?FFinish(73,105,182,EMat::Metal):Alloy,Bend,Tip,Radius,Radius*1.111,12);
                Tail.Rod(Shadow,Tip,Tip+Out*.007,Radius*.893,12);
            }
        }
    }
}

static void Combine(FDesign& D)
{
    FMesh& M=D.Add();
    M.Press(Gun,P(-.077,0,.791),P(5.437,1.452,.693),.119,.518);
    M.Block(Charcoal,P(-.114,0,1.311),P(5.528,1.431,.759));
    for (int I:{0,2}) MachineAxle(M,D.Hub(I));
    // Round rear cooling pack, shouldered hopper and a grain sight strip.
    M.Loft(D.Paint,{{-3.796,2.14,.984,.497},{-3.571,2.149,1.276,.812},
        {-2.717,2.187,1.418,.953},{-.669,2.183,1.431,.986},{.293,2.327,1.357,.821},
        {.941,2.227,.912,.569}},.393,22);
    M.Press(Charcoal,P(-1.198,0,3.101),P(2.476,2.719,.204),.051,.392);
    M.Block(Soot,P(-1.198,0,3.113),P(2.296,2.504,.23));
    for (double Sign:{-1.,1.})
    {
        M.Block(Gun,P(-1.198+Sign*1.173,0,3.389),P(.096,2.683,.551));
        M.Block(Charcoal,P(-1.198,Sign*1.309,3.389),P(2.39,.087,.551));
        M.Block(Black,P(-1.198+Sign*1.193,0,3.653),P(.161,2.791,.089));
        M.Block(Black,P(-1.198,Sign*1.339,3.653),P(2.484,.119,.089));
    }
    HarvestLoad(D,CropFill,2.237,2.499,.537);
    // From the high harvesting camera the cooling deck is a prominent
    // moving landmark. Keep the fan and guard above the rear pack.
    M.Press(Charcoal,P(-2.989,0,3.069),P(1.183,2.141,.168),.062,.421);
    const P Fan(-2.977,0,3.191);
    M.Rod(Soot,Fan-Z*.083,Fan-Z*.019,.486,26);
    M.Ring(Grey,Fan-Z*.019,Z,.493,.024,26,5);
    FMesh& Cooling=D.Add(MainRotor,Fan);
    for (int K=0;K<8;K++)
    {
        const P Out=FQuat(Z,Tau*K/8.).RotateVector(X);
        const P Side=Z^Out;
        Cooling.Foil(Steel,Out*.071-Side*.04,Out*.131+Side*.084,
            Out*.443+Side*.156,Out*.461-Side*.036,.021);
        M.Bar(Soot,Fan+Z*.051,Fan+Out*.489+Z*.049,.026,.019);
    }
    for (int K=0;K<4;K++) M.Ring(Soot,Fan+Z*.052,Z,.181+K*.106,.009,28,4);
    M.Rod(Gun,Fan+Z*.041,Fan+Z*.084,.163,18);
    M.Rod(Straw,Fan+Z*.083,Fan+Z*.094,.114,6);
    for (double Sign:{-1.,1.})
    {
        M.Press(Soot,P(-2.991,Sign*.783,3.146),P(.957,.401,.073),.029);
        M.Bar(D.Paint,P(-3.456,Sign*1.021,3.166),P(-2.521,Sign*1.021,3.166),.079,.057);
        for (int K=0;K<8;K++)
            M.Block(Steel,P(-3.364+K*.107,Sign*.786,3.192),P(.053,.336,.027),FRotator(-23.,0.,0.));
    }
    M.Press(Charcoal,P(-3.779,0,2.192),P(.182,2.064,1.053),.092,.395);
    for (int K=0;K<10;K++)
        M.Block(Grey,P(-3.876,0,1.788+.089*K),P(.049,1.897,.034),FRotator(13.,0.,0.));
    M.Block(Cream,P(-3.916,0,2.243),P(.071,1.792,.131));
    M.Rod(Gun,P(-3.939,0,2.243),P(-3.974,0,2.243),.119,14);
    M.Rod(Straw,P(-3.974,0,2.243),P(-3.99,0,2.243),.089,6);
    M.Press(Gun,P(-3.144,0,1.293),P(1.373,2.293,.247),.073,.431);
    for (int K=-9;K<=9;K++)
        M.Bar(Carbon,P(-3.312,K*.111,1.256),P(-3.789,K*.126,.917),.048,.067);
    M.Press(D.Paint,P(1.596,0,1.892),P(2.203,2.073,.347),.111,.432);
    M.Press(Gun,P(1.731,0,2.097),P(2.207,2.634,.179),.043);
    M.Press(Soot,P(2.721,0,1.932),P(.116,1.824,.23),.022);
    Pavilion(D,M,1.716,2.079,3.863,1.021,true);
    for (double Sign:{-1.,1.})
    {
        auto Side=[&](double Ax,double Wide,double Level){return P(Ax,Sign*Wide,Level);};
        M.Press(Cream,Side(-1.516,1.421,2.289),P(3.157,.062,.249),.027);
        M.Block(D.Accent,Side(-1.381,1.454,2.159),P(2.699,.017,.069));
        M.Press(Soot,Side(-2.572,1.407,2.601),P(.816,.089,.439),.059,.636);
        for (int K=0;K<6;K++)
            M.Bar(Grey,Side(-2.919+.13*K,1.463,2.418),Side(-2.767+.13*K,1.463,2.761),.049,.049);
        M.Block(Carbon,Side(-.491,1.39,3.083),P(.187,.113,.776));
        for (int K=0;K<11;K++)
            M.Block(Alloy,Side(-.541,1.451,2.794+.059*K),P(.044,.014,.013));
        const P Lens=Side(2.793,.707,1.949);
        M.Press(Ice,Lens,P(.039,.326,.114),.024,.452);
        M.Block(Gun,Side(1.714,1.236,1.913),P(1.973,.946,.186));
        M.Block(D.Paint,Side(1.683,1.716,1.973),P(1.936,.059,.153));
        // Non-slip gallery rail above the leading wheel.
        for (int K=-1;K<=1;K++) M.Rod(Grey,Side(1.793+K*.859,1.519,2.013),Side(1.793+K*.859,1.519,2.714),.022);
        for (double H:{2.371,2.714}) M.Rod(Cream,Side(.934,1.519,H),Side(2.652,1.519,H),.024);
        Hazard(M,Side(-3.771,.929,1.539),.461,.209,-1.);
    }
    // The unloading spout folds above the right wheel. The ladder is on the left.
    M.Rod(Straw,P(-.729,1.249,2.311),P(-.799,1.53,3.229),.247,14);
    M.Rod(Gun,P(-.832,1.517,3.091),P(-1.101,1.517,3.088),.246,12);
    M.Tube(D.Paint,P(-.941,1.514,3.153),P(-4.313,1.514,3.502),.213,.184,14);
    M.Tube(Charcoal,P(-4.264,1.514,3.506),P(-4.57,1.513,3.221),.201,.239,12);
    M.Rod(Shadow,P(-4.577,1.513,3.214),P(-4.58,1.513,3.211),.201,12);
    for (double Offset:{-.249,.249})
        M.Rod(Gun,P(.371+Offset,-1.593,.379),P(.687+Offset,-1.458,2.182),.043);
    for (int K=0;K<7;K++)
        M.Block(K==0?Straw:Steel,P(.392+K*.048,-1.571+K*.016,.446+K*.249),P(.511,.239,.053));
    PickupLamps(D,M,-3.719,.976,1.312,.576);
    Workshop(D,M,M,P(1.716,0,3.917),.861,P(-3.237,0,3.037),1.103,P(-3.436,.439,1.249));
    HeaderUnit(D);
}

static void Tractor(FDesign& D)
{
    FMesh& Core=D.Add();
    FMesh& Front=D.Add(HingeFront);
    FMesh& Tail=D.Add(HingeRear);
    FMesh& Bulbs=D.Add(HingeBeam);
    const FFinish Mark=D.Livery?D.Accent:Cream;
    for (int I:{0,2})
    {
        FMesh& Axle=I==0?Front:Tail;
        const double Direction=I==0?1.:-1.;
        MachineAxle(Axle,D.Hub(I));
        Axle.Press(Gun,P(1.561*Direction,0,.908),P(2.527,1.239,.736),.11,.512);
        Axle.Rod(Grey,P(0,0,I==0?1.041:.687),P(.919*Direction,0,I==0?1.063:.887),.218,12);
        for (double Sign:{-1.,1.})
        {
            auto Side=[&](double Ax,double Wide,double Height){return P(Ax*Direction,Sign*Wide,Height);};
            Axle.Block(Charcoal,Side(1.796,.729,1.693),P(1.828,.201,.371));
            Axle.Bar(Charcoal,Side(1.251,1.274,2.017),Side(2.257,1.274,2.017),.936,.141);
            Axle.Bar(D.Paint,Side(1.243,1.746,2.021),Side(2.262,1.746,2.021),.044,.155);
            for (double E:{-1.,1.})
            {
                const P Top=Side(1.754+.499*E,1.271,2.021);
                const P End=Side(1.754+.983*E,1.271,1.559);
                Axle.Bar(Charcoal,Top,End,.936,.109);
                Axle.Bar(D.Paint,Top+Y*Sign*.472,End+Y*Sign*.472,.043,.126);
                Axle.Rod(Gun,End-Y*Sign*.419,Side(1.76,.631,1.429),.051);
            }
            Axle.Block(Charcoal,Side(1.761,.752,1.491),P(1.229,.123,.681));
        }
    }
    // Three coaxial collars support the cab and both independent walking beams.
    Core.Rod(Gun,P(0,0,.519),P(0,0,2.039),.287,16);
    for (int K=0;K<4;K++) Core.Rod(K==3?Straw:Grey,P(0,0,.557+.33*K),P(0,0,.691+.33*K),.356,18);
    Core.Tube(Carbon,P(0,0,1.627),P(0,0,2.079),.437,.903,16);
    Core.Press(Gun,P(0,0,2.08),P(1.853,1.993,.193),.071);
    for (double Sign:{-1.,1.})
    {
        const P Start=HingeSocket(Sign),Stop=HingePiston(Sign);
        Ram(D,Sign<0.?HingeRamL:HingeRamR,.091,D.Paint);
        Tail.Rod(Gun,Start-Z*.139,Start+Z*.139,.134,10);
        Front.Rod(Gun,Stop-Z*.139,Stop+Z*.139,.134,10);
        Core.Rod(Straw,P(-.227,.921*Sign,1.969),P(-.227,.921*Sign,2.743),.026);
        Core.Rod(Gun,P(.394,.919*Sign,1.996),P(.394,.919*Sign,2.709),.026);
        Core.Rod(Straw,P(-.227,.921*Sign,2.743),P(.394,.919*Sign,2.709),.026);
        for (int K=0;K<3;K++) Core.Block(K==0?Steel:Soot,P(.019,Sign*.934,1.461+.219*K),P(.436,.237,.056));
    }
    Pavilion(D,Core,0.,2.14,3.723,.816,false);
    Front.Loft(D.Paint,{{.617,1.52,.289,.257},{1.173,1.823,.697,.541},{1.964,1.839,.791,.629},
        {2.731,1.747,.744,.541},{3.129,1.643,.673,.49},{3.181,1.639,.549,.423}},.386,22);
    Front.Press(Soot,P(3.163,0,1.659),P(.133,1.183,.798),.067,.469);
    for (int K=-3;K<=3;K++) Front.Block(Grey,P(3.239,0,1.62+K*.09),P(.034,1.074,.032));
    Front.Press(Gun,P(3.046,0,.913),P(.517,1.551,.511),.074,.411);
    for (int K=-5;K<=5;K++) Front.Block(Steel,P(3.181,K*.127,.921),P(.411,.109,.399));
    Front.Rod(Charcoal,P(1.394,.733,1.357),P(1.417,.757,3.016),.133,14);
    Front.Rod(Alloy,P(1.414,.757,2.934),P(1.417,.757,3.361),.072,12);
    Front.Rod(Soot,P(1.417,.757,3.31),P(1.316,.757,3.502),.076,12);
    Tail.Press(D.Paint,P(-1.986,0,1.476),P(2.041,1.713,.823),.091,.416);
    Tail.Press(Carbon,P(-2.441,0,1.926),P(.696,1.491,.143),.029,.516);
    Tail.Press(Gun,P(-2.931,0,1.131),P(.437,1.372,.446),.066);
    for (double Sign:{-1.,1.})
    {
        Front.Bar(Mark,P(1.799,.799*Sign,2.177),P(2.923,.692*Sign,2.007),.039,.126);
        for (int K=0;K<4;K++)
            Front.Bar(Soot,P(2.641+.066*K,.743*Sign,1.679),P(2.819+.066*K,.728*Sign,1.899),.049,.036);
        Front.Press(Gun,P(3.083,Sign*.676,1.783),P(.223,.329,.299),.077,.566);
        for (double H:{1.719,1.841})
            Bulbs.Press(Ice,P(3.204,Sign*.671,H),P(.054,.239,.061),.023,.434);
        Front.Block(Orange,P(3.094,Sign*.842,1.811),P(.111,.017,.076));
        Tail.Rod(Grey,P(-2.814,Sign*.466,1.471),P(-3.196,Sign*.511,.793),.063);
        Tail.Rod(D.Paint,P(-2.658,Sign*.406,.763),P(-3.281,Sign*.517,.739),.079);
        Tail.Ring(Grey,P(-3.319,Sign*.517,.736),Y,.08,.026,12,5);
        Hazard(Tail,P(-3.032,Sign*.571,1.451),.349,.213,-1.);
    }
    Tail.Rod(Grey,P(-2.922,0,.821),P(-3.384,0,.827),.127,10);
    Tail.Rod(Straw,P(-3.383,0,.827),P(-3.417,0,.827),.104,12);
    PickupLamps(D,Tail,-3.034,.601,1.761,.396);
    Workshop(D,Core,Tail,P(0,0,3.772),.683,P(-2.781,0,1.946),.914,P(-3.066,.511,1.088));
}

static void Tipper(FDesign& D,bool Grain)
{
    const P Pin=BoxPin(Grain);
    const P Joint=GatePin(Grain);
    const double Length=Grain?2.998:1.076;
    const double Width=Grain?1.079:.724;
    const double Rise=Joint.Z-Pin.Z;
    HarvestLoad(D,Grain?GrainFill:TipFill,Length-.086,2.*Width-.097,Rise-.087);
    const double Back=Joint.X-Pin.X;
    const FFinish Plank=Grain?FFinish(138,79,43,EMat::Matte):D.Paint;
    FMesh& M=D.Add(Grain?GrainBed:TipBed,Pin);
    FMesh& Gate=D.Add(Grain?GrainGate:TipGate,Joint);
    const EChannel Cylinder=Grain?GrainRam:TipRam;
    Ram(D,Cylinder,Grain?.093:.049,Straw);
    M.Block(Grey,P(Length*.5,0,0),P(Length+.034,Width*2.,.103));
    M.Press(Soot,P(Length*.5,0,.047),P(Length,Width*1.887,.047),.021);
    for (int K=-6;K<=6;K++)
    {
        const P Position(Length*.517,Width*K*.143,.074);
        M.Block(Grain?Plank:Gun,Position,P(Length*.889,Width*(Grain?.139:.057),.024));
    }
    M.Block(Soot,P(Length,0,Rise*.51),P(.073,Width*2.,Rise));
    M.Block(Plank,P(Length+.029,0,Rise*.54),P(.036,Width*1.967,Rise));
    const int Rows=Grain?6:2;
    const double Pitch=(Rise-.061)/Rows;
    const FFinish Rails=Grain?D.Paint:Carbon;
    for (int K=0;K<Rows;K++)
    {
        const double H=.054+(K+.5)*Pitch;
        const FFinish Slat=Grain&&K%2?FFinish(159,91,43,EMat::Matte):Plank;
        Gate.Block(Slat,P(0,0,H-Rise),P(.041,Width*1.966,Pitch-.009));
        for (double S:{-1.,1.})
            M.Block(Slat,P(Length*.5,S*Width,H),P(Length-.026,.041,Pitch-.009));
    }
    for (double Sign:{-1.,1.})
    {
        const P Side=Y*Sign*Width;
        for (int K=0;K<(Grain?5:3);K++)
        {
            const double U=Grain?.25*K:.5*K;
            const P Bar=Side*1.019+X*Length*U;
            M.Bar(Rails,Bar,Bar+Z*Rise,.056,.067);
        }
        M.Bar(Rails,Side+Z*Rise,Side+Z*Rise+X*Length,.062,.057);
        M.Bar(Gun,Side+X*.037,Side-X*.037,.09,.081);
        M.Rod(Grey,Side*1.044,Side*1.097,.047,9);
        M.Rod(Grey,Side*1.061+P(Back,0,Rise),Side*.636+P(Back,0,Rise),.044,10);
        M.Bar(Rails,Side+Z*Rise,Side+P(Back,0,Rise),.053,.053);
        Gate.Block(Rails,Side*.739-P(.031,0,Rise*.447),P(.051,.068,Rise*.914));
        Gate.Block(Gun,Side*.722-Z*.021,P(.083,.133,.066));
        Gate.Block(Red,Side*.713+P(-.06,0,-Rise*.671),P(.027,.076,.041));
        if (Grain)
        {
            Gate.Bar(Steel,Side*.666-Z*Rise*.081-X*.051,Side*.038-Z*Rise*.873-X*.051,.051,.057);
            M.Bar(Steel,Side*1.022+Z*Rise,Side*1.022+X*Length*.473+Z*.071,.047,.051);
            M.Bar(Steel,Side*1.022+X*Length+Z*Rise,Side*1.022+X*Length*.541+Z*.071,.047,.051);
        }
    }
    Gate.Block(Rails,O,P(.073,Width*2.071,.061));
    Gate.Block(Rails,-Z*(Rise-.023),P(.059,Width*2.079,.059));
    Gate.Press(Rubber,P(-.031,0,-Rise*.473),P(.031,.271,.067),.016);
    Gate.Rod(Alloy,P(-.061,-.087,-Rise*.439),P(-.061,.087,-Rise*.439),.017,8);
}

static void OrchardCart(FDesign& D)
{
    FMesh& M=D.Add();
    FMesh& G=D.Add(Outside);
    const FFinish Stripe=D.Livery?D.Accent:Straw;
    M.Press(Soot,P(.073,0,.411),P(2.876,1.017,.251),.073,.424);
    M.Press(Gun,P(.181,0,.541),P(1.111,1.447,.259),.053,.465);
    M.Loft(D.Paint,{{.419,.786,.647,.146},{.661,.869,.741,.167},
        {1.029,.843,.764,.184},{1.38,.786,.706,.167},{1.493,.731,.544,.117}},.489,18);
    M.Press(Charcoal,P(1.467,0,.716),P(.119,.961,.219),.061,.477);
    for (int K=-4;K<=4;K++) M.Block(Grey,P(1.531,K*.091,.714),P(.029,.039,.138));
    M.Press(Black,P(-.983,0,.629),P(1.096,.893,.324),.037);
    M.Press(Soot,P(-1.417,0,.702),P(.119,1.473,.183),.037);
    M.Bar(Steel,P(-1.081,0,.378),P(-1.576,0,.362),.101,.094);
    M.Rod(Alloy,P(-1.567,0,.353),P(-1.567,0,.433),.039);
    M.Sphere(Alloy,P(-1.567,0,.454),P(.047,.047,.047),10);
    M.Press(Soot,P(.14,0,1.801),P(1.156,1.476,.092),.039,.53);
    M.Press(D.Paint,P(.14,0,1.852),P(1.11,1.401,.049),.021,.494);
    for (int K=-4;K<=4;K++)
        M.Block(Steel,P(.17,.14*K,1.883),P(.916,.041,.021));
    auto Pane=[](double U,double V){
        return P(.796-.284*U,(V*2.-1.)*(.664-.078*U),.946+.826*U);};
    G.Surface(Glass,1,3,Pane,[](double,double){return X;});
    D.WindshieldTrim(G,Pane);
    for (double Sign:{-1.,1.})
    {
        auto S=[&](double Ax,double Wide,double Height){return P(Ax,Sign*Wide,Height);};
        M.Bar(Gun,S(.731,.657,.533),S(-.467,.673,.511),.103,.087);
        M.Rod(Grey,S(.804,.677,.91),S(.501,.581,1.799),.047,9);
        M.Rod(Soot,S(.539,.593,1.776),S(-.294,.588,1.763),.049,9);
        M.Rod(Gun,S(-.304,.587,1.786),S(-.321,.694,.541),.052,9);
        M.Rod(Grey,S(-.295,.587,1.746),S(-.287,-.547,.717),.033);
        M.Rod(Grey,S(-.313,.676,.853),S(.639,.662,.917),.021);
        M.Rod(Grey,S(.61,.674,1.313),S(.559,.794,1.363),.017,6);
        M.Press(Soot,S(.559,.826,1.394),P(.071,.139,.121),.027,.52);
        M.Press(Alloy,S(.519,.826,1.394),P(.019,.117,.094),.006,.51);
        M.Foil(D.Paint,S(-.276,.694,.551),S(.641,.696,.53),S(.671,.716,.933),S(-.239,.711,.798),.039,Y);
        M.Bar(Stripe,S(.67,.742,.844),S(-.261,.734,.651),.017,.063);
        M.Bar(Gun,S(-.129,.788,.447),S(.486,.788,.437),.104,.057);
        M.Press(Gun,S(1.389,.551,.833),P(.149,.311,.167),.036,.611);
        M.Bar(Ice,S(1.466,.433,.804),S(1.463,.684,.859),.039,.063);
        M.Block(Orange,S(1.386,.717,.833),P(.083,.029,.077));
        M.Rod(Carbon,S(1.071,.437,.391),S(1.573,.423,.484),.041);
        M.Rod(Gun,S(1.568,.489,.478),S(1.568,0,.459),.053);
        M.Rod(Gun,S(1.539,.461,.479),S(1.378,.781,.621),.041);
        for (double Side:{-1.,1.})
        {
            P Hub(Side*D.W,Sign*.704,D.R);
            for (double Depth:{-.146,.125})
            {
                const P In(Hub.X+Depth,Sign*.307,.478);
                const P End(Hub.X,Sign*.69,.379);
                M.Rod(Gun,In,End,.032);
                M.Rod(Steel,In-Z*.127,End-Z*.074,.026);
            }
            const P Lower=Hub-Y*Sign*.154;
            const P Upper=Hub+P(-Side*.129,-Sign*.316,.449);
            M.Rod(Steel,Lower,Upper,.037);
            for (int K=2;K<7;K++)
                M.Ring(Stripe,FMath::Lerp(Lower,Upper,K*.121),Upper-Lower,.056,.013,8,4);
            M.Bar(Soot,Hub+P(-.306,0,.446),Hub+P(.326,0,.461),.369,.066);
            for (double E:{-1.,1.}) M.Bar(Soot,Hub+P(E*.31,0,.453),Hub+P(E*.511,0,.281),.369,.062);
        }
    }
    M.Press(Soot,P(.519,0,1.793),P(.169,.927,.114),.027);
    for (int K=-5;K<=5;K++) M.Block(Ice,P(.609,.077*K,1.794),P(.019,.048,.052));
    D.Cabin(.634,.881,1.527,.091,.731);
    D.GlazedCabin(.636,.892,-.261);
    PickupLamps(D,M,-1.491,.48,.699,.387);
    Workshop(D,M,M,P(.14,0,1.889),.619,P(-.319,0,1.857),.733,P(-1.272,.324,.538));
    Tipper(D,false);
}
static void Dray(FDesign& D)
{
    FMesh& M=D.Add();
    FMesh& G=D.Add(Outside);
    const FFinish Enamel=D.Livery?D.Accent:Cream;
    const FFinish Oak(131,79,43,EMat::Matte);
    const double Hood=2.714;
    M.Press(Charcoal,P(-.227,0,.678),P(5.316,1.161,.406),.084,.491);
    for (int I:{0,2}) MachineAxle(M,D.Hub(I));
    M.Press(D.Paint,P(.979,0,1.399),P(1.226,1.847,1.036),.152,.489);
    M.Press(Enamel,P(.989,0,1.898),P(1.323,1.89,.107),.041,.541);
    M.Press(D.Paint,P(.901,0,2.729),P(1.374,1.868,.236),.111,.646);
    M.Press(Enamel,P(.899,0,2.802),P(1.214,1.719,.139),.069,.661);
    M.Loft(D.Paint,{{1.366,1.409,.874,.506},{1.661,1.418,.713,.476},
        {2.106,1.381,.634,.471},{2.577,1.338,.555,.432},{Hood,1.299,.443,.381}},.554,22);
    M.Press(Alloy,P(Hood,0,1.319),P(.137,1.044,.887),.053,.611);
    M.Press(Shadow,P(Hood+.063,0,1.317),P(.047,.926,.791),.021,.581);
    for (int K=-6;K<=6;K++)
    {
        const double Side=.067*K;
        const double HalfH=.361-.077*FMath::Square(K/6.);
        M.Rod(Bright,P(Hood+.091,Side,1.312-HalfH),P(Hood+.091,Side,1.321+HalfH),.016,6);
    }
    M.Rod(Enamel,P(2.784,0,1.514),P(2.816,0,1.514),.124,16);
    M.Rod(D.Paint,P(2.816,0,1.514),P(2.84,0,1.514),.091,9);
    M.Rod(Enamel,P(2.837,0,1.514),P(2.848,0,1.514),.054,5);
    M.Rod(Alloy,P(1.497,0,1.897),P(2.687,0,1.724),.024,9);
    M.Rod(Alloy,P(2.619,0,1.721),P(2.602,0,1.875),.027,10);
    M.Ring(Bright,P(2.594,0,1.911),X,.051,.013,14,5);
    M.Press(Bright,P(2.831,0,.677),P(.196,2.076,.216),.057,.462);
    M.Press(Soot,P(2.931,0,.681),P(.034,.587,.141),.016);
    M.Block(Gun,P(-2.713,0,1.066),P(.199,2.039,.204));
    M.Press(Soot,P(-2.657,0,.691),P(.204,1.987,.178),.066);
    M.Rod(Gun,P(-2.79,0,.621),P(-2.986,0,.621),.061);
    M.Ring(Grey,P(-2.985,0,.616),Z,.077,.026,12,5);
    auto Screen=[](double U,double V){
        const double Side=V*2.-1.;
        return P(1.602-.227*U-.093*FMath::Abs(Side),Side*(.874-.074*U),1.898+.787*U);};
    G.Surface(Glass,4,12,Screen,[](double,double V){return X+Y*(V-.5)+Z*.271;});
    D.WindshieldTrim(G,Screen);
    M.Rod(Enamel,Screen(0.,.5),Screen(1.,.5),.024,8);
    M.Press(D.Paint,P(.376,0,2.24),P(.143,1.742,.686),.068,.439);
    for (double Side:{-1.,1.})
    {
        auto S=[&](double Ax,double Wide,double Z0){return P(Ax,Wide*Side,Z0);};
        const P S0=Screen(0.,Side<0.?0.:1.),S1=Screen(1.,Side<0.?0.:1.);
        const P Back=S(.419,.873,1.894),Up=S(.432,.787,2.679);
        G.Quad(Glass,Back,S0,S1,Up,Y*Side);
        M.Bar(D.Paint,Back,Up,.153,.133);
        M.Bar(Enamel,S0,S1,.081,.074);
        M.Rod(Alloy,S(1.272,.882,1.901),S(1.133,.81,2.683),.017);
        M.Press(D.Paint,S(.89,.914,1.456),P(.917,.102,.821),.047,.441);
        M.Bar(Cream,S(.471,.966,1.837),S(1.293,.966,1.837),.041,.063);
        M.Rod(Bright,S(.576,.986,1.706),S(.753,.986,1.706),.019,9);
        M.Bar(Carbon,S(.401,.934,1.293),S(.401,.934,1.894),.029,.031);
        M.Rod(Gun,S(1.357,.891,2.163),S(1.303,1.163,2.336),.024);
        M.Rod(Gun,S(1.246,.859,2.316),S(1.303,1.163,2.336),.019);
        M.Rod(Alloy,S(1.329,1.173,2.39),S(1.276,1.173,2.39),.118,14);
        M.Rod(Bright,S(1.275,1.173,2.39),S(1.268,1.173,2.39),.106,14);
        M.Bar(Steel,S(-.867,.863,.699),S(1.184,.863,.699),.417,.097);
        M.Bar(Oak,S(-.866,.927,.769),S(1.107,.927,.769),.271,.054);
        M.Press(Gun,S(-.538,.719,.954),P(.89,.439,.341),.073,.566);
        for (double Ax:{-.833,-.203}) M.Block(Steel,S(Ax,.949,.926),P(.069,.031,.282));
        for (int K=0;K<6;K++)
        {
            const double Ax=1.713+.103*K;
            M.Bar(Soot,S(Ax,.699-.019*K,1.496),S(Ax+.11,.685-.019*K,1.731),.041,.04);
        }
        M.Bar(Alloy,S(1.764,.709,1.451),S(2.534,.574,1.411),.019,.019);
        M.Loft(Enamel,{{1.096,.927,.144,.106,.81*Side},{1.237,1.071,.214,.093,.83*Side},
            {1.566,1.214,.249,.129,.847*Side},{2.077,1.198,.251,.169,.849*Side},
            {2.479,1.082,.217,.241,.798*Side},{2.699,.944,.091,.113,.709*Side}},.741,16);
        M.Sphere(D.Paint,S(2.491,.758,1.319),P(.251,.181,.179),16);
        M.Rod(Bright,S(2.587,.758,1.319),S(2.746,.758,1.319),.161,16);
        M.Rod(Ice,S(2.745,.758,1.319),S(2.764,.758,1.319),.134,18);
        M.Rod(Orange,S(2.59,.694,.951),S(2.677,.694,.951),.069,12);
        M.Rod(Gun,S(2.239,.419,.636),S(2.851,.608,.677),.071);
        M.Block(Carbon,S(2.909,.741,.733),P(.119,.131,.347),FRotator(-7.,0.,0.));
        M.Rod(Enamel,S(1.419,.576,2.737),S(1.476,.576,2.742),.054);
        M.Rod(Orange,S(1.477,.576,2.739),S(1.484,.576,2.742),.043,10);
        M.Bar(Grey,S(-2.719,.817,1.013),S(-2.687,.817,.663),.091,.107);
        M.Block(Charcoal,S(-2.401,.833,.569),P(.063,.564,.731),FRotator(6.,0.,0.));
        M.Block(Enamel,S(-2.482,.834,.307),P(.023,.539,.077),FRotator(6.,0.,0.));
    }
    D.Cabin(.82,1.813,2.411,.837,1.549);
    D.GlazedCabin(.821,1.886,.403);
    Tipper(D,true);
    PickupLamps(D,M,-2.819,.764,.984,.409);
    Workshop(D,M,M,P(.901,0,2.867),.717,P(.359,0,2.797),.911,P(-2.492,.451,.631));
}
}

void FDesign::ValleyMachine()
{
    if (Is(TEXT("combine"))) Vale::Combine(*this);
    else if (Is(TEXT("hinge"))) Vale::Tractor(*this);
    else if (Is(TEXT("dray"))) Vale::Dray(*this);
    else Vale::OrchardCart(*this);
}
}
