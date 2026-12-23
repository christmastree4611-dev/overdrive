#include "VehicleFlightRig.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace Flight {
void Propeller(FDesign& D,P Hub,double Radius,int Count,bool Reverse)
{
    FMesh& P0=D.Add(Reverse?PropOther:Prop,Hub);
    P0.Rod(Gun,-X*Radius*.086,X*Radius*.086,.121*Radius,14);
    for (int J=0;J<Count;J++)
    {
        FQuat Q(X,Tau*J/Count);
        auto PointAt=[&](double T,double V)
        {
            return Q.RotateVector(P(.044*V*(1.-T),T*T*.063+V*(.071-.041*T),T)*Radius);
        };
        P0.Foil(Carbon,PointAt(.083,-1),PointAt(.083,1),PointAt(.93,1),PointAt(.93,-1),Radius*.024,X);
        P0.Foil(Amber,PointAt(.93,-1),PointAt(.93,1),PointAt(1,1),PointAt(1,-1),Radius*.026,X);
    }
}
static void Rotor(FDesign& D,P Hub,double Radius,int Count,bool Reverse=false)
{
    FMesh& M=D.Parts[0]->Mesh;
    M.Rod(Grey,Hub-Z*.51,Hub,.033*Radius,12);
    M.Rod(Gun,Hub-Z*.057,Hub+Z*.123,.059*Radius,14);
    FMesh& Main=D.Add(Reverse?CounterRotor:MainRotor,Hub);
    M.Ring(Alloy,Hub-Z*.127,Z,Radius*.067,.021,20,5);
    Main.Rod(Carbon,-Z*.074,Z*.141,Radius*.061,16);
    Main.Sphere(Gun,Z*.143,P(.074,.074,.021)*Radius,14);
    for (int J=0;J<Count;J++)
    {
        FQuat Q(Z,Tau*J/Count);
        auto Blade=[&](double T,double V){return Q.RotateVector(P(T,-T*T*.029+V*.035,.02*T)*Radius);};
        Main.Bar(Alloy,O,Blade(.18,0),Radius*.042,Radius*.012);
        Main.Rod(Gun,Blade(.043,0),Blade(.113,0),Radius*.024,10);
        Main.Rod(Alloy,Blade(.071,0)-Z*.167,Blade(.151,.437),.017,7);
        Main.Rod(Alloy,Blade(.076,0)+Z*.094,Blade(.151,-.41),.021,7);
        Main.Bar(Gun,Blade(.157,-1.),Blade(.157,1.),.047,.059);
        Main.Foil(Carbon,Blade(.131,-1),Blade(.131,1),Blade(.941,1),Blade(.941,-1),Radius*.009);
        Main.Foil(Amber,Blade(.941,-1),Blade(.941,1),Blade(1.,1),Blade(1.,-1),Radius*.011);
    }
}
void Wing(FDesign& D,P Root,double Span,double Chord,double Tip,double Sweep,double Dihedral,FFinish Skin,double Thickness,bool Stripe)
{
    FMesh& M=D.Parts[0]->Mesh;
    for (double Sign:{-1.,1.})
    {
        auto PointAt=[&](double T,double V,double Side)
        {
            double Length=Lerp(Chord,Tip,T);
            double Shape=FMath::Sqrt(FMath::Max(0.,V*(1.-V)))*(1.31-.761*V);
            double Height=Length*Thickness*Shape*Side;
            return P(Root.X+Sweep*T+Length*(.5-V),Sign*(Root.Y+Span*T),Root.Z+Dihedral*T+Height);
        };
        for (double Side:{-1.,1.})
        {
            auto Normal=[&](double,double){return Z*Side;};
            M.Surface(Skin,12,10,[&](double T,double V){return PointAt(T,V,Side);},Normal);
            M.Surface(Carbon,9,2,[&](double T,double V)
            {
                return PointAt(.051+.943*T,.734+.013*V,Side)+Z*.007*Side;
            },Normal);
            if (Stripe)
            {
                for (double Line:{.674,.831})
                    M.Surface(D.Accent,3,10,[&](double T,double V)
                    {
                        return PointAt(Line+.057*T,V,Side)+Z*.01*Side;
                    },Normal);
            }
            if (Side>0.&&!D.Is(TEXT("racer"))&&!D.Is(TEXT("speedliner"))&&(M.Entry||D.Is(TEXT("pylonprop"))))
            {
                // Project orthogonally to avoid skewing the number where a
                // swept wing tapers. Stay forward of the speed brake hinge.
                const double Station=.574;
                const double Mid=PointAt(Station,.282,1.).X;
                const double Reach=FMath::Min(Span*.128,Lerp(Chord,Tip,Station)*.167);
                RaceMark::Roundel(M,Z,Carbon,14,[&](double U,double V,double Lift){
                    const double T=Station+Sign*U*Reach/Span;
                    const double ChordT=Lerp(Chord,Tip,T);
                    const double Pos=.5-(Mid+V*Reach-Root.X-Sweep*T)/ChordT;
                    return PointAt(T,Pos,1.)+Z*(.019+Lift);
                });
            }
        }
        M.Surface(D.Trim,1,10,[&](double T,double V){return PointAt(1.,V,T*2.-1.);},[&](double,double){return Y*Sign;});
        P Edge=PointAt(1.,.354,0);
        M.Sphere(Sign>0?Ice:Scarlet,Edge,P(.127,.052,.043),10);
        P RootFlap=PointAt(.581,.931,0),TipFlap=PointAt(.96,.931,0);
        P Base=(RootFlap+TipFlap)*.5;
        FMesh& Control=D.Add(Sign<0?AileronL:AileronR,Base);
        Control.Foil(D.Trim,RootFlap-Base-X*Tip*.18,RootFlap-Base,TipFlap-Base,TipFlap-Base-X*Tip*.14,.033);
        if (D.Spec.Kind==EKind::Plane||D.Spec.Kind==EKind::Jet)
        {
            // The hinge follows the sweep and dihedral of this particular
            // wing. Its local +Y axis points to starboard on both halves.
            auto Top=[&](double U,double V){return PointAt(.311+.248*U,.477+.223*V,1.);};
            const P Hinge=Top(.5,0.);
            const P Direction=((Top(1.,0.)-Top(0.,0.))*Sign).GetSafeNormal();
            const FQuat Mount=FQuat::FindBetweenNormals(Y,Direction);
            FMesh& Panel=D.Add(SpeedBrake,Hinge,Mount);
            auto Local=[&](double U,double V){return Mount.UnrotateVector(Top(U,V)-Hinge+Z*.008);};
            Panel.Surface(D.Trim,5,4,Local,[](double,double){return Z;});
            Panel.Surface(D.Accent,5,2,[&](double U,double V){return Local(U,V)-Z*.007;},[](double,double){return -Z;});
            Panel.Bar(D.Paint,Local(0.,.94),Local(1.,.94),.027,.021);
        }
    }
}
void Tail(FDesign& D,P Foot,double Chord,double Span,double Height,bool Tee,bool Twin)
{
    FMesh& M=D.Parts[0]->Mesh;
    for (int I=0;I<(Twin?2:1);I++)
    {
        P Base=Foot+Y*(Twin?Span*(I?.647:-.647):0.);
        P Head=Base+Z*Height;
        M.Foil(D.Paint,Base-X*Chord*.371,Base+X*Chord*.653,Head-X*Chord*.081,Head-X*Chord*.487,Chord*.063,Y);
        M.Foil(D.Accent,Head-X*Chord*.479-Z*Height*.216,Head+X*Chord*.104-Z*Height*.216,
            Head-X*Chord*.046-Z*Height*.041,Head-X*Chord*.501-Z*Height*.041,Chord*.071,Y);
        if (M.Entry||D.Is(TEXT("pylonprop")))
        {
            for (double Sign:{-1.,1.})
                if (!Twin||(Sign>0.)==(I>0))
                    RaceMark::Fin(M,14,Base-X*Chord*.371,Base+X*Chord*.653,
                        Head-X*Chord*.081,Head-X*Chord*.487,Sign,Chord*.063);
        }
        FMesh& Control=D.Add(Rudder,Base-X*Chord*.35);
        Control.Foil(Carbon,-X*Chord*.163,O,Z*Height-X*Chord*.11,Z*Height-X*Chord*.188,Chord*.054,Y);
        M.Sphere(Scarlet,Head-X*Chord*.346,P(.069,.057,.064),10);
    }
    P Center=Foot+Z*(Tee?Height:.093);
    FMesh& Controls=D.Add(Elevator,Center-X*Chord*.292);
    for (double Sign:{-1.,1.})
    {
        P Outside=Center+P(-Chord*.161,Span*Sign,Height*.026);
        M.Foil(D.Paint,Center-X*Chord*.301,Center+X*Chord*.531,Outside+X*Chord*.176,Outside-X*Chord*.147,.058);
        Controls.Foil(Carbon,-X*Chord*.094,O,P(-.019,Span*.973*Sign,Height*.026),P(-Chord*.138,Span*.973*Sign,Height*.026),.049);
    }
}
static void AircraftTire(FDesign& D,int Index,P Hub,double Radius)
{
    FMesh& Tire=D.Add(static_cast<EChannel>(GearWheelL+Index),Hub);
    const int Count=Radius>.351?22:17;
    // Rounded shoulder, circumferential grooves, rim and asymmetric valve mark.
    auto Circle=[&](double T,double Reach,double Width){
        return P(FMath::Cos(T*Tau)*Reach,Width,FMath::Sin(T*Tau)*Reach)*Radius;
    };
    for (double S:{-1.,1.})
    {
        auto Point=[&](double U,double V){
            const double Arc=V*Half*.723;
            const double Width=.317*Super(FMath::Sin(Arc),.719);
            const double Reach=.706+.298*Super(FMath::Cos(Arc),.769);
            return Circle(U,Reach,S*Width);
        };
        Tire.Surface(Rubber,Count,8,Point,[&](double U,double V){
            return Circle(U,FMath::Cos(V*Half*.723),S*FMath::Sin(V*Half*.723));});
        Tire.Ring(Charcoal,Y*(S*.091*Radius),Y,Radius*.989,Radius*.018,Count,5);
        const P Side=Y*(Radius*S);
        Tire.Rod(Grey,Side*.189,Side*.282,Radius*.547,Count);
        Tire.Rod(Alloy,Side*.266,Side*.336,Radius*.391,Count);
        Tire.Rod(Gun,Side*.324,Side*.391,Radius*.219,12);
        for (int J=0;J<6;J++)
        {
            const P Bolt=Circle(J/6.,.319,S*.327);
            Tire.Rod(J?Gun:Bright,Bolt,Bolt+Side*.061,Radius*.063,6);
        }
    }
    Tire.Rod(Gun,Y*(Radius*-.301),Y*(Radius*.301),Radius*.503,Count);
}
FMesh& GearLeg(FDesign& D,int Index,P Pivot,P Hub,P Stowed,double Radius,bool Steers)
{
    D.GearRig.Mount(Index,Pivot,Hub,Stowed,D.R/Radius,Steers);
    AircraftTire(D,Index,Hub,Radius);
    return D.Add(static_cast<EChannel>(GearLegL+Index),Pivot);
}
void Landing(FDesign& D,double Center,double MainX,double Width,double NoseX,double Wheel,bool Tandem)
{
    for (int Index=0;Index<3;Index++)
    {
        const double Side=Index?1.:-1.;
        const bool Nose=Index==2;
        const bool Truck=Tandem&&!Nose;
        const double R=Wheel*(Nose?.787:1.);
        const P Hub(Nose?NoseX:MainX,Nose?0.:Side*Width,R);
        const P Pivot(Nose?NoseX-.467*R:MainX+.184*R,Nose?0.:Side*Width*.547,Center);
        const P Stowed(Nose?NoseX-Center:MainX-Center*.949,Nose?0.:Side*Width*.131,Center-.064);
        D.GearRig.Mount(Index,Pivot,Hub,Stowed,D.R/R,Nose);
        FMesh& Strut=D.Add(static_cast<EChannel>(GearLegL+Index),Pivot);
        const P End=Hub-Pivot;
        const double Thick=R*(Nose?.209:.187);
        Strut.Rod(Grey,O,End,Thick,12);
        Strut.Rod(Alloy,End*.669,End,Thick*1.271,12);
        Strut.Rod(Gun,End*.639,End*.719,Thick*1.461,12);
        Strut.Rod(Alloy,O,End*.161,Thick*1.419);
        const P Pin(-R*.627,0,-R*.024);
        Strut.Rod(Gun,Pin,End*.843,Thick*.556);
        Strut.Rod(Alloy,Pin,FMath::Lerp(Pin,End,.391),Thick*.729);
        for (double Sign:{-1.,1.})
        {
            const P Outer=Y*(Sign*.427*R);
            const P Joint=End+Outer-X*.289*R+Z*.489*R;
            Strut.Rod(Gun,End+Outer,Joint,Thick*.617);
            Strut.Rod(Alloy,Joint,End*.714,Thick*.511);
            Strut.Rod(Grey,Joint-Y*R*.116,Joint+Y*R*.116,Thick*.627);
        }
        if (Truck)
        {
            Strut.Bar(Gun,End-X*R*1.107,End+X*R*1.107,R*.382,R*.426);
            for (double Sign:{-1.,1.})
            {
                const P Axle=End+X*R*(Sign*1.107);
                Strut.Rod(Grey,Axle-Y*R*.444,Axle+Y*R*.444,Thick*.863);
                AircraftTire(D,Index,Hub+X*R*(Sign*1.107),R);
            }
        }
        else
        {
            Strut.Rod(Grey,End-Y*R*.481,End+Y*R*.481,Thick*.717);
            AircraftTire(D,Index,Hub,R);
        }
        // Pump hose and body-coloured door move with the rigid leg.
        const P Offset=Nose?Y*R*.381:-Y*(Side*R*.403);
        const P Centerline=End*.646+Offset;
        Strut.Rod(Carbon,End*.291+Offset*.261,Centerline,.039*R,6);
        Strut.Rod(Carbon,Centerline,End+Offset,.039*R,6);
        const P Upper=End*.21-Offset,Lower=End*.702-Offset;
        Strut.Foil(D.Paint,Upper-X*.797*R,Upper+X*.489*R,Lower+X*.392*R,Lower-X*.487*R,.093*R,Y);
        Strut.Rod(Grey,Lower,Lower+Offset,.071*R);
        Strut.Rod(Grey,Upper,Upper+Offset,.071*R);
        if (Nose)
        {
            const P Lamp=End*.487+X*.196*R;
            Strut.Rod(Gun,Lamp-X*.239*R,Lamp+X*.131*R,R*.239,12);
            Strut.Rod(Ice,Lamp+X*.124*R,Lamp+X*.169*R,R*.171,12);
        }
    }
}
void Canopy(FDesign& D,P Center,double Length,double Width,double Rise,bool TwoSeats)
{
    FMesh& Wind=D.Add(Outside);
    FMesh& M=D.Parts[0]->Mesh;
    auto Pane=[&](double T,double U)
    {
        double S=U*2.-1.;
        double Envelope=FMath::Pow(FMath::Max(.0,1.-S*S),.481);
        double Shape=FMath::Pow(FMath::Max(.0,FMath::Sin(T*Half)),.636);
        return Center+P(Length*(T-.5),S*Width*(.574+.426*Shape),Rise*Envelope*Shape-.066);
    };
    Wind.Surface(Glass,20,14,Pane,[](double,double){return Z;});
    for (double T:{.231,.667})
    {
        M.Surface(Carbon,2,14,[&](double V,double U){return Pane(T+.019*V,U)+Z*.011;},[](double,double){return Z;});
    }
    for (double Side:{0.,1.})
    {
        for (int I=0;I<8;I++) M.Rod(Gun,Pane(I*.125,Side),Pane((I+1)*.125,Side),.023);
    }
    D.Cabin(Width,Center.Z+.087,Center.Z+Rise*.609,Center.X,Center.X+.721,!TwoSeats);
    D.GlazedCabin(Width,Center.Z-.046,Center.X-Length*.391,!TwoSeats);
}

