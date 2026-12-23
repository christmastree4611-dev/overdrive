#include "VehicleDesign.h"

namespace OD::Coachwork {
void FDesign::DragCanopy()
{
    FMesh& M=Parts[0]->Mesh;
    const bool Moto=Spec.Kind==EKind::Bike;
    const double Size=Moto?.621:1.;
    M.Block(Rubber,P(-A-.062,0,.687),P(.218,.539*Size,.302*Size));
    M.Block(Amber,P(-A-.177,0,.687),P(.041,.15,.287*Size));
    FMesh& Canopy=Add(Parachute,P(-A-.13,0,.677));
    for (int I=0;I<12;I++)
    {
        auto Panel=[&](double T,double U)
        {
            double Theta=(I+T)*Tau/12.;
            double R0=(.238+1.329*U+.079*FMath::Sin(T*Half))*Size;
            return P((-4.71+.703*U*U)*Size,R0*FMath::Cos(Theta),1.063*Size+R0*FMath::Sin(Theta));
        };
        Canopy.Surface(I%2?Carbon:Paint,4,8,Panel,[](double,double){return -X;});
        Canopy.Rod(White,O,Panel(0.,1.),.008,5);
    }
}

void FDesign::Equipment()
{
    FMesh& M=Parts[0]->Mesh;
    const double Skin=.94*B;
    const double Belt=FMath::Max(H*.614,R*2.02);
    if (Kit>=2)
    {
        const FFinish Strip=Kit==4?FFinish(178,71,241,EMat::Neon):Kit==2?Ice:Orange;
        for (double D:{-1.,1.})
        {
            double T=W-R-.021;
            double Z0=Is(TEXT("coupe"))?.174:Knobby()?.329:.135;
            if (!Options.Glow) M.Rod(Strip,P(-T,D*Skin,Z0),P(T,D*Skin,Z0),.011,6);
            if (Kit==4)
            {
                M.Bar(Carbon,P(-T,D*Skin,Z0-.024),P(T,D*Skin,Z0-.024),.123,.034);
                for (double Axle:{W,-W})
                {
                    M.Surface(Trim,24,3,[&](double U,double V)
                    {
                        double Angle=U*Half;
                        double Radius=R+.064+.056*V;
                        return P(Axle+Radius*FMath::Cos(Angle),D*(B+.038-.169*V),R+Radius*FMath::Sin(Angle));
                    },[&](double,double){return Y*D+Z;});
                }
            }
        }
    }

    if (Is(TEXT("muscle")) || Is(TEXT("drag")))
    {
        M.Loft(Carbon,{{A*.361,Belt+.063,.168,.039},{A*.537,Belt+.102,.251,.076},
            {A*.719,Belt+.084,.21,.057}},.51,16);
        M.Block(Grey,P(A*.722,0,Belt+.089),P(.022,.351,.067));
        M.Block(Black,P(A*.731,0,Belt+.087),P(.023,.305,.036));
        for (double D:{-1.,1.})
        {
            M.Bar(Alloy,P(-W+R+.056,D*Skin,.242),P(W-R-.056,D*Skin,.242),.024,.044);
            for (int J=0;J<3;J++)
            {
                P P0(W-R-.105-.066*J,D*B*.968,.434);
                M.Bar(Carbon,P0,P0+P(.081,0,.16),.018,.021);
            }
        }
    }
    if (Is(TEXT("rally")))
    {
        for (double D:{-1.,1.})
        {
            for (double Axle:{-W,W})
                M.Block(Red,P(Axle-R-.047,D*B*.861,R*.731),P(.022,.248,R*.889),FRotator(-12,0,0));
            M.Bar(Carbon,P(.168,D*.621,H-.051),P(.311,D*.632,H+.053),.025,.025);
        }
        M.Rod(Carbon,P(-.429,0,H),P(-.694,0,H+.492),.009);
    }
    if (Is(TEXT("police")))
    {
        for (double D:{-1.,1.})
        {
            M.Rod(Rubber,P(A+.092,D*.319,.19),P(A+.094,D*.319,.664),.039);
            M.Rod(Carbon,P(A-.023,D*.306,.271),P(A+.118,D*.319,.271),.029);
            M.Rod(Carbon,P(A-.023,D*.306,.639),P(A+.118,D*.319,.639),.029);
            M.Sphere(Alloy,P(.883,D*.743,1.041),P(.072,.083,.082),10);
            M.Sphere(Ice,P(.937,D*.743,1.041),P(.031,.061,.061),10);
            Add(D>0?BeaconRed:BeaconBlue).Block(D>0?RedHot:Plasma,P(A+.039,D*.214,.35),P(.056,.12,.039));
        }
        for (double U:{.314,.538}) M.Rod(Gun,P(A+.111,-.424,U),P(A+.111,.424,U),.026);
    }
    if (Is(TEXT("suv"))||Is(TEXT("pickup"))||Is(TEXT("monster")))
    {
        bool SUV=Is(TEXT("suv")),Monster=Is(TEXT("monster"));
        double Rack=Monster?.936:B*.79;
        double Forward=Monster?.412:A*.163;
        double Rear=Monster?-.584:SUV?-.61*A:-.157*A;
        for (double D:{-1.,1.})
        {
            for (double T:{Forward,Rear})
            {
                M.Rod(Rubber,P(T,D*Rack*.827,H-.183),P(T,D*Rack,H+.073),.043);
            }
            M.Rod(Carbon,P(Rear,D*Rack,H+.073),P(Forward,D*Rack,H+.073),.036);
        }
        for (int I=0; I<5; I++)
        {
            double T=Lerp(Rear,Forward,I*.25);
            M.Rod(Gun,P(T,-Rack,H+.059),P(T,Rack,H+.059),.023);
        }
        M.Block(Rubber,P(Forward,0,H+.109),P(.194,Rack*1.65,.119));
        for (int I=-6;I<=6;I++)
            M.Block(Ice,P(Forward+.102,I*Rack*.117,H+.111),P(.026,Rack*.083,.069));
        if (SUV)
        {
            P Spare(-A-.179,0,Belt-.056);
            M.Rod(Gun,Spare+X*.234,Spare-X*.107,.214,16);
            M.Ring(Rubber,Spare,X,.323,.116,24,8);
            M.Ring(Alloy,Spare-X*.102,X,.228,.033,24,6);
            for (int I=0;I<6;I++)
                M.Bar(Grey,Spare-X*.108,Spare-X*.108+FQuat(X,I*Tau/6.).RotateVector(Z*.219),.049,.049);
            M.Rod(Alloy,Spare-X*.122,Spare-X*.149,.069,10);
        }
        else
        {
            for (double D:{-1.,1.})
            {
                M.Rod(Gun,P(-.402*A,D*Rack,Belt),P(-.402*A,D*Rack,H-.153),.062);
                M.Rod(Gun,P(-.739*A,D*Rack,Belt),P(-.402*A,D*Rack,H-.153),.061);
            }
            M.Rod(Carbon,P(-.402*A,-Rack,H-.153),P(-.402*A,Rack,H-.153),.062);
        }
    }
    if (Is(TEXT("rocket")))
    {
        for (double D:{-1.,1.})
        {
            M.Loft(Carbon,{{-A+.142,Belt+.097,.173,.121,D*.687},
                {-A*.676,Belt+.241,.134,.168,D*.659},{-.939,Belt+.229,.059,.078,D*.544}},.763,16);
            M.Foil(Paint,P(-A+.098,D*.636,Belt+.119),P(-A*.489,D*.684,Belt+.189),
                P(-A*.824,D*.889,H+.112),P(-A*.943,D*.886,H+.138),.049,Y);
            M.Bar(Ice,P(-A+.199,D*.799,Belt+.221),P(-A*.693,D*.806,Belt+.309),.037,.031);
        }
    }
    if (Is(TEXT("amphicar")))
    {
        for (double D:{-1.,1.})
        {
            double Y0=.624*D;
            P C(-A-.049,Y0,.351);
            M.Rod(Gun,C+X*.162,C-X*.134,.156,18);
            M.Ring(Alloy,C-X*.136,X,.157,.017,18,6);
            M.Rod(Shadow,C-X*.132,C-X*.142,.131,14);
            M.Rod(Rubber,P(-A+.446,D*B,.813),P(A-.673,D*B,.741),.074);
            M.Bar(Orange,P(-.891,D*(B+.061),.811),P(.859,D*(B+.061),.771),.026,.041);
            M.Block(Gun,P(-.251,D*.583,H-.041),P(1.271,.119,.103));
        }
        M.Block(Carbon,P(-.973,0,H-.079),P(.361,.869,.186));
        M.Rod(Grey,P(-1.123,.221,H-.106),P(-1.123,.221,H+.352),.042);
        M.Rod(Orange,P(-1.123,.221,H+.352),P(-1.123,.221,H+.421),.054,10);
    }
    if (Spec.Ability==TEXT("wings"))
    {
        for (double D:{-1.,1.})
        {
            P Root(.596,D*Skin*.889,Belt-.177);
            M.Loft(Gun,{{-W+.146,Belt-.116,.108,.091,D*B*.94},{.401,Belt-.178,.126,.136,D*B*.928},
                {.79,Belt-.139,.093,.086,D*B*.91}},.514,16);
            M.Rod(Plasma,P(-W+.257,D*(B+.042),Belt-.131),P(.654,D*(B+.042),Belt-.151),.013);
            FMesh& Wing=Add(D<0?WingL:WingR,Root);
            Wing.Foil(Paint,P(-1.022,0,0),P(.382,0,0),P(-.547,D*2.58,.174),P(-.93,D*2.58,.166),.081);
            Wing.Foil(Carbon,P(-1.056,0,0),P(-.798,0,0),P(-.828,D*2.561,.171),P(-.949,D*2.561,.163),.086);
            Wing.Foil(Accent,P(-.92,D*2.481,.128),P(-.547,D*2.481,.18),P(-.716,D*2.634,.451),P(-.931,D*2.634,.489),.032,Y);
            Wing.Bar(Ice,P(.16,D*.543,.048),P(-.592,D*2.562,.198),.043,.026);
            M.Rod(Gun,P(-A+.174,D*.516,Belt-.411),P(-A-.074,D*.516,Belt-.411),.127,16);
            M.Rod(Plasma,P(-A-.074,D*.516,Belt-.411),P(-A-.081,D*.516,Belt-.411),.094,14);
        }
    }
    if (Spec.Ability==TEXT("magnet"))
    {
        FMesh& Pulse=Add(Magnetic);
        for (double D:{-1.,1.})
        {
            M.Block(Carbon,P(0,D*Skin,.292),P(2.*(W-R),.243,.281));
            for (int I=-4;I<=4;I++)
            {
                P Point(I*.187,D*(Skin+.127),.304);
                M.Block(Grey,Point,P(.139,.041,.221),FRotator(21,0,0));
                Pulse.Block(Plasma,Point,P(.143,.049,.233),FRotator(21,0,0));
            }
            M.Block(Plasma,P(0,D*(Skin+.145),.276),P(2.*(W-R),.024,.03));
            M.Foil(Paint,P(-A*.933,D*.782,Belt-.017),P(-A*.536,D*.714,Belt+.163),
                P(-A*.81,D*.899,H+.023),P(-A*.958,D*.91,H+.066),.044,Y);
        }
    }
    if (Spec.Ability==TEXT("chute"))
    {
        DragCanopy();
        M.Block(Alloy,P(.643*A,0,Belt+.218),P(.624,.499,.162));
        FMesh& Scoop=Add(Outside);
        Scoop.Block(Carbon,P(.659*A,0,Belt+.356),P(.684,.551,.141));
        for (int I=-1;I<=1;I++)
        {
            P C(.659*A+.341,I*.169,Belt+.361);
            Scoop.Ring(Bright,C,X,.066,.009,14,5);
            Scoop.Rod(Red,C,C+X*.015,.056,14);
        }
        for (double D:{-1.,1.})
        {
            P Tail(-A-.651,D*.477,.108);
            M.Rod(Alloy,Tail,P(-A+.241,D*.418,.349),.027);
            M.Rod(Gun,Tail,P(-A+.07,D*.611,.159),.023);
            M.Rod(Rubber,Tail-Y*.047,Tail+Y*.047,.087,12);
        }
    }
}
}
