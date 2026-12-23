#include "VehicleFlightRig.h"
#include "VehicleRaceMarks.h"

namespace OD::Coachwork {
namespace Hangar {
// Stand the shell and cabin on the same piecewise ellipses. The pilot's
// shoulder rails and the windshield bow follow the actual glazing profile.
static void Blister(FDesign& D,FMesh& M,FMesh& Glasswork,double Pilot,double Deck,double Width,double Length)
{
    const FFinish Shell=D.Paint;
    auto Pane=[&](double T,double V)
    {
        const double Long=Length*(2.09*T-1.131);
        const double Height=Width*1.119*FMath::Pow(FMath::Max(0.,FMath::Sin(Half*T)),.709);
        const double Beam=Width*(.411+.591*FMath::Sin(T*Half));
        return P(Pilot+Long,Beam*FMath::Cos(Half*V),
            Deck-.093+.082*FMath::Sin(Half*T)-.041*T+Height*FMath::Sin(Half*V));
    };
    auto Face=[&](double T,double V){return P(T-.5,FMath::Cos(V*Half),FMath::Sin(V*Half));};
    Glasswork.Surface(Glass,28,18,Pane,Face);
    const FFinish Seal=D.Kit?D.Accent:Carbon;
    for (double U:{.168,.663})
        M.Surface(Seal,2,18,[&](double T,double V)
        {
            const double W=U+T*.019;
            return Pane(W,V)+Face(W,V).GetSafeNormal()*.008;
        },Face);
    for (double Edge:{0.,1.})
    {
        auto Lower=[&](double T,double V)
        {
            const P Start=Pane(T,Edge);
            return FMath::Lerp(Start,P(Start.X,Start.Y*.847,Deck-.279),V);
        };
        M.Surface(Shell,28,3,Lower,[&](double,double){return Edge==0.?Y:-Y;});
        for (int I=0;I<21;I++)
        {
            const double U=I/21.,V=(I+1.)/21.;
            M.Rod(Carbon,Pane(U,Edge),Pane(V,Edge),.021,6);
            if (I%2) M.Rod(D.Trim,Pane(U,Edge)-Z*.047,Pane(V,Edge)-Z*.047,.013,6);
        }
    }
    D.Cabin(Width,Deck,Deck+Width*.563,Pilot,Pilot+.638,true);
    D.GlazedCabin(Width,Deck-.069,Pilot-Length*.664,true);
    const P Well(Pilot,0,Deck-.039);
    M.Press(Carbon,Well,P(Length*1.319,Width*1.647,.078),.019,.766);
    for (double Side:{-1.,1.})
    {
        const P Inlet=Pane(.33,Side<0.?1.:0.)+P(.011,-Side*.013,.114);
        M.Rod(Gun,Inlet-Z*.091,Inlet,.017);
        M.Press(Seal,Inlet,P(.147,.052,.067),.023,.441);
        M.Press(Bright,Inlet-X*.076,P(.013,.039,.045),.006,.616);
    }
}
// Recessed bypass ducts and segmented, heat-stained petals around each nozzle.
static void Turbine(FDesign& D,FMesh& M,double A,double Mid,double Sign)
{
    const bool Lift=D.Spec.Ability==TEXT("vtol");
    const FFinish Metal=Lift?Grey:Gun;
    const P Core(-A*.898,Sign*.713,Mid),Intake(A*.223,Sign*.923,Mid-.143);
    M.Loft(D.Paint,{{-A*.899,Mid,.493,.487,Sign*.713},{-A*.659,Mid+.013,.577,.56,Sign*.762},
        {-A*.379,Mid,.715,.721,Sign*.817},{A*.06,Mid-.119,.701,.659,Sign*.861},
        {A*.21,Mid-.136,.638,.554,Sign*.914},{Intake.X,Intake.Z,.573,.526,Intake.Y}},.713,24);
    M.Loft(Metal,{{Intake.X-.087,Intake.Z,.587,.541,Intake.Y},
        {Intake.X+.046,Intake.Z,.561,.519,Intake.Y},
        {Intake.X+.061,Intake.Z,.507,.481,Intake.Y}},.713,20);
    M.Loft(Shadow,{{Intake.X+.059,Intake.Z,.491,.469,Intake.Y},
        {Intake.X+.071,Intake.Z,.489,.467,Intake.Y}},.713,20);
    M.Bar(Carbon,Intake+P(.081,Sign*.393,-.367),Intake+P(.081,Sign*.351,.376),.047,.061);
    FMesh& Fan=D.Add(Sign<0.?Prop:PropOther,Intake+X*.084);
    for (int I=0;I<13;I++)
    {
        const FQuat Q(X,Tau*I/13.);
        Fan.Foil(Gun,Q.RotateVector(P(.016,.064,-.037)),Q.RotateVector(P(-.016,.071,.037)),
            Q.RotateVector(P(-.016,.374,.163)),Q.RotateVector(P(.016,.404,.051)),.019,X);
    }
    Fan.Tube(Grey,-X*.047,X*.164,.136,.047,14);
    Fan.Ring(Carbon,X*.074,X,.094,.017,14,5);
    M.Tube(Metal,Core,Core-X*.403,.509,.448,26);
    M.Tube(Gun,Core-X*.389,Core-X*.592,.439,.411,26,false);
    M.Ring(Alloy,Core-X*.144,X,.493,.028,26,6);
    for (int I=0;I<18;I++)
    {
        auto Blade=[&](double T,double V)
        {
            const double Phase=(I+V*.91+.076*T)*Tau/18.;
            return Core-X*(.187+T*(I%2?.429:.382))+FQuat(X,Phase).RotateVector(Y*(.499-.069*T));
        };
        M.Surface(I%3?Grey:Gun,2,2,Blade,[&](double U,double V){return Blade(U,V)-Core+X*(.187+U*.413);});
    }
    const P Mouth=Core-X*.571;
    M.Rod(Shadow,Mouth+X*.119,Mouth+X*.104,.402,22);
    M.Ring(Orange,Mouth+X*.069,X,.338,.026,26,5);
    M.Ring(RedHot,Mouth+X*.048,X,.307,.014,24,5);
    M.Tube(Orange,Mouth+X*.091,Mouth+X*.056,.283,.198,20);
    M.Tube(Grey,Mouth+X*.051,Mouth-X*.064,.181,.083,18);
    M.Rod(Orange,Mouth-X*.059,Mouth-X*.072,.054,12);
    FMesh& Boost=D.Add(Flame,Mouth);
    Boost.Loft(Plasma,{{-2.017,0,.071,.071},{-1.731,0,.246,.246},{-1.153,0,.139,.139},
        {-.561,0,.367,.367},{-.068,0,.286,.286},{.041,0,.327,.327}},1.,18);
    Boost.Loft(Ice,{{-2.267,0,.023,.023},{-1.172,0,.187,.187},{-.612,0,.314,.314},
        {-.087,0,.346,.346}},1.,16);
}
static void Spoiler(FDesign& D,FMesh& M,P Inboard,P Outboard,double Root,double Tip,double Sign)
{
    const P Center=(Inboard+Outboard)*.5;
    const FQuat Basis=FQuat::FindBetweenNormals(Y,((Outboard-Inboard)*Sign).GetSafeNormal());
    FMesh& Flap=D.Add(SpeedBrake,Center,Basis);
    auto Point=[&](double U,double V)
    {
        return Basis.UnrotateVector(FMath::Lerp(Inboard,Outboard,U)-Center-X*Lerp(Root,Tip,U)*V);
    };
    Flap.Foil(D.Trim,Point(0.,1.),Point(0.,0.),Point(1.,0.),Point(1.,1.),.029);
    Flap.Bar(D.Accent,Point(0.,.931),Point(1.,.931),.041,.034);
    M.Rod(Gun,Inboard,Outboard,.022,8);
    for (int K=0;K<6;K++)
    {
        const double T=(K+.5)/6.;
        Flap.Bar(K%2?Carbon:Grey,Point(T,.117)-Z*.021,Point(T,.831)-Z*.021,.037,.023);
    }
}

static void Interceptor(FDesign& D,FMesh& M,FMesh& Wind)
{
    const double A=D.A,B=D.B,H=D.H,Mid=H*.395;
    const FFinish Paint=D.Paint,Stripe=D.Livery?D.Accent:White;
    const bool Lift=D.Spec.Ability==TEXT("vtol");
    M.Loft(Paint,{{-A*.927,Mid,.421,.307},{-A*.723,Mid,.942,.483},
        {-A*.471,Mid+.031,1.262,.631},{A*.093,Mid+.072,1.321,.784},
        {A*.283,Mid+.053,.887,.74},{A*.452,Mid+.015,.713,.611},
        {A*.664,Mid-.036,.611,.557},{A*.782,Mid-.043,.493,.439}},.757,26);
    M.Loft(Gun,{{A*.781,Mid-.043,.492,.437},{A*.831,Mid-.049,.413,.367},
        {A*.927,Mid-.083,.234,.187},{A*.978,Mid-.093,.116,.088},
        {A,Mid-.098,.016,.015}},.893,26);
    M.Rod(Alloy,P(A,0,Mid-.099),P(A+.284,0,Mid-.099),.011);
    M.Loft(D.Trim,{{-A*.791,Mid+.35,.076,.032},{-A*.543,Mid+.52,.246,.081},
        {-A*.401,Mid+.591,.317,.127},{A*.073,Mid+.716,.427,.218},
        {A*.25,Mid+.704,.447,.159},{A*.366,Mid+.601,.331,.071}},.714,20);
    Blister(D,M,Wind,A*.448,Mid+.69,.591,1.543);
    Flight::Landing(D,Mid,-D.W,B*.238,D.W,D.R);
    for (double Sign:{-1.,1.})
    {
        Turbine(D,M,A,Mid,Sign);
        // The VT model has a cranked wing with a narrow outer panel. Shrike's
        // leading edge runs uninterrupted from the inlet fairing to the rail.
        auto Wing=[&](double U,double V,double Face)
        {
            const double Nose=A*(Lift?.414-.592*U-.133*FMath::Max(0.,U-.584):.493-.781*U);
            const double Tail=A*(Lift?-.662+.396*U-.217*FMath::Max(0.,U-.563):-.629+.155*U);
            const double Depth=.022+(.077-.04*U)*FMath::Sin(Half*V);
            return P(Lerp(Nose,Tail,V),Sign*Lerp(.613,B,U),Mid+.051+.101*V+.063*U+Face*Depth);
        };
        const double BayStart=(B*.578-.613-.668)/(B-.613);
        const double BayEnd=(B*.578-.613+.668)/(B-.613);
        auto Span=[&](double Start,double End,int Count,bool Bay)
        {
            auto Cut=[&](double T)
            {
                const P Nose=Wing(T,0.,0.),Tail=Wing(T,1.,0.);
                return Sat((Nose.X+A*.167+1.412)/(Nose.X-Tail.X));
            };
            auto Point=[&](double U,double V,double Face)
            {
                const double T=Lerp(Start,End,U);
                return Wing(T,Bay?Lerp(Cut(T),1.,V):V,Face);
            };
            for (double Face:{-1.,1.})
                M.Surface(Paint,Count,Bay?3:12,[&](double U,double V){return Point(U,V,Face);},
                    [&](double,double){return Z*Face;});
            for (double Side:{0.,1.})
                M.Surface(Carbon,Count,1,[&](double U,double V){return Point(U,Side,V*2.-1.);},
                    [&](double,double){return X*(1.-Side*2.);});
            if (!Bay) return;
            for (double Side:{0.,1.})
            {
                const double T=Lerp(Start,End,Side);
                M.Surface(Grey,12,1,[&](double U,double V){return Wing(T,Cut(T)*U,2.*V-1.);},
                    [&](double,double){return Y*(1.-Side*2.)*Sign;});
                M.Bar(D.Accent,Wing(T,.016,0.),Wing(T,Cut(T),0.),.037,.067);
            }
        };
        if (Lift)
        {
            Span(0.,BayStart,12,false);
            Span(BayStart,BayEnd,9,true);
            Span(BayEnd,1.,9,false);
        }
        else Span(0.,1.,24,false);
        for (double Face:{-1.,1.}) for (double Line:{.731,.831})
            M.Surface(Stripe,4,12,[&](double U,double V)
            {
                return Wing(Line+.041*U,V,Face)+Z*(Face*.009);
            },[&](double,double){return Z*Face;});
        M.Surface(D.Trim,1,12,[&](double U,double V){return Wing(1.,V,2.*U-1.);},
            [&](double,double){return Y*Sign;});
        const P Rail=Wing(1.,.411,0.);
        M.Rod(Carbon,Rail-X*.938,Rail+X*1.417,.057,10);
        M.Rod(Grey,Rail-X*.839,Rail+X*.441,.073,10);
        M.Sphere(Sign>0.?FFinish(52,246,151,EMat::Lamp):Scarlet,Rail+X*1.416,P(.103,.063,.058),10);
        M.Sphere(Ice,Rail-X*.941,P(.064,.063,.059),10);
        const P Root=Wing(.47,1.,0.),Tip=Wing(.959,1.,0.);
        const P Axis=(Root+Tip)*.5;
        FMesh& Aileron=D.Add(Sign<0.?AileronL:AileronR,Axis);
        Aileron.Foil(D.Trim,Root-Axis-X*.321,Root-Axis,Tip-Axis,Tip-Axis-X*.189,.044);
        Aileron.Bar(Stripe,Tip-Axis-X*.131,Tip-Axis-Y*Sign*.416-X*.149,.076,.048);
        const double BrakeAt=Lift?.285:.549;
        Spoiler(D,M,Wing(BrakeAt-(Lift?.107:.182),.572,1.)+Z*.039,Wing(BrakeAt+(Lift?.044:.092),.572,1.)+Z*.039,.643,.491,Sign);
        M.Foil(Paint,P(-A*.987,Sign*.821,Mid+.043),P(-A*.492,Sign*.877,Mid+.036),
            P(-A*.826,Sign*B*.647,Mid+.242),P(-A*.973,Sign*B*.641,Mid+.244),.087);
        FMesh& Tailplane=D.Add(Elevator,P(-A*.969,Sign*1.161,Mid+.083));
        Tailplane.Foil(Carbon,P(-.351,0,0),P(.017,0,0),P(.031,Sign*(B*.621-1.161),.163),
            P(-.233,Sign*(B*.619-1.161),.163),.057);
        const double Anhedral=Lift?.683:.419;
        const P Rear(-A*.891,Sign*1.031,Mid+.211);
        const P Top(-A*(Lift?.781:.88),Sign*(1.087+Anhedral*1.438),H);
        const P Front(-A*(Lift?.527:.384),Sign*1.033,Mid+.229);
        const P Peak(-A*(Lift?.611:.704),Top.Y,H);
        auto StripeBand=[&](FFinish Color,double Start,double End)
        {
            M.Foil(Color,FMath::Lerp(Rear,Top,Start),FMath::Lerp(Front,Peak,Start),
                FMath::Lerp(Front,Peak,End),FMath::Lerp(Rear,Top,End),.119,Y);
        };
        StripeBand(Paint,0.,.839);
        RaceMark::Fin(M,M.Entry,Rear,Front,FMath::Lerp(Front,Peak,.839),FMath::Lerp(Rear,Top,.839),Sign,.119);
        StripeBand(Stripe,.839,.919);
        StripeBand(Carbon,.919,1.);
        M.Sphere(Scarlet,Top,P(.079,.097,.058),11);
        FMesh& Yaw=D.Add(Rudder,Rear);
        Yaw.Foil(D.Trim,-X*.257,O,Top-Rear-X*.073,Top-Rear-X*.229,.076,Y);
        for (int I=0;I<6;I++)
        {
            const P Inlet(-.382+I*.129,Sign*1.157,Mid+.421);
            M.Bar(Carbon,Inlet,Inlet+P(.107,-Sign*.459,.353),.057,.017);
        }
        const P Sill[]={{A*.283,Sign*.89,Mid-.037},{A*.452,Sign*.717,Mid-.015},
            {A*.664,Sign*.618,Mid-.044},{A*.765,Sign*.519,Mid-.077}};
        for (int I=0;I<3;I++)
        {
            M.Bar(Stripe,Sill[I],Sill[I+1],.034,.066);
            M.Bar(Carbon,Sill[I]-Z*.053,Sill[I+1]-Z*.053,.037,.033);
        }
        M.Press(Black,P(A*.674,Sign*.58,Mid-.113),P(.212,.067,.102),.024);
        M.Press(Ice,P(A*.699,Sign*.604,Mid-.117),P(.099,.046,.045),.011);

        if (Lift)
        {
            const P Mount(-A*.167,Sign*B*.578,Mid-.163);
            M.Rod(Carbon,Mount-Y*(Sign*.931),Mount+Y*(Sign*.737),.177,14);
            M.Bar(Paint,Mount-Y*(Sign*.741),P(A*.41,Sign*.672,Mid+.093),.469,.23);
            M.Ring(Grey,Mount-Y*Sign*.567,Y,.231,.029,18,6);
            FMesh& Pod=D.Add(Sign<0.?TiltPodL:TiltPodR,Mount);
            Pod.Loft(Paint,{{-1.236,0,.381,.383},{-.762,0,.518,.517},
                {.613,0,.531,.531},{1.102,0,.481,.481}},1.,24);
            Pod.Ring(Stripe,P(.983,0,0),X,.481,.067,22,6);
            Pod.Ring(Grey,P(-1.229,0,0),X,.376,.036,20,6);
            Pod.Ring(Carbon,P(-.893,0,0),X,.471,.023,20,6);
            Pod.Rod(Gun,-X*1.232,-X*1.244,.351,20);
            Pod.Ring(Plasma,-X*1.254,X,.286,.031,22,6);
            Pod.Tube(Grey,-X*1.241,-X*1.332,.141,.069,16);
            Pod.Rod(Shadow,X*1.103,X*1.137,.446,18);
            for (int I=0;I<6;I++)
            {
                const P Plate(-.691+I*.136,Sign*.505,.077);
                Pod.Bar(Grey,Plate-Z*.201,Plate+P(.114,0,.107),.041,.034);
            }
            FMesh& Fan=D.Add(Sign<0.?TiltBladeL:TiltBladeR,Mount);
            for (int I=0;I<11;I++)
            {
                const FQuat Q(X,I*Tau/11.);
                Fan.Foil(Grey,Q.RotateVector(P(1.133,.076,-.041)),Q.RotateVector(P(1.181,.071,.047)),
                    Q.RotateVector(P(1.177,.389,.163)),Q.RotateVector(P(1.131,.411,.051)),.018,X);
            }
            Fan.Tube(Alloy,X*1.122,X*1.304,.129,.046,16);
            M.Foil(Paint,P(A*.14,Sign*.626,Mid+.221),P(A*.418,Sign*.327,Mid+.217),
                P(A*.126,Sign*B*.486,Mid+.373),P(-A*.011,Sign*B*.49,Mid+.392),.082);
        }
    }
}
static void Racer(FDesign& D,FMesh& M,FMesh& Wind)
{
    const double A=D.A,B=D.B,H=D.H,Mid=H*.464;
    const FFinish Stripe=D.Livery?D.Accent:White;
    M.Loft(D.Paint,{{-A+.064,Mid+.224,.081,.076},{-A*.759,Mid+.137,.176,.166},
        {-A*.593,Mid+.071,.294,.319},{-A*.269,Mid+.033,.423,.446},
        {A*.178,Mid,.493,.506},{A*.486,Mid,.526,.537},
        {A*.681,Mid,.496,.503}},.951,26);
    const P Hub(A*.898,0,Mid);
    M.Loft(Carbon,{{A*.681,Mid,.496,.503},{A*.778,Mid,.451,.457},
        {A*.854,Mid,.332,.347},{A*.889,Mid,.289,.289}},.951,26);
    M.Ring(Grey,Hub-X*.093,X,.324,.014,22,6);
    M.Loft(Stripe,{{Hub.X,Mid,.211,.211},{Hub.X+.117,Mid,.186,.186},
        {Hub.X+.246,Mid,.104,.104},{Hub.X+.312,Mid,.036,.036}},1.,16);
    M.Rod(Bright,Hub+X*.298,Hub+X*.323,.037,10);
    Flight::Propeller(D,Hub,.946,3);
    Flight::Wing(D,P(A*.169,0,Mid-.127),B,2.059,1.086,-.193,.246,D.Paint,.081,true);
    Flight::Landing(D,Mid,-D.W*.411,B*.261,D.W,D.R);
    Flight::Tail(D,P(-A*.844,0,Mid+.19),1.541,B*.382,H-Mid-.198);
    Blister(D,M,Wind,A*.032,Mid+.477,.394,.913);
    M.Press(Carbon,P(2.159,0,Mid-.412),P(.841,.612,.341),.114,.516);
    M.Press(Shadow,P(2.558,0,Mid-.416),P(.087,.497,.221),.037,.566);
    for(int I=-3;I<=3;I++)
        M.Block(Grey,P(2.603,.061*I,Mid-.428),P(.022,.021,.176));
    for(double S:{-1.,1.})
    {
        const P StripePath[]={{-A*.811,S*.151,Mid+.154},{-A*.607,S*.296,Mid+.117},
            {-A*.27,S*.433,Mid+.107},{A*.196,S*.502,Mid+.107},{A*.493,S*.533,Mid+.079},
            {A*.681,S*.494,Mid+.064}};
        for (int I=0;I<5;I++)
        {
            M.Bar(Stripe,StripePath[I],StripePath[I+1],.046,.118);
            M.Bar(Carbon,StripePath[I]-Z*.097,StripePath[I+1]-Z*.097,.037,.036);
        }
        for (int I=0;I<5;I++)
        {
            const P Exhaust(1.599+.119*I,S*.494,Mid-.086);
            M.Tube(Grey,Exhaust,Exhaust+P(-.098,S*.106,-.037),.041,.039,10);
            M.Rod(Shadow,Exhaust+P(-.098,S*.104,-.037),Exhaust+P(-.105,S*.109,-.039),.031,8);
        }
        M.Rod(Gun,P(-.477,S*.356,Mid+.292),P(-.487,S*.388,Mid+.699),.013);
        M.Press(Stripe,P(-.473,S*.392,Mid+.699),P(.163,.073,.082),.029,.594);
        M.Sphere(Carbon,P(.279,S*3.547,Mid+.101),P(.228,.094,.109),12);
        M.Sphere(Ice,P(.491,S*3.547,Mid+.1),P(.031,.059,.064),10);
        const P Plate(1.027,S*1.857,Mid+.059);
        HistoricGrid::Number(M,Plate,P(-.071,-.057*S,1.).GetSafeNormal(),
            P(.997,0,.071).GetSafeNormal(),.244,36,Carbon);
    }
    M.Rod(Bright,P(-1.154,0,Mid+.414),P(-1.347,0,Mid+.996),.016,8);
    M.Rod(Carbon,P(-1.347,0,Mid+.996),P(-2.817,0,H-.092),.006,6);
}

}

void FDesign::Aircraft()
{
    FMesh& M=Add();
    FMesh& Glasswork=Add(Outside);
    if (Spec.Kind==EKind::Glider)
    {
        for (double D:{-1.,1.})
        {
            auto Canopy=[&](double U,double V)
            {
                double Reach=Lerp(.896*A,-.602*A,V);
                return P(Reach-(1.-V*.73)*A*1.31*U,D*B*V,H-.113*V-.097*U+.149*FMath::Sin(U*Half));
            };
            for (int I=0;I<12;I++)
            {
                auto Cloth=[&](double U,double V)
                {
                    const double S=(I+V)/12.;
                    const double Rib=.013*FMath::Sin(V*Half)*FMath::Sin(U*Half);
                    return Canopy(U,S)+Z*Rib;
                };
                const FFinish Color=I==9?Accent:I==10?Carbon:I==11?Trim:Paint;
                M.Surface(Color,11,3,Cloth,[](double,double){return Z;});
                for (int J=0;J<6;J++) M.Rod(I%3?Grey:Bright,Cloth(J/6.,0.)-Z*.013,Cloth((J+1.)/6.,0.)-Z*.013,.009,5);
            }
            M.Surface(Carbon,9,2,[&](double U,double V){
                return Canopy(U,1.)-Z*.013*V;},[&](double,double){return Y*D;});
            M.Surface(Accent,9,16,[&](double U,double V){return Canopy(U,V)-Z*.013;},[](double,double){return -Z;});
            for (int J=0;J<2;J++)
            {
                M.Surface(Carbon,9,4,[&](double U,double V){return Canopy(U,.539+.196*J+.104*V)-Z*.021;},[](double,double){return -Z;});
            }
            for (double U:{0.,1.}) M.Rod(Carbon,Canopy(U,0),Canopy(U,1),.034);
            M.Rod(Alloy,Canopy(.382,.122),P(.27,D*.526,.973),.024);
            M.Rod(Gun,Canopy(.346,.684),P(.27,D*.526,.973),.011);
            M.Rod(Grey,Canopy(.455,.861),P(.112,0,H+.408),.005);
            M.Rod(Carbon,P(.112,0,H+.408),P(.084,0,H),.012);
        }
        M.Loft(Paint,{{-1.017,.666,.068,.072},{-.837,.684,.168,.127},
            {-.463,.711,.228,.194},{-.267,.811,.193,.174},{-.066,.897,.11,.137}},.937,18);
        M.Rod(Carbon,P(-.716,0,H-.086),P(.774,0,H+.074),.024);
        M.Rod(Carbon,P(-.192,0,1.037),P(-.398,0,H),.026);
        for (double S:{-1.,1.})
        {
            M.Bar(Leather,P(-.786,S*.111,.713),P(-.289,S*.179,.834),.059,.043);
            M.Bar(Carbon,P(-.341,S*.133,.723),P(.003,S*.16,1.166),.039,.036);
            M.Rod(Bright,P(-.267,S*.184,.911),P(-.398,0,H),.013);
            M.Rod(Alloy,P(.27,S*.507,.976),P(.836,0,H+.091),.009,5);
            M.Rod(Alloy,P(.27,S*.507,.976),P(-.581,0,H+.069),.009,5);
            M.Rod(Accent,P(.269,S*.329,.973),P(.269,S*.487,.973),.034);
        }
        M.Rod(Rubber,P(.27,-.559,.973),P(.27,.559,.973),.029);
        M.Rod(Gun,P(.01,0,H),P(-.152,0,1.198),.026);
        Rider(Add(Occupant),Carbon,P(-.278,0,.733),P(.102,0,1.28),P(.27,.359,.973),P(-.614,.094,.439));
        Eye=P(.206,0,1.32);
        return;
    }
    if (Spec.Kind==EKind::Heli)
    {
        M.Loft(Paint,{{-A+.11,1.767,.082,.121},{-A*.51,1.685,.172,.192},{-A*.178,1.373,.398,.345},
            {A*.039,1.281,B*.686,.537},{A*.348,1.134,B*.863,.718},{A*.583,1.069,B*.893,.639},
            {A*.825,1.066,B*.661,.478},{A*.893,1.147,B*.444,.311},{A*.923,1.164,.23,.177}},.81);
        Glasswork.Loft(Glass,{{-.013,1.727,.447,.241},{A*.21,1.657,.981,.647},{A*.432,1.53,1.101,.913},
            {A*.628,1.51,1.099,.886},{A*.823,1.42,.829,.651},{A*.917,1.388,.444,.339},{A*.939,1.361,.231,.196}},.86);
        M.Loft(Paint,{{-.643,2.009,.43,.175},{.069,2.156,.777,.381},{1.06,2.284,.863,.346},
            {1.529,2.339,.613,.226},{1.968,2.337,.293,.141}},.72);
        M.Foil(Paint,P(-A,0,1.481),P(-A+.943,0,1.63),P(-A+.287,0,H-.354),P(-A-.126,0,H-.331),.111,Y);
        M.Rod(Scarlet,P(-A+.032,0,H-.327),P(-A+.032,0,H-.223),.067,12);
        P Mast(1.199,0,H-.159);
        M.Rod(Grey,Mast-Z*.543,Mast,.135,14);
        M.Rod(Carbon,Mast-Z*.169,Mast+Z*.096,.246,12);
        FMesh& Blades=Add(MainRotor,Mast);
        for (int I=0;I<4;++I)
        {
            FQuat Q(Z,Tau*I/4.);
            Blades.Bar(Grey,O,Q.RotateVector(X*.841),.119,.057);
            Blades.Foil(Carbon,Q.RotateVector(P(.543,-.126,0)),Q.RotateVector(P(.543,.123,0)),
                Q.RotateVector(P(4.697,.111,.072)),Q.RotateVector(P(4.697,-.201,.072)),.032);
            Blades.Bar(Amber,Q.RotateVector(P(4.532,-.038,.081)),Q.RotateVector(P(4.629,-.038,.081)),.314,.041);
        }
        P Tail(-A+.284,-.201,2.096);
        M.Rod(Alloy,Tail,Tail+Y*.314,.102,10);
        FMesh& Fan=Add(TailRotor,Tail);
        for (int I=0;I<4;I++)
        {
            P Dir=FQuat(Y,Tau*I/4.).RotateVector(X);
            Fan.Bar(Carbon,O,Dir*.789,.043,.102);
            Fan.Bar(Amber,Dir*.691,Dir*.789,.047,.108);
        }
        M.Rod(Carbon,P(A*.591,0,2.426),P(A*.836,0,2.058),.039);
        M.Rod(Carbon,P(A*.836,0,2.058),P(A*.936,0,1.302),.039);
        for (double D:{-1.,1.})
        {
            M.Rod(Gun,P(1.24,D*.989,1.054),P(1.55,D*1.059,2.012),.051);
            if (M.Entry) HistoricGrid::Number(M,P(-A+.274,D*.072,2.435),Y*D,Z,.187,M.Entry,Carbon);
            M.Rod(Gun,P(1.55,D*1.059,2.012),P(1.983,D*.72,2.312),.041);
            M.Rod(Carbon,P(2.927,D*1.094,1.129),P(2.629,D*1.073,1.961),.052);
            M.Rod(Carbon,P(2.629,D*1.073,1.961),P(2.466,D*.656,2.343),.052);
            M.Rod(Gun,P(1.321,D*1.079,1.157),P(2.916,D*1.086,1.156),.053);
            M.Rod(Alloy,P(.238,D*.732,2.316),P(-.545,D*.669,2.371),.167,14);
            M.Rod(Black,P(-.559,D*.669,2.371),P(-.572,D*.669,2.371),.134,14);
            M.Rod(Carbon,P(-.377,D*1.129,.072),P(3.071,D*1.129,.072),.064);
            M.Rod(Carbon,P(3.071,D*1.129,.072),P(3.383,D*1.129,.271),.064);
            for (double I:{.273,2.711}) M.Rod(Grey,P(I,D*.476,.991),P(I,D*1.129,.072),.048);
            M.Foil(Accent,P(-A+.738,0,1.636),P(-A+1.191,0,1.714),P(-A+.768,D*1.258,1.733),P(-A+.479,D*1.258,1.72),.047);
            M.Sphere(D>0?Ice:Scarlet,P(-A+.609,D*1.266,1.712),P(.078,.062,.045),10);
            M.Bar(Accent,P(-A+.194,D*.1,1.798),P(-.758,D*.352,1.571),.061,.069);
        }
        M.Sphere(Ice,P(3.997,0,.879),P(.143,.172,.084),12);
        M.Press(Carbon,P(2.153,0,1.461),P(.247,1.919,1.077),.094,.617);
        M.Press(Leather,P(2.914,0,1.594),P(1.536,1.716,.174),.061,.718);
        M.Press(Leather,P(1.994,0,1.548),P(.207,1.731,.842),.049,.361);
        M.Ring(Grey,Mast-Z*.233,Z,.217,.093,20,8);
        M.Ring(Alloy,Mast+Z*.061,Z,.261,.036,20,6);
        for (int I=0;I<4;I++)
        {
            const FQuat Q(Z,Tau*I/4.);
            M.Rod(Bright,Mast+Q.RotateVector(P(.269,.036,-.381)),Mast+Q.RotateVector(P(.124,.197,-.109)),.026,8);
            Blades.Rod(Alloy,Q.RotateVector(X*.163),Q.RotateVector(X*.674),.081,10);
            Blades.Rod(Carbon,Q.RotateVector(P(.213,.077,-.136)),Q.RotateVector(P(.576,.049,.041)),.022,8);
            Blades.Rod(Accent,Q.RotateVector(X*.394),Q.RotateVector(X*.467),.083,10);
        }
        for (double S:{-1.,1.})
        {
            M.Rod(Gun,P(.177,S*.477,2.041),P(-.562,S*.701,2.377),.209,16);
            M.Ring(Bright,P(-.54,S*.685,2.396),X,.179,.019,18,6);
            M.Rod(Shadow,P(-.581,S*.68,2.394),P(-.594,S*.68,2.394),.143,16);
            M.Rod(Alloy,P(2.081,S*1.049,1.186),P(2.273,S*1.126,1.189),.023);
            M.Rod(Grey,P(2.273,S*1.126,1.189),P(2.473,S*1.126,1.189),.023);
            M.Rod(Alloy,P(2.473,S*1.126,1.189),P(2.541,S*1.043,1.189),.023);
            M.Bar(Carbon,P(1.246,S*1.019,1.113),P(3.173,S*1.031,1.083),.041,.143);
            M.Bar(Accent,P(1.169,S*1.019,1.131),P(3.074,S*1.052,1.096),.044,.051);
            M.Bar(Paint,P(3.074,S*1.049,1.109),P(3.975,S*.653,1.048),.113,.167);
            M.Rod(Carbon,P(2.466,S*.656,2.343),P(2.727,S*.413,2.387),.033);
            M.Rod(Carbon,P(2.727,S*.413,2.387),P(3.414,S*.572,2.047),.033);
            M.Rod(Carbon,P(3.414,S*.572,2.047),P(3.943,S*.514,1.133),.037);
            M.Rod(Alloy,P(3.972,S*.647,1.046),P(3.959,S*.371,1.088),.061);
            M.Rod(Bright,P(1.743,S*1.131,.998),P(1.971,S*1.119,.991),.021);
            M.Bar(Paint,P(1.196,S*.967,1.097),P(.297,S*.916,1.17),.076,.161);
            M.Rod(Gun,P(.336,S*1.117,.076),P(.521,S*1.266,.312),.029);
            M.Rod(Gun,P(.521,S*1.266,.312),P(2.444,S*1.266,.312),.036);
            M.Rod(Gun,P(2.444,S*1.266,.312),P(2.717,S*1.119,.071),.029);
            M.Bar(Rubber,P(1.336,S*1.264,.323),P(2.439,S*1.264,.323),.161,.071);
            M.Rod(Gun,P(2.977,S*.998,1.109),P(3.481,S*1.213,.989),.019);
            M.Press(Paint,P(3.483,S*1.211,1.027),P(.139,.196,.177),.047);
            M.Press(Glass,P(3.419,S*1.211,1.027),P(.023,.149,.127),.009);
            M.Sphere(S>0.?FFinish(72,234,156,EMat::Lamp):Scarlet,P(1.706,S*1.166,.986),P(.074,.047,.041),12);
            for (int I=0;I<4;I++)
            {
                const P Louver(.557+.122*I,S*.789,2.431);
                M.Bar(Shadow,Louver,Louver+P(.063,S*.091,-.163),.059,.053);
            }
        }
        M.Rod(Grey,P(3.562,0,.736),P(3.582,0,.519),.109,14);
        M.Sphere(Carbon,P(3.608,0,.556),P(.189,.189,.186),18);
        M.Rod(Gun,P(3.642,0,.516),P(3.791,0,.471),.128,14);
        M.Rod(Ice,P(3.786,0,.472),P(3.808,0,.466),.098,14);
        M.Rod(Carbon,P(-.284,0,2.397),P(-.623,0,2.851),.021);
        M.Sphere(Scarlet,P(-.623,0,2.853),P(.053,.053,.047),10);
        Cabin(1.001,1.464,1.954,2.72,3.518);
        GlazedCabin(.964,1.373,2.189);
        return;
    }

    if (Spec.Kind==EKind::Jet) Hangar::Interceptor(*this,M,Glasswork);
    else Hangar::Racer(*this,M,Glasswork);
}
}