static void AgriculturalTrim(FDesign& D,double Center,double Root,double Beam)
{
    FMesh& M=D.Parts[0]->Mesh;
    const double Long=D.A,Span=D.B;
    const FFinish Trim=D.Livery?D.Accent:FFinish(25,69,64);
    const FFinish Copper(163,95,46,EMat::Metal);
    const P Tank(-Long*.336,0,Center+.347);
    const P Nose(Long*.934,0,Center);
    // Saddled tank is carried on a dark subframe immediately behind the canopy.
    M.Loft(Trim,{{-2.211,1.397,.217,.106},{-1.861,1.379,.441,.243},
        {-.997,1.396,.536,.289},{-.811,1.401,.441,.167}},.489,18);
    M.Press(FFinish(245,237,204),Tank,P(1.053,.854,.793),.157,.547);
    M.Rod(Trim,Tank+Z*.369,Tank+Z*.463,.177,14);
    M.Rod(Alloy,Tank+Z*.461,Tank+Z*.481,.153,14);
    for (double Sign:{-1.,1.})
    {
        const P Strap=Tank+X*(Sign*.331);
        M.Press(Trim,Strap,P(.091,.882,.823),.039,.51);
        const P Meter=Tank+Y*(Sign*.439);
        M.Press(Gun,Meter,P(.149,.046,.561),.013);
        for (int K=0;K<7;K++)
            M.Block(K<5?Amber:Grey,Meter+P(0,Sign*.029,-.208+.068*K),P(.101,.021,.048));
        const P Hose=Tank+P(.261,Sign*.449,-.223);
        M.Rod(Copper,Hose,Hose-P(.012,0,.263),.037,8);
        M.Rod(Charcoal,Hose-P(.012,0,.263),P(.119,Sign*.531,Root-.229),.043);
    }
    M.Loft(Trim,{{2.066,Center,.478,.477},{2.383,Center,.502,.519},
        {3.221,Center,.471,.471},{3.611,Center,.463,.466},{3.783,Center,.419,.433}},.861,24);
    M.Loft(D.Paint,{{2.348,Center,.511,.529},{3.186,Center,.49,.501},
        {3.409,Center,.473,.481}},.841,24);
    M.Ring(Gun,Nose-X*.11,X,.411,.069,24,7);
    M.Rod(Shadow,Nose-X*.119,Nose-X*.032,.361,22);
    for (int K=0;K<12;K++)
    {
        const P Axis=FQuat(X,Tau*K/12.).RotateVector(Z);
        M.Bar(Grey,Nose-X*.052+Axis*.123,Nose-X*.044+Axis*.397,.044,.027);
    }
    M.Ring(Alloy,Nose-X*.047,X,.201,.027,18,5);
    const P TankRear(-2.331,0,Center+.263);
    M.Rod(Carbon,TankRear,TankRear+P(-.173,0,.613),.021);
    M.Rod(Alloy,TankRear+P(-.173,0,.61),P(-3.589,0,D.H-.121),.006,4);
    M.Rod(Grey,P(Long*.029,-Span*.819,Root-.231),P(Long*.029,Span*.819,Root-.231),.041);
    for (double Side:{-1.,1.})
    {
        auto V=[&](double Ax,double Out,double Up){return P(Ax,Side*Out,Up);};
        CropNozzle(M,Side,V(Long*.029,3.214,Root-.231));
        for (int K=1;K<=8;K++)
        {
            const P At=V(Long*.029,K*Span*.097,Root-.231);
            M.Rod(Trim,At,At-X*.113-Z*.073,.051,9);
            M.Rod(Amber,At-X*.11-Z*.069,At-X*.166-Z*.093,.044,9);
            if (K%2==1) M.Bar(Gun,At,V(.297,K*Span*.097,Root+.049*K),.051,.069);
        }
        M.Bar(Trim,V(1.876,Beam*.973,Center+.246),V(2.171,Beam*.843,Center+.217),.129,.183);
        for (int K=0;K<5;K++)
        {
            const auto Tip=V(2.614+.121*K,.501-.003*K,Center+.179);
            M.Bar(Charcoal,Tip,Tip-X*.061-Z*.213,.054,.061);
        }
        M.Rod(Copper,V(2.711,.341,.901),V(2.671,.437,.757),.087);
        M.Tube(Gun,V(2.671,.437,.757),V(2.117,.494,.64),.085,.093,10);
        M.Rod(Shadow,V(2.126,.494,.641),V(2.111,.494,.639),.079,10);
        M.Bar(Trim,V(-3.334,.153,Center+.031),V(-1.026,.489,Center-.021),.031,.14);
        M.Bar(White,V(-3.334,.17,Center+.046),V(-1.026,.509,Center+.016),.019,.045);
        M.Bar(Trim,V(-1.026,.489,Center-.021),V(1.311,.499,Center-.069),.027,.16);
        M.Bar(White,V(-1.026,.508,Center+.016),V(1.311,.516,Center-.034),.017,.044);
        HistoricGrid::Number(M,V(.336,.526,Center+.119),Y*Side,Z,.196,27,Trim);
        const P Eye=V(1.943,.431,Center-.076);
        M.Tube(Trim,Eye-X*.237,Eye,.137,.114,10);
        M.Rod(Ice,Eye,Eye+X*.014,.093,12);
        const P Rack=V(-.74,.414,Center-.146);
        M.Bar(Trim,Rack,Rack+P(-.214,.277*Side,-.397),.047,.054);
        M.Bar(Grey,Rack+P(-.426,.287*Side,-.394),Rack+P(.137,.287*Side,-.394),.141,.054);
        const P Tip=V(.206,Span,Root+.047*Span);
        M.Foil(Trim,Tip-X*.479,Tip+X*.251,Tip+P(.196,Side*.037,.191),
            Tip+P(-.389,Side*.047,.201),.024,Y);
        M.Rod(Side<0.?Scarlet:Ice,Tip+P(-.389,Side*.05,.201),Tip+P(.064,Side*.05,.195),.027);
    }
}

static void LightPlane(FDesign& D)
{
    FMesh& M=D.Parts[0]->Mesh;
    double A=D.A,B=D.B,H=D.H;
    const bool Bi=D.Is(TEXT("biplane")),Agricultural=D.Is(TEXT("crop")),Float=D.Is(TEXT("floatplane"));
    const bool Sail=D.Is(TEXT("sailplane")),Bush=D.Is(TEXT("bush")),Race=D.Is(TEXT("pylonprop"));
    double Center=Float?H*.477:Sail?.727:H*.401;
    double Beam=Float||Bush?.601:Bi?.449:Sail?.359:Race?.381:.483;
    double Root=Center+(Float||Bush?.419:Sail?.018:Bi?-.299:-.202);
    M.Loft(D.Paint,{{-A,Center+.163,.069,.078},{-A*.704,Center+.076,Beam*.41,Beam*.484},
        {-A*.247,Center,Beam*.986,Beam*1.031},{A*.316,Center,Beam,Beam*1.061},
        {A*.789,Center,Beam*.939,Beam*.946},{A*.926,Center,Beam*(Sail?.281:.692),Beam*(Sail?.284:.719)},
        {A*.983,Center,Beam*.11,Beam*.117}},Float||Bush?.591:.949,20);
    Wing(D,P(A*.099,0,Root),B,A*(Sail?.348:.609),A*(Sail?.082:Bi?.427:.289),
        A*(Race?-.171:Bi?-.027:Sail?-.126:-.047),B*(Bi?.014:Sail?.064:.048),D.Paint,.089,!Sail);
    if (Bi)
    {
        Wing(D,P(A*.139,0,Center+1.129),B*.991,A*.633,A*.442,-.079,.033,D.Accent,.083,true);
        for (double Side:{-1.,1.})
        {
            for (double T:{.277,.768})
            {
                P Point(A*.093,B*T*Side,Root+.072);
                M.Rod(Carbon,Point-X*.41,Point-X*.449+Z*1.392,.034);
                M.Rod(Carbon,Point+X*.381,Point+X*.426+Z*1.392,.034);
                M.Rod(Alloy,Point+X*.381,Point-X*.449+Z*1.392,.009);
            }
            M.Rod(Gun,P(0,B*.317*Side,Root+.079),P(.092,B*.756*Side,Center+1.139),.013);
        }
    }
    if (Agricultural) AgriculturalTrim(D,Center,Root,Beam);
    if (Float||Bush)
    {
        for (double Side:{-1.,1.})
        {
            M.Rod(Grey,P(.116,Side*.399,Center-.306),P(A*.191,B*.627*Side,Root+.103),.029);
            M.Rod(Alloy,P(-.721,Side*.411,Center-.299),P(-A*.076,B*.629*Side,Root+.102),.029);
            if (Float)
            {
                M.Loft(D.Accent,{{-A*.783,.117,.103,.108,Side*1.173},{-A*.394,.035,.239,.226,Side*1.173},
                    {A*.551,.032,.267,.257,Side*1.173},{A*.887,.214,.102,.118,Side*1.173}},.677,14);
                M.Loft(Carbon,{{-A*.771,.073,.097,.071,Side*1.173},{-A*.394,-.1,.223,.149,Side*1.173},
                    {A*.551,-.121,.243,.161,Side*1.173},{A*.858,.136,.093,.066,Side*1.173}},.693,14);
                for (double T:{-.364,.404})
                {
                    M.Rod(Grey,P(T*A,Side*.296,Center-.089),P(T*A,Side*1.174,.177),.041);
                    M.Rod(Grey,P(T*A,0,.176),P(T*A,Side*1.174,.173),.037);
                    M.Rod(Alloy,P(T*A,Side*.379,Center-.129),P(T*A,-Side*1.174,.178),.016);
                }
            }
        }
    }
    Tail(D,P(-A*.843,0,Center+.161),A*.449,B*(Sail?.243:.359),H-Center-.193,Sail);
    Canopy(D,P(A*(Bi?-.187:Float?.074:Bush?.104:.064),0,Center+Beam*.726),A*(Bi?.37:.629),Beam*.966,Beam*(Float||Bush?1.483:1.171),Float||Bush);
    if (!Sail)
    {
        P Hub(A*.934,0,Center);
        if (!Agricultural) M.Tube(Carbon,Hub-X*.369,Hub,Beam*.997,Beam*.779,18);
        M.Tube(D.Accent,Hub,Hub+X*.296,.206,.037,18);
        Propeller(D,Hub,Center*.912,Race?4:Bi?2:3);
    }
    if (!Float) Landing(D,Center,-D.W*.426,B*(Sail?.087:.241),D.W,D.R);
}

static void Gyro(FDesign& D)
{
    FMesh& M=D.Parts[0]->Mesh;
    double A=D.A,B=D.B,H=D.H;
    M.Rod(Gun,P(-A,0,.686),P(A*.889,0,.563),.081);
    M.Loft(D.Paint,{{-.317,.793,.219,.249},{.326,.823,.448,.37},{A*.728,.792,.393,.291},{A*.961,.751,.141,.11}},.736,16);
    M.Rod(Grey,P(.121,0,.861),P(-.324,0,H-.071),.064,10);
    Rotor(D,P(-.324,0,H-.129),B,2);
    M.Rod(Carbon,P(-.642,0,1.389),P(.046,0,1.389),.192,14);
    Propeller(D,P(-.707,0,1.397),.789,3,true);
    Tail(D,P(-A*.826,0,.717),.761,1.047,.988,false,true);
    Landing(D,.771,-.182,.783,A*.681,.199);
    Rider(D.Add(Occupant),D.Paint,P(.629,0,1.116),P(.747,0,1.657),P(1.016,.219,1.209),P(1.199,.201,.891));
    D.Eye=P(.864,0,1.686);
}

// Closed section rings with a cut-out windscreen. Skin and windows share
// stations and seam positions, so the pilot doesn't sit in a solid nose cone.
struct FCabinRing
{
    double Axial,Mid,Beam,Height,Upper=0.,Lower=0.;
    P At(double Angle,double Side,double Shape,double Offset=0.) const
    {
        return P(Axial,Side*(Beam+Offset)*Super(FMath::Sin(Angle),Shape),
            Mid+(Height+Offset)*Super(FMath::Cos(Angle),Shape));
    }
};
static void FlightDeck(FDesign& D,FMesh& Screen,std::initializer_list<FCabinRing> Stations,
    double Shape,int FirstPane,int LastPane,bool Rotary)
{
    FMesh& BodyMesh=D.Parts[0]->Mesh;
    const auto* Profile=Stations.begin();
    const int Count=int(Stations.size());
    const auto& TailRing=Profile[0];
    const auto& NoseRing=Profile[Count-1];
    BodyMesh.Cap(D.Paint,P(TailRing.Axial,0,TailRing.Mid),Y,Z,TailRing.Beam,TailRing.Height,28,-X,Shape);
    BodyMesh.Cap(D.Paint,P(NoseRing.Axial,0,NoseRing.Mid),Y,Z,NoseRing.Beam,NoseRing.Height,28,X,Shape);
    for (double Side:{-1.,1.})
    {
        const double Gasket=Rotary?.026:.022;
        auto Normal=[&](double Phase){
            return P(.123,Side*FMath::Sin(Phase),FMath::Cos(Phase));};
        for (int I=1;I<Count;I++)
        {
            const FCabinRing& Back=Profile[I-1];
            const FCabinRing& Fore=Profile[I];
            const bool Cabin=I>FirstPane&&I<=LastPane;
            auto Sheet=[&](FMesh& Skin,FFinish Mat,double Lo,double Hi,double Lo2,double Hi2,int Steps)
            {
                if (Hi-Lo<.0001&&Hi2-Lo2<.0001) return;
                auto Position=[&](double U,double V){
                    return FMath::Lerp(Back.At(Lerp(Lo,Hi,V),Side,Shape),Fore.At(Lerp(Lo2,Hi2,V),Side,Shape),U);
                };
                Skin.Surface(Mat,1,Steps,Position,[&](double U,double V){
                    return Normal(Lerp(Lerp(Lo,Hi,V),Lerp(Lo2,Hi2,V),U));});
            };
            if (!Cabin)
            {
                Sheet(BodyMesh,D.Paint,0.,Half,0.,Half,18);
                continue;
            }
            Sheet(Screen,D.Paint,0.,Back.Upper,0.,Fore.Upper,6);
            Sheet(Screen,Glass,Back.Upper,Back.Lower,Fore.Upper,Fore.Lower,11);
            Sheet(BodyMesh,D.Paint,Back.Lower,Half,Fore.Lower,Half,13);
            // Gaskets cover material joins, including the central windscreen post.
            for (int K=0;K<2;K++)
            {
                const double U=K?Back.Lower:Back.Upper,V=K?Fore.Lower:Fore.Upper;
                if (Side<0.&&U<.001&&V<.001) continue;
                Screen.Rod(K?D.Trim:Carbon,Back.At(U,Side,Shape),Fore.At(V,Side,Shape),Gasket,7);
            }
            auto Pillar=[&](const FCabinRing& Station,double Width){
                for (int J=0;J<7;J++)
                {
                    auto Edge=[&](double V){return Station.At(Lerp(Station.Upper,Station.Lower,V),Side,Shape,.004);};
                    Screen.Rod(Carbon,Edge(J/7.),Edge((J+1.)/7.),Width,7);
                }};
            if (I==FirstPane+1) Pillar(Back,Gasket*1.86);
            if (I==LastPane||I==FirstPane+1||I==FirstPane+3)
                Pillar(Fore,Gasket*(I==LastPane?1.779:1.221));
        }
    }
}

static void Turbofan(FDesign& D,P Face,double Radius,double Length,bool Left)
{
    FMesh& Hull=D.Parts[0]->Mesh;
    FMesh& Fan=D.Add(Left?PropOther:Prop,Face+X*.041);
    Hull.Ring(Gun,Face+X*.021,X,Radius*.914,Radius*.071,24,6);
    for (int K=0;K<19;K++)
    {
        const double Dir=Left?-1.:1.;
        FQuat Frame(X,Tau*K/19.);
        auto Edge=[&](double Reach,double Chord){
            return Frame.RotateVector(P(.071*Chord+.026*Reach,Dir*(Reach*Reach*.131+Chord*.213),Reach)*Radius);
        };
        Fan.Foil(Grey,Edge(.177,-.4),Edge(.177,.461),Edge(.866,.412),Edge(.889,-.561),.016,X);
        Fan.Bar(Alloy,Edge(.197,.467)+X*.013,Edge(.869,.421)+X*.013,Radius*.013,Radius*.018);
    }
    Fan.Tube(Carbon,O,X*(Radius*.329),Radius*.249,Radius*.054,18);
    Fan.Ring(White,X*(Radius*.231),X,Radius*.115,Radius*.011,14,5);
    Fan.Rod(White,X*(Radius*.231)+Y*.1*Radius,X*(Radius*.33),Radius*.014,6);
    const P Outlet=Face-X*(Length*1.059);
    Hull.Rod(Gun,Outlet,Outlet-X*.027,Radius*.491,18);
    Hull.Ring(Alloy,Outlet-X*.032,X,Radius*.438,Radius*.077,20,6);
    Hull.Rod(Shadow,Outlet-X*.029,Outlet-X*.048,Radius*.392,18);
    Hull.Tube(Grey,Outlet-X*.039,Outlet-X*(Radius*.487),Radius*.273,.019,16);
}

static void Transport(FDesign& D)
{
    FMesh& M=D.Parts[0]->Mesh;
    FMesh& Screen=D.Add(Outside);
    const double A=D.A,B=D.B,H=D.H;
    const bool Cargo=D.Is(TEXT("cargo")),Private=D.Is(TEXT("business"));
    const bool Sea=D.Is(TEXT("flyingboat")),Regional=D.Is(TEXT("regional"));
    const bool Prop=Cargo||Sea||Regional;
    const double Mid=H*(Private?.416:Sea?.289:.361);
    const double Radius=H*(Cargo?.219:Sea?.169:Private?.186:.201);
    double WingZ=Mid+Radius*(Prop?.846:-.462);

    FlightDeck(D,Screen,{
        {-A+.093,Mid+Radius*.439,.174,.233},
        {-A*.819,Mid+Radius*.236,Radius*.611,Radius*.466},
        {-A*.563,Mid,Radius*.947,Radius*.876},
        {-A*.297,Mid,Radius,Radius},{A*.513,Mid,Radius,Radius},
        {A*.641,Mid,Radius*.966,Radius*.987,.707,1.174},
        {A*.691,Mid,Radius*.941,Radius*.979,.623,1.211},
        {A*.739,Mid-.018,Radius*.907,Radius*.953,.519,1.207},
        {A*.779,Mid-.041,Radius*.859,Radius*.924,0.,1.172},
        {A*.823,Mid-.066,Radius*.803,Radius*.714,0.,.938},
        {A*.864,Mid-.096,Radius*.721,Radius*.647},
        {A*.917,Mid-.123,Radius*.591,Radius*.529},
        {A*.969,Mid-.134,Radius*.363,Radius*.341},
        {A*.991,Mid-.133,Radius*.189,Radius*.203},
        {A,Mid-.124,.044,.049}},.937,5,9,false);
    const double Cockpit=A*.723;
    const double EyeZ=Mid+Radius*.921-.207;
    const double Sill=Mid+Radius*.346;
    D.Cabin(Radius*.666,Sill,EyeZ,Cockpit,Cockpit+FMath::Min(.897,Radius*.737));
    D.GlazedCabin(Radius*.657,Sill,A*.632);
    // Rear bulkhead, oxygen stowage and tinted overhead with panel lighting.
    M.Press(Charcoal,P(A*.625,0,Mid+Radius*.437),P(.097,Radius*1.173,Radius*.819),.021);
    Screen.Press(Carbon,P(Cockpit-.19,0,EyeZ+.174),P(.626,Radius*.341,.082),.019);
    for (double Sign:{-1.,1.})
    {
        const P Position(A*.633,Radius*Sign*.434,Sill+.077);
        M.Press(Grey,Position,P(.126,.171,.306),.039);
        M.Block(Red,Position+X*.068,P(.027,.099,.084));
        for (int K=0;K<5;K++)
            Screen.Block(K==2?Orange:Grey,P(Cockpit-.367+.071*K,Radius*Sign*.089,EyeZ+.129),P(.047,.063,.017));
    }
    M.Rod(Scarlet,P(-A*.173,0,Mid+Radius-.061),P(-A*.173,0,Mid+Radius+.109),.068,10);
    M.Foil(Carbon,P(-A*.316,0,Mid+Radius-.043),P(-A*.271,0,Mid+Radius-.041),
        P(-A*.309,0,Mid+Radius+.214),P(-A*.332,0,Mid+Radius+.214),.047,Y);
    M.Foil(D.Paint,P(A*.239,0,Mid+Radius-.041),P(A*.281,0,Mid+Radius-.041),
        P(A*.249,0,Mid+Radius+.139),P(A*.221,0,Mid+Radius+.141),.031,Y);
    if (Sea)
    {
        M.Loft(Carbon,{{-A*.924,1.524,.104,.139},{-A*.651,.556,.424,.242},{-A*.363,.163,Radius*.786,.423},
            {A*.423,.146,Radius*.837,.444},{A*.771,.446,Radius*.557,.389},{A*.983,1.219,.161,.154}},.691,18);
        M.Loft(D.Accent,{{-A*.924,1.653,.121,.196},{-A*.668,1.007,.443,.491},{-A*.41,.657,Radius*.753,.336},
            {A*.461,.654,Radius*.841,.311},{A*.776,.81,Radius*.619,.311},{A*.957,1.124,.193,.199}},.61);
    }
    for (double Sign:{-1.,1.})
    {
        const FFinish Ink=D.Livery?D.Accent:Cargo?Carbon:Sea?White:Private?Gold:White;
        const FFinish Dark=Cargo?Gun:FFinish(30,51,76);
        auto Stripe=[&](FFinish Tone,double Gap,double Width,double Lift)
        {
            auto Point=[&](double U,double V){
                const double T=Lerp(-.796,.561,U);
                const double R=Radius*(1.-.054*Ease((-.274-T)/.306)-.304*Ease((-.56-T)/.271));
                const double Z0=Gap+V*Width+.183*Ease((-.251-T)/.431);
                const double Shift=Z0*Radius;
                const double Side=R*FMath::Pow(FMath::Max(.001,1.-FMath::Pow(FMath::Abs(Shift/R),2.135)),.468);
                return P(A*T,Sign*(Side+Lift),Mid+Shift+.204*Radius*Ease((-.545-T)/.271));
            };
            M.Surface(Tone,42,3,Point,[&](double,double){return Y*Sign;});
        };
        Stripe(Ink,-.056,.151,.028);
        Stripe(Dark,-.131,.047,.033);
        if (Private) Stripe(White,.112,.069,.032);
        const double TipChord=A*.121;
        const P WingEdge(A*(.077-(Private?.483:Prop?.081:.413)),Sign*B,
            WingZ+B*(Prop?.021:.109));
        if (!Prop)
        {
            const double Rise=B*(Private?.089:.128);
            const P Cap=WingEdge+P(-TipChord*.362,Sign*.269,Rise);
            M.Foil(D.Paint,WingEdge-X*(TipChord*.439),WingEdge+X*(TipChord*.409),
                Cap+X*(TipChord*.152),Cap-X*(TipChord*.187),.061,Y);
            M.Foil(Ink,FMath::Lerp(WingEdge-X*(TipChord*.439),Cap-X*(TipChord*.187),.771),
                FMath::Lerp(WingEdge+X*(TipChord*.409),Cap+X*(TipChord*.152),.771),
                Cap+X*(TipChord*.152),Cap-X*(TipChord*.187),.068,Y);
            M.Sphere(Sign>0.?FFinish(39,255,181,EMat::Lamp):Scarlet,Cap,P(.114,.061,.063),10);
        }
        const P Spot(A*.852,Sign*Radius*.613,Mid+Radius*.277);
        M.Press(Carbon,Spot,P(.133,.23,.087),.027);
        M.Press(Ice,Spot+X*.077,P(.037,.167,.057),.019);
        // Fixed fairings below the trailing edge carry the flap mechanisms.
        for (double T:{.234,.394,.556,.694})
        {
            const double Chord=A*Lerp(Cargo?.533:.487,.121,T);
            const double At=WingEdge.X*T+.077*A*(1.-T)-Chord*.339;
            const double Width=Chord*.044;
            const double Mount=WingZ+B*T*(Prop?.021:.109)-Chord*.044;
            M.Loft(Ink,{{At-Chord*.264,Mount,Width*.161,.019,Sign*B*T},
                {At-Chord*.104,Mount,Width*.789,Width*.727,Sign*B*T},
                {At+Chord*.079,Mount,Width,Width*.693,Sign*B*T},
                {At+Chord*.193,Mount,Width*.23,.016,Sign*B*T}},.891,12);
        }
        const P Badge(-A*.897,Sign*A*.0119,Mid+Radius*.39+(H-Mid-Radius*.437)*.587);
        M.Foil(Ink,Badge-X*(A*.026),Badge+X*(A*.049),Badge+P(-A*.036,0,H*.156),
            Badge+P(-A*.047,0,H*.156),.027,Y);
        M.Rod(White,Badge+P(-A*.021,0,H*.037),Badge+P(A*.033,0,H*.031),.036,8);
        int Windows=Cargo?4:Private?5:Sea?7:Regional?11:19;
        for (int I=0;I<Windows;I++)
        {
            const double T=Lerp(-.419,.492,double(I)/(Windows-1));
            P Location(A*T,Sign*Radius*.986,Mid+Radius*.227);
            const double Size=Private?.334:Sea?.244:.291;
            M.Press(Dark,Location,P(Size,.094,Size*1.191),.024,.631);
            M.Press(Glass,Location+Y*(.045*Sign),P(Size*.796,.039,Size*.983),.021,.64);
            M.Block(FFinish(138,183,208,EMat::Metal),Location+P(0,.067*Sign,Size*.164),P(Size*.623,.013,.023));
        }
        if (Cargo)
        {
            M.Block(Gun,P(-A*.667,Sign*Radius*.821,Mid+.037),P(.821,.124,.881),FRotator(13,0,0));
            M.Press(Carbon,P(-A*.083,Sign*Radius*.949,Mid-Radius*.483),P(A*.818,.539,.696));
        }
        else
        {
            for (double T:{-.463,.549})
            {
                P Door(T*A,Sign*Radius*.991,Mid);
                M.Press(Grey,Door,P(.549,.093,Radius*1.16));
                M.Press(D.Paint,Door+Y*Sign*.039,P(.518,.089,Radius*1.123));
                M.Press(Glass,Door+Y*Sign*.101+Z*Radius*.261,P(.201,.047,.217));
                M.Press(Gun,Door+P(.043,Sign*.084,-Radius*.161),P(.243,.061,.051),.011);
                M.Block(Red,Door+P(-.066,Sign*.093,-Radius*.039),P(.073,.023,.041));
                M.Block(White,Door+P(-.093,Sign*.103,-Radius*.161),P(.134,.023,.013));
            }
        }
        if (Sea)
        {
            P Float(A*.064,Sign*B*.764,.116);
            M.Sphere(D.Accent,Float,P(1.457,.211,.319),16,FRotator(3,0,0));
            M.Rod(Grey,Float+X*.461,Float+Z*(WingZ+.124),.077);
            M.Rod(Alloy,Float-X*.517,Float+Z*(WingZ+.107),.059);
        }
    }
    Wing(D,P(A*.077,0,WingZ),B,A*(Cargo?.533:.487),A*.121,-A*(Private?.483:Prop?.081:.413),
        B*(Prop?.021:.109),D.Paint,.117,false);
    Tail(D,P(-A*.853,0,Mid+Radius*.393),A*.323,B*.371,H-Mid-Radius*.437,Private||Regional);
    for (double Sign:{-1.,1.})
    {
        int Count=Cargo?2:1;
        for (int I=0;I<Count;I++)
        {
            double Reach=Private?Radius*1.34:B*(Cargo?.316+I*.319:.397);
            double Start=Private?-A*.487:A*(Prop?.173:.037);
            double Z0=Private?Mid+Radius*.224:WingZ-(Prop?.257:Radius*.656);
            double Length=A*(Private?.359:Prop?.281:.263);
            double Width=Radius*(Prop?.379:Private?.497:.61);
            P Position(Start,Reach*Sign,Z0);
            if (Private) M.Rod(Gun,Position,Position-Y*Sign*Radius,.136);
            else M.Block(Carbon,Position+P(-Length*.114,0,(WingZ-Z0)*.5),P(Length*.571,.193,WingZ-Z0+.132));
            M.Loft(D.Trim,{{Start-Length*.597,Z0,Width*.531,Width*.512,Reach*Sign},
                {Start-Length*.174,Z0,Width,Width,Reach*Sign},{Start+Length*.373,Z0,Width,Width,Reach*Sign},
                {Start+Length*.451,Z0,Width*.911,Width*.911,Reach*Sign}},.969,18);
            P Face=Position+X*(Length*.451);
            M.Ring(Alloy,Face,X,Width*.944,.063,18,6);
            M.Rod(Shadow,Face,Face+X*.021,Width*.897,16);
            M.Rod(Gun,Position-X*(Length*.598),Position-X*(Length*.626),Width*.436,16);
            if (Prop)
            {
                Propeller(D,Face+X*.073,FMath::Min(Z0*.867,B*(Cargo?.147:.171)),Cargo?6:4,Sign<0);
                M.Tube(Bright,Face,Face+X*(Width*.779),Width*.46,.081,12);
            }
            else
            {
                Turbofan(D,Face,Width,Length,Sign<0.);
                M.Ring(D.Paint,Face-X*(Length*.061),X,Width*.974,.039,22,6);
            }
        }
    }
    if (!Sea) Landing(D,Mid,-A*.214,B*.214,A*.663,D.R,Cargo||!Private);
}

static void Jet(FDesign& D)
{
    FMesh& M=D.Parts[0]->Mesh;
    const double A=D.A,B=D.B,H=D.H;
    bool Stealth=D.Is(TEXT("stealth")),Sweep=D.Is(TEXT("swept")),Turbo=D.Is(TEXT("rocketplane"));
    const double Mid=H*.409;
    const double Beam=D.B*(Stealth?.183:Sweep?.213:.179);
    M.Loft(D.Paint,{{-A*.919,Mid,Beam*.626,.386},{-A*.633,Mid,Beam*.918,.637},
        {-A*.256,Mid,Beam,.772},{A*.361,Mid,Beam*.761,.548},
        {A*.719,Mid-.066,Beam*.404,.421},{A,Mid-.149,.037,.031}},Stealth?.418:.788,20);
    M.Loft(Carbon,{{A*.701,Mid-.051,Beam*.441,.441},{A*.794,Mid-.077,Beam*.327,.336},
        {A*.99,Mid-.141,.043,.047}},.843,16);
    if (Stealth)
    {
        for (double Sign:{-1.,1.})
        {
            auto PointAt=[&](double T,double V,double Offset)
            {
                double Side=Sign*B*T;
                double Front=A*(.913-1.534*T);
                double Rear=-A*(.717+.214*FMath::Abs(FMath::Sin(T*Half*3.)));
                return P(Lerp(Rear,Front,V),Side,Mid+.226*T+Offset*(1.-T*.691));
            };
            for (double Top:{-1.,1.})
                M.Surface(D.Paint,24,6,[&](double T,double V){return PointAt(T,V,Top*.267*FMath::Sin(V*Half));},[&](double,double){return Z*Top;});
            if (M.Entry)
                RaceMark::Roundel(M,Z,Carbon,M.Entry,[&](double U,double V,double Lift){
                    const double T=.526+U*Sign*.064;
                    const double V0=.453+.109*V;
                    return PointAt(T,V0,.267*FMath::Sin(V0*Half))+Z*(.046+Lift);
                });
            for (int J=0;J<6;J++)
            {
                double T=J/6.;
                M.Bar(Carbon,PointAt(T,0,.003),PointAt(T+.166,0,.003),.079,.086);
            }
            M.Rod(Scarlet,PointAt(.721,0,0),PointAt(.759,0,0),.043);
            for (double T:{.347,.371})
                M.Surface(D.Accent,2,8,[&](double U,double V)
                {
                    double S=.216+.572*V;
                    return PointAt(T+.012*U,S,.267*FMath::Sin(S*Half))+Z*.013;
                },[](double,double){return Z;});
        }
    }
    else
    {
        Wing(D,P(A*(Sweep?-.291:.017),0,Mid+.147),B,A*.824,A*.227,A*(Sweep?.597:-.427),B*.058,D.Paint,.047,!Turbo);
        if (Sweep)
        {
            for (double Sign:{-1.,1.})
                M.Foil(D.Trim,P(A*.183,0,Mid+.326),P(A*.511,0,Mid+.331),
                    P(A*.401,Sign*B*.479,Mid+.113),P(A*.211,Sign*B*.438,Mid+.056),.061);
        }
        Tail(D,P(-A*.794,0,Mid+.107),A*.404,B*.472,H-Mid-.117,false,!Turbo);
    }
    Canopy(D,P(A*(Stealth?.573:.429),0,Mid+.381),A*(Stealth?.316:.471),Beam*.596,.681,false);
    FMesh& Plume=D.Add(Flame,P(-A,0,Mid));
    for (double Sign:{-1.,1.})
    {
        double Span=Beam*.631*Sign;
        P Rear(-A*.881,Span,Mid);
        M.Loft(D.Trim,{{-A*.893,Mid,.389,.408,Span},{-A*.301,Mid+.026,.581,.593,Span},
            {A*.246,Mid-.093,.463,.417,Span}},.74,16);
        M.Tube(Grey,Rear,Rear-X*(A*.107),.434,.344,16);
        M.Rod(Carbon,Rear-X*(A*.108),Rear-X*(A*.118),.331,16);
        M.Ring(Turbo?Plasma:Orange,Rear-X*(A*.119),X,.251,.047,18,6);
        M.Rod(Orange,Rear-X*(A*.119),Rear-X*(A*.124),.143,14);
        Plume.Tube(Plasma,Y*Span,Y*Span-X*1.613,.303,.153,14);
        Plume.Tube(Ice,Y*Span-X*1.612,Y*Span-X*2.476,.157,.017,12);
        M.Sphere(Shadow,P(A*.248,Span,Mid-.093),P(.049,.393,.364),14);
        if (Turbo)
        {
            M.Tube(D.Accent,P(-A*.401,Sign*B*.813,Mid+.257),P(A*.449,Sign*B*.819,Mid+.358),.216,.094,14);
            M.Ring(Orange,P(-A*.401,Sign*B*.813,Mid+.257),X,.184,.026,14,6);
        }
    }
    Landing(D,Mid,-A*.227,B*.239,A*.574,D.R);
}

static void Helicopter(FDesign& D)
{
    FMesh& M=D.Parts[0]->Mesh;
    FMesh& Wind=D.Add(Outside);
    const double A=D.A,B=D.B,H=D.H;
    bool Lift=D.Is(TEXT("tandem")),Strike=D.Is(TEXT("attack")),Rescue=D.Is(TEXT("coastguard")),Light=D.Is(TEXT("bubble"));
    double Floor=Lift?.761:.491;
    double Mid=H*(Lift?.374:.411);
    double Roof=H*(Lift?.633:.749);
    if (Lift)
    {
        FlightDeck(D,Wind,{
            {-A+.134,Mid+.243,B*.674,.678},
            {-A*.684,Mid,B*.946,Mid-Floor},
            {A*.503,Mid,B*.943,Mid-Floor},
            {A*.546,Mid,B*.951,Mid-Floor,.871,1.64},
            {A*.631,Mid-.049,B*.946,Mid-Floor,.677,1.773},
            {A*.701,Mid-.067,B*.939,Mid-Floor-.053,.616,1.912},
            {A*.773,Mid-.117,B*.881,Mid-Floor-.098,.401,2.033},
            {A*.842,Mid-.147,B*.806,Mid-Floor-.177,0.,2.166},
            {A*.911,Mid-.174,B*.693,Mid-Floor-.306,0.,2.183},
            {A*.953,Mid-.201,B*.517,.461,0.,2.274},
            {A*.985,Mid-.239,B*.291,.274},
            {A*.994,Mid-.247,B*.071,.086}},.654,3,9,true);
        M.Press(Carbon,P(-A*.847,0,Mid-.162),P(A*.176,B*1.531,1.139));
        M.Press(Gun,P(-A*.971,0,Mid-.314),P(A*.089,B*1.306,.753),.059);
        for (int K=0;K<5;K++)
            M.Block(D.Paint,P(-A*1.017,0,Mid-.617+.129*K),P(.043,B*1.184,.069));
        for (double S:{-1.,1.})
        {
            const double Height=H-(S<0?.169:.519);
            const double Reach=A*S*.683;
            const double Center=(Roof+Height)*.497;
            const double Rise=(Height-Roof)*.488;
            FMesh& Pylon=S>0.?Wind:M;
            Pylon.Loft(D.Paint,{{Reach-1.516,Roof-.209,.297,.163},
                {Reach-.904,Center-.336,.731,Rise+.121},
                {Reach-.416,Center-.147,.776,Rise+.047},
                {Reach+.42,Center-.147,.763,Rise+.039},
                {Reach+.904,Center-.277,.63,Rise*.891},
                {Reach+1.299,Roof-.174,.374,.239}},.644,18);
            M.Rod(Gun,P(Reach,0,Height-.477),P(Reach,0,Height-.134),.413,18);
            for (double Side:{-1.,1.})
            {
                const P Intake(Reach+.764,Side*.583,Center-.136);
                M.Tube(Gun,Intake-X*.514,Intake,.277,.239,14);
                M.Rod(Carbon,Intake,Intake+X*.021,.184,14);
                for (int J=-2;J<=2;J++)
                    M.Block(Grey,Intake+P(.034,.056*J,0),P(.027,.023,.251));
                M.Bar(D.Accent,P(Reach-.797,Side*.769,Center-.159),
                    P(Reach+.411,Side*.784,Center-.149),.044,.167);
            }
            const P Access(A*.457,S*B*.961,Mid-.037);
            M.Press(Gun,Access,P(.959,.077,1.612),.049);
            M.Press(D.Paint,Access+Y*(S*.039),P(.893,.069,1.534),.047);
            M.Rod(Gun,Access+Z*.298,Access+P(0,.127*S,.298),.246,14);
            M.Rod(Glass,Access+P(0,.127*S,.298),Access+P(0,.146*S,.298),.194,14);
            M.Block(White,Access+P(.214,.079*S,-.167),P(.216,.061,.041));
            const P Start(Access.X,S*B*.896,Mid-.797);
            M.Bar(Grey,Start,Start+P(.016,S*.216,-.326),.091,.074);
            M.Press(Carbon,Start+P(.016,S*.219,-.326),P(.73,.227,.049),.029);
            const P Case(A*.842,S*B*.629,Mid-.897);
            M.Press(D.Paint,Case,P(.457,.253,.203),.047);
            M.Rod(Ice,Case+X*.204,Case+X*.246,.086,14);
        }
        for (double Sign:{-1.,1.})
        {
            P Hub(A*Sign*.683,0,H-(Sign<0?.169:.519));
            Rotor(D,Hub,A*.716,3,Sign<0);
            for (int I=0;I<8;I++)
            {
                P Q(A*Lerp(-.591,.429,I/7.),B*Sign*.94,Mid+.294);
                M.Rod(Gun,Q,Q+Y*Sign*.086,.228,14);
                M.Rod(Glass,Q+Y*Sign*.079,Q+Y*Sign*.099,.179,14);
            }
            M.Press(Carbon,P(-.079,B*Sign*.944,Mid-.426),P(A*1.416,.319,.269));
            M.Block(D.Accent,P(A*.23,B*Sign*.958,Mid-.082),P(1.617,.054,.096));
            M.Press(Gun,P(-A*.696,Sign*B*.517,Roof-.184),P(2.081,.689,.561));
            M.Rod(Grey,P(-A*.749,Sign*B*.517,Roof-.119),P(-A*.858,Sign*B*.517,Roof-.069),.203,12);
            for (double Axle:{-A*.588,A*.523})
            {
                const int Index=(Sign<0.?0:1)+(Axle>0.?2:0);
                const P Hub0(Axle,B*Sign*.913,D.R);
                const P Mount(Axle,B*Sign*.627,Mid-.144);
                FMesh& Leg=GearLeg(D,Index,Mount,Hub0,P(Axle-1.381,B*Sign*.571,Mid-.214),D.R,Axle>0.);
                Leg.Rod(Grey,O,Hub0-Mount,.087);
                Leg.Rod(Alloy,(Hub0-Mount)*.631,Hub0-Mount,.116);
                Leg.Rod(Carbon,X*.314,(Hub0-Mount)*.771,.039);
                Leg.Rod(Gun,Hub0-Mount-Y*.166,Hub0-Mount+Y*.166,.057);
            }
        }
        D.Cabin(B*.787,Mid+.106,Mid+.617,A*.711,A*.843);
        D.GlazedCabin(B*.789,Mid-.069,A*.551);
        return;
    }

    // Distinct observation bubble, armoured tandem and extended rescue noses.
    const double Span=B*(Strike?.813:Light?.98:.944);
    const double Crown=Light?.873:Strike?.939:1.049;
    const double Profile=Light?.981:Strike?.697:.807;
    const double RearPost=Strike?.137:Light?.259:.168;
    const FFinish Ink=D.Livery?D.Accent:Rescue?White:Strike?Gun:Carbon;
    FlightDeck(D,Wind,{
        {-A+.029,Mid+.429,.073,.116},
        {-A*.758,Mid+.329,.109,.157},
        {-A*.458,Mid+.226,B*.146,.194},
        {-A*.171,Mid+.159,B*.329,.411},
        {A*.037,Mid-.039,Span*.691,.611},
        {A*RearPost,Mid-.104,Span*.922,Crown*.874,.851,1.827},
        {A*.326,Mid-.057,Span*.992,Crown*.987,.777,1.991},
        {A*.493,Mid-.027,Span,Crown*1.061,.654,2.024},
        {A*.677,Mid-.049,Span*.964,Crown*1.008,.531,2.091},
        {A*.751,Mid-.091,Span*.884,Crown*.977,0.,2.129},
        {A*.847,Mid-.146,Span*.737,Crown*.779,0.,2.193},
        {A*.926,Mid-.217,Span*.513,Crown*.523,0.,2.157},
        {A*.968,Mid-.262,Span*.287,Crown*.239,0.,1.729},
        {A*.981,Mid-.287,.093,.119}},Profile,5,12,true);
    const P Gear(A*(Light?.296:.247),0,Roof-.164);
    M.Loft(Ink,{{Gear.X-A*.284,Roof-.371,Span*.306,.073},
        {Gear.X-A*.114,Roof-.462,Span*.536,.434},
        {Gear.X+A*.17,Roof-.446,Span*.509,.391},
        {Gear.X+A*.224,Roof-.389,Span*.317,.119}},.487,18);
    M.Loft(D.Paint,{{Gear.X-A*.429,Roof-.167,Span*.271,.117},
        {Gear.X-A*.294,Roof-.112,Span*.541,.297},
        {Gear.X-A*.117,Roof-.089,Span*.714,.371},
        {Gear.X+A*.113,Roof-.109,Span*.683,.351},
        {Gear.X+A*.231,Roof-.149,Span*.598,.281},
        {Gear.X+A*.291,Roof-.217,Span*.311,.153}},.761,24);
    const P Pilot(A*(Strike?.674:.619),0,Mid+.551);
    D.Cabin(Span*(Strike?.521:.789),Mid+.063,Pilot.Z,Pilot.X,Pilot.X+.654,Strike);
    D.GlazedCabin(Span*(Strike?.521:.809),Mid-.173,Pilot.X-.614,Strike);
    M.Press(Carbon,P(A*.414,0,Mid-.371),P(A*.564,Span*1.417,.143),.063,.441);
    for (double S:{-1.,1.})
    {
        const P Bench(A*.346,S*Span*(Strike?.234:.482),Mid-.041);
        Wind.Press(Leather,Bench,P(.407,.421,.177),.041);
        Wind.Press(Charcoal,Bench+P(-.161,0,.217),P(.149,.399,.431),.046,.444);
        Wind.Press(Leather,Bench+P(-.161,0,.482),P(.137,.281,.147),.033);
        Wind.Bar(Rescue?Amber:Grey,Bench+P(-.076,-.137,.439),Bench+P(-.061,.144,.009),.041,.031);
        const P Door(A*.437,S*Span,Mid+.019);
        M.Bar(D.Paint,Door-X*.517,Door+X*.424,.103,.096);
        M.Press(Carbon,Door+P(.231,S*.067,.087),P(.193,.049,.052),.013);
        M.Press(White,Door+P(.231,S*.071,.102),P(.146,.061,.019),.011);
        M.Bar(Ink,P(A*.183,S*Span*.839,Mid-.491),P(A*.641,S*Span*.821,Mid-.556),.069,.089);
        M.Bar(Ink,P(A*.643,S*Span*.821,Mid-.556),P(A*.871,S*Span*.483,Mid-.639),.063,.083);
        // Turbine fairings, exhaust lips and guarded intakes.
        const P Intake(A*.346,S*Span*.597,Roof+.024);
        M.Tube(D.Paint,Intake-X*(A*.377),Intake,.167,.244,18);
        M.Rod(Carbon,Intake,Intake+X*.071,.209,18);
        M.Ring(Alloy,Intake+X*.041,X,.217,.023,20,6);
        for (int K=-2;K<=2;K++)
            M.Block(Grey,Intake+P(.081,S*K*.061,0),P(.031,.022,.307));
        const P Outlet=Intake-X*(A*.414);
        M.Tube(Gun,Intake-X*(A*.321),Outlet,.217,.161,18);
        M.Rod(Shadow,Outlet,Outlet-X*.018,.138,16);
        M.Ring(Alloy,Outlet,X,.161,.021,18,5);
        M.Press(Red,Intake+P(-A*.143,S*.221,.057),P(.191,.014,.061),.009);
        const P TailMarker(-A*.807,S*B*1.184,Mid+.513);
        M.Press(S>0.?FFinish(35,235,147,EMat::Lamp):Scarlet,TailMarker,P(.214,.083,.067),.021);
        for (int K=0;K<5;K++)
        {
            double T=-.387+K*.037;
            const P Vent(T*A,S*B*(.159+K*.021),Mid+.216);
            M.Bar(Carbon,Vent+P(-.046,0,-.073),Vent+P(.046,0,.073),.057,.084);
        }
    }
    P Hub(A*.281,0,H-.191);
    Rotor(D,Hub,A*.986,Light?2:Strike?5:4);
    M.Foil(D.Paint,P(-A,0,Mid+.236),P(-A*.589,0,Mid+.367),P(-A*.833,0,H-.416),P(-A*.971,0,H-.418),.129,Y);
    M.Foil(Ink,P(-A*.983,0,H-.793),P(-A*.779,0,H-.793),P(-A*.833,0,H-.416),P(-A*.971,0,H-.418),.137,Y);
    M.Rod(Orange,P(-A*.937,0,H-.426),P(-A*.937,0,H-.327),.047,10);
    P Tail(-A*.903,-.233,Mid+.781);
    M.Rod(Grey,Tail,Tail+Y*.341,.12);
    FMesh& Prop0=D.Add(TailRotor,Tail);
    for (int J=0;J<4;J++)
    {
        P Dir=FQuat(Y,J*Tau*.25).RotateVector(Z);
        Prop0.Bar(Carbon,O,Dir*A*.176,.044,.092);
        Prop0.Bar(Amber,Dir*A*.146,Dir*A*.178,.047,.098);
    }
    for (double Sign:{-1.,1.})
    {
        P Side(A*.336,Sign*Span*.951,Mid);
        const P Frame(-A*.911,Sign*.083,Mid+.661);
        HistoricGrid::Number(M,Frame,Y*Sign,Z,.153,Rescue?48:Strike?9:21,Carbon);
        const P Lamp(A*.871,Sign*Span*.518,Mid-.484);
        M.Press(Gun,Lamp,P(.231,.134,.143),.041);
        M.Press(Rescue?White:Ice,Lamp+X*.113,P(.024,.107,.087),.019);
        M.Foil(D.Trim,P(-A*.857,0,Mid+.374),P(-A*.631,0,Mid+.371),
            P(-A*.731,B*Sign*1.247,Mid+.519),P(-A*.849,B*Sign*1.21,Mid+.537),.057);
        M.Rod(Carbon,P(A*.071,Sign*B*.867,.073),P(A*.771,Sign*B*.867,.073),.069);
        for (double T:{.151,.671})
            M.Rod(Grey,P(A*T,Sign*B*.457,Mid-.187),P(A*T,Sign*B*.867,.073),.047);
        M.Rod(Gun,P(A*.771,Sign*B*.867,.073),P(A*.829,Sign*B*.867,.334),.064);
        if (Strike)
        {
            M.Foil(D.Paint,P(-.077,Sign*B*.529,Mid-.217),P(A*.417,Sign*B*.511,Mid-.219),
                P(A*.229,Sign*B*2.739,Mid-.233),P(.081,Sign*B*2.744,Mid-.234),.131);
            for (double T:{1.589,2.312})
            {
                M.Rod(Carbon,P(-.027,Sign*B*T,Mid-.497),P(A*.341,Sign*B*T,Mid-.497),.226,14);
                M.Rod(Orange,P(A*.34,Sign*B*T,Mid-.497),P(A*.349,Sign*B*T,Mid-.497),.131,12);
            }
        }
        if (Rescue)
        {
            M.Bar(White,P(-A*.758,Sign*.164,Mid+.381),P(-A*.191,Sign*.411,Mid+.247),.114,.109);
            M.Rod(Amber,P(A*.107,Sign*B,.251),P(A*.713,Sign*B,.251),.144,12);
            D.Add(Sign<0?BeaconRed:BeaconBlue).Block(Sign<0?RedHot:Plasma,Side+Z*.521,P(.251,.132,.107));
        }
    }
    if (Rescue)
    {
        M.Rod(Grey,P(A*.239,B*.397,Roof-.261),P(A*.281,B*1.431,Roof-.158),.041);
        M.Rod(Carbon,P(A*.281,B*1.431,Roof-.158),P(A*.281,B*1.431,Roof-1.264),.016);
        M.Ring(Grey,P(A*.281,B*1.431,Roof-1.388),Y,.137,.026,16,5);
    }
    M.Sphere(Gun,P(A*.829,0,Mid-.699),P(.211,.206,.191),14);
    M.Sphere(Ice,P(A*.849,0,Mid-.759),P(.17,.197,.141),14);
}
}

void FDesign::FleetAir()
{
    Add();
    if (Spec.Kind==EKind::Heli) Flight::Helicopter(*this);
    else if (Is(TEXT("gyro"))) Flight::Gyro(*this);
    else if (Is(TEXT("cargo"))||Is(TEXT("business"))||Is(TEXT("flyingboat"))||Is(TEXT("regional"))||Is(TEXT("passenger"))) Flight::Transport(*this);
    else if (Spec.Kind==EKind::Jet) Flight::Jet(*this);
    else Flight::LightPlane(*this);
}
}
