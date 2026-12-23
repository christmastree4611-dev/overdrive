#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Curb(FVector P,FVector Out,int32 Style)
{
    const FVector Side=Right(Out),Along=Side*87.92;
    const FVector Lip=P+Out*.245-Up(.135);
    // Preserve the sidewalk's 13.5 cm rise. A short bevel gives tyres a
    // continuous contact normal when cutting across the edge at an angle.
    D.Floor(P-Along,Lip-Along,Lip+Along,P+Along);
    if(!Owner) return;
    const int32 Saved=Detail;
    Detail=1;
    const FColor Pale=RGB(0xDCDCD1),Gray=RGB(0x929898),Iron=RGB(0x374351);
    const FColor Coral=RGB(0xDB4F39),Amber=RGB(0xF4B640);
    const FColor Stone=Mix(Pale,Gray,(Style%5)*.065);
    const FVector Gutter=Lip+Out*.143+Up(.009);
    const FVector Cap=P-Out*.198+Up(.006);
    RoadLine(Gutter-Along,Gutter+Along,.302,RGB(0x707679));
    RoadLine(Cap-Along,Cap+Along,.421,Stone);
    Quad(P-Along,Lip-Along,Lip+Along,P+Along,Shade(Stone,.79),EMat::Road);
    for(double S:{-1.,1.})
    {
        const FVector A=Side*(S*73.),B=Side*(S*87.86);
        const FColor Color=Style%3 ? Coral:Amber;
        RoadLine(Cap+A+Up(.015),Cap+B+Up(.015),.431,Color);
        const FVector U=S<0.?B:A,V=S<0.?A:B;
        Quad(P+U+Up(.012),Lip+U+Up(.012),Lip+V+Up(.012),P+V+Up(.012),Color,EMat::Road);
    }
    Detail=2;
    // Saw cuts, recessed drain slots and fluted service covers are deliberately
    // culled early. Their large silhouettes remain on the mid-distance batch.
    for(int32 K=-28;K<=28;++K)
    {
        const FVector Cut=P+Side*(K*3.046)+Up(.029);
        Stripe(Cut-Out*.39,Cut,.026,Gray);
    }
    for(double S:{-1.,1.})
    {
        const FVector C=Gutter+Side*(S*52.)+Out*.162+Up(.022);
        Stripe(C-Side*.78,C+Side*.78,.58,Iron);
        for(int32 K=-5;K<=5;++K)
        {
            const FVector Slot=C+Side*(K*.135)+Up(.016);
            Stripe(Slot-Out*.25,Slot+Out*.25,.055,RGB(0x66737B));
        }
        const FVector Pad=P-Out*1.02+Side*(S*85.81)+Up(.012);
        Stripe(Pad-Side*1.46,Pad+Side*1.46,1.04,Amber);
        for(int32 K=-3;K<=3;++K)
        {
            const FVector Bar=Pad+Side*(K*.37)+Up(.015);
            Stripe(Bar-Out*.46,Bar+Out*.46,.09,RGB(0xCF812D));
        }
    }
    if(Style%2==0)
    {
        const FVector C=Gutter+Out*1.75+Side*(Style%3 ? -20.:27.)+Up(.013);
        Ring(C,0.,.62,Iron,20);
        Ring(C+Up(.009),.42,.097,RGB(0x66737B),20);
        for(int32 K=-2;K<=2;++K)
        {
            const FVector Bar=C+Out*(K*.117)+Up(.021);
            Stripe(Bar-Side*.28,Bar+Side*.28,.039,RGB(0x60666C));
        }
    }
    Detail=Saved;
}

void FCity::Bench(FVector P,FVector Out)
{
    const FVector Side=Right(Out);
    const FColor Wood=RGB(0xC18256), Iron=RGB(0x2C424E);
    for(double R:{-1.,1.})
    {
        const FVector F=P+Side*R;
        Box(F+Up(.2),FVector(.14,.46,.4),Iron,EMat::Matte,Side);
        Box(F-Out*.29+Up(.56),FVector(.11,.12,.91),Iron,EMat::Matte,Side);
    }
    for(int32 I=0;I<3;++I)
        Box(P+Out*((I-1)*.19)+Up(.46),FVector(2.6,.17,.085),Wood,EMat::Matte,Side);
    Box(P-Out*.34+Up(.83),FVector(2.6,.11,.33),Wood,EMat::Matte,Side);
}

void FCity::Parasol(FVector P,double H,FColor Cloth)
{
    const FVector Peak=P+Up(H);
    Pole(P,Peak,.046,.032,RGB(0xD9C28C),5);
    for(int32 I=0;I<10;++I)
    {
        const FVector A=Peak+Az(.2*PI*I)*(.61*H)-Up(.17*H);
        const FVector B=Peak+Az(.2*PI*(I+1))*(.61*H)-Up(.17*H);
        const FColor C=I%2 ? Cloth : RGB(0xF6E7D6);
        Tri(Peak,A,B,C);
        Quad(A,B,B-Up(.052*H),A-Up(.052*H),C);
    }
}

void FCity::Bistro(FVector Base,FVector Out,FVector Facade,FColor Hue)
{
    const int32 Saved=Detail;
    const FVector Along=Right(Out),C=Base+Out*38.86+Up(.01);
    const FColor Linen=RGB(0xF6DFAE),Black=RGB(0x263244),Brick=RGB(0xA4533B);
    const FColor Flowers=RGB(0xFB7F86);
    Detail=1;
    // A usable walking aisle runs along the shop fronts and the kerb.
    // The terrace fittings separate into small pieces when struck.
    for(int32 I=-2;I<=2;++I)
        Loose(C+Along*(4.35*I),EProp::Cafe,Along,TEXT(""),I%2?Hue:Brick,I%2?0.:1.);
    for(double S:{-1.,1.})
    {
        Loose(C+Along*(S*11.41),EProp::Urn,Along,TEXT(""),Flowers);
        Loose(C+Along*(S*12.75)+Out*1.36,EProp::Menu,Along,TEXT(""),Hue);
    }
    if(Owner)
    {
        const FVector Edge=C+Out*1.69;
        for(double S:{-1.,1.})
        {
            const FVector Foot=Edge+Along*(S*11.92);
            Pole(Foot,Foot+Up(4.24),.079,.069,Black,6,EMat::Metal);
            Pole(Foot+Up(4.16),Facade+Along*(S*11.92)+Up(5.1),.053,.053,Black,5);
            Pole(Foot+Up(4.21),Foot+Up(4.32),.13,.08,Linen,6,EMat::Lamp);
            Stripe(C+Out*(S*1.88)-Along*11.94+Up(.016),C+Out*(S*1.88)+Along*11.94+Up(.016),.12,Brick);
            for(int32 I=0;I<2;++I)
            {
                const FVector Pad=C+Along*(S*(5.91+I*6.01))+Out*1.6;
                D.StreetLight(Pad+Up(3.48),RGB(0xFFB766),74.f,9.5f);
            }
        }
        const auto String=[&](int32 J)
        {
            const double T=J/28.;
            return Edge+Along*(23.84*T-11.92)+Up(4.18-2.06*T*(1.-T));
        };
        Detail=2;
        for(int32 J=1;J<=28;++J)
        {
            const FVector A=String(J-1),B=String(J),Bulb=(A+B)*.5;
            Pole(A,B,.025,.025,Black,4);
            Pole(Bulb,Bulb-Up(.14),.053,.059,Black,4);
            Pole(Bulb-Up(.14),Bulb-Up(.24),.051,.111,J%5?Linen:Hue,6,EMat::Lamp);
            Pole(Bulb-Up(.24),Bulb-Up(.37),.111,.013,J%5?Linen:Hue,6,EMat::Lamp);
        }
    }
    Detail=Saved;
}

void FCity::Sidewalk(FVector P,FVector Out,int32 Style,bool bTerrace)
{
    const int32 Save=Detail;
    Detail=2;
    const FColor Iron=RGB(0x364853),Bright=RGB(0xDDE2D3),Mint=RGB(0x27B6A4);
    const FColor Red=RGB(0xE3452B),Yellow=RGB(0xECA835),Ocean=RGB(0x316A94);
    const FVector Side=Right(Out);
    const auto Point=[&](double Across,double In,double Z)
    {
        return P+Side*Across-Out*In+Up(Z);
    };

    // Break the pavement into small occupied areas, leaving a clear walking line.
    Loose(Point(-32.,3.4,0.),EProp::Bench,Side);
    Loose(Point(-34.6,3.4,0.),EProp::Waste,Side);
    for(double S:{-1.,1.})
        Loose(Point(76.*S,2.,0.),EProp::Post);
    Loose(Point(67.,2.3,0.),EProp::Hydrant,Side);
    if(!Owner) { Detail=Save; return; }

    if(Style%4==0)
    {
        // Sheltered transit stop, lit line number and a schematic map.
        const FVector C=Point(30.,3.,0.);
        const FVector Stop=Point(30.,-2.13,-.119);
        const FColor Ochre=RGB(0xECAF45);
        for(double S:{-1.,1.})
        {
            const FVector Edge=Stop+Side*(S*10.12);
            RoadLine(Edge-Out*1.39,Edge+Out*1.36,.19,Ochre);
            RoadLine(Edge+Out*1.37,Edge-Out*1.39+Side*(S*3.38),.19,Ochre);
            RoadLine(Stop+Out*(S*1.39)-Side*10.12,Stop+Out*(S*1.39)+Side*10.12,.18,Ochre);
        }
        Letters(Stop,-Out,Side*2.97,FVector::UpVector,TEXT("BUS"),.84,Ochre,EMat::Matte);
        for(int32 K=-2;K<=2;++K)
        {
            const FVector Q=Stop+Side*(K*1.49);
            for(double S:{-1.,1.})
                RoadLine(Q+Side*(S*5.86)+Out*.97,Q+Side*(S*5.86+.89)-Out*.97,.16,Ochre);
        }
        Box(C+Up(3.),FVector(7.9,2.55,.25),Iron,EMat::Matte,Side,true);
        Box(C+Up(2.86)+Out*.94,FVector(7.8,.32,.065),Mint,EMat::Lamp,Side,true);
        for(double S:{-1.,1.}) Box(C+Side*(3.62*S)+Up(1.5),FVector(.19,.21,3.),Iron);
        Box(C-Out*1.12+Up(1.32),FVector(7.5,.11,2.62),Ocean,EMat::Glass,Side);
        Box(C+Side*3.5+Up(1.39),FVector(.14,2.03,2.72),Iron,EMat::Matte,Side);
        Board(C+Out*1.27+Up(3.04),Out,7.91,.83,TEXT("AURORA / 07"),Iron,Bright);
        const FVector MapCenter=C+Side*3.35+Up(1.58);
        Box(MapCenter,FVector(.07,1.65,1.95),Bright,EMat::Matte,Side);
        Box(MapCenter-Side*.08+Up(.59),FVector(.07,1.46,.21),Ocean,EMat::Matte,Side);
        for(int32 J=0;J<5;++J)
            Box(MapCenter-Side*.08+Up(.30-J*.22),FVector(.07,1.42-J*.08,.09),J%2?Red:Mint,EMat::Matte,Side);
        Bench(C+Out*.1,Out);
    }
    else
    {
        // Low concrete planters with tropical leaves.
        const FVector Center=Point(33.,3.6,0.);
        Box(Center+Up(.36),FVector(6.9,1.35,.72),RGB(0xC5BEB1),EMat::Matte,Side);
        Box(Center+Up(.72),FVector(6.52,1.18,.12),RGB(0x574941),EMat::Matte,Side);
        for(int32 I=-3;I<=3;++I)
        {
            const FVector Root=Center+Side*I+Up(.74);
            for(int32 J=0;J<7;++J)
            {
                const FVector F=Az(J*2.399+I*1.5);
                const FVector W=Right(F)*.19;
                const FVector T=Root+F*(.26+.055*J)+Up(.74+.19*FMath::Sin(.6*I+J));
                Tri(Root-W,Root+W,T,J%2?RGB(0x85A936):RGB(0x3F863E));
            }
        }
    }
    if(bTerrace&&Style%3==0)
    {
        for(double A:{-54.,-49.})
        {
            const FVector Table=Point(A,6.6,0.);
            Parasol(Table,2.69,Style%2?Red:Yellow);
            Box(Table+Up(.92),FVector(1.48,1.48,.12),Bright);
            for(double S:{-1.,1.})
            {
                Box(Table+Side*(1.13*S)+Up(.3),FVector(.51,.51,.61),Iron);
                Box(Table+Side*(1.13*S)+Up(.64),FVector(.59,.59,.11),Yellow);
            }
        }
    }
    Detail=Save;
}

void FCity::Roof(FVector P,FVector Size,int32 Style)
{
    if(!Owner) return;
    const int32 Save=Detail;
    Detail=1;
    const FColor Vent=RGB(0x8B959A),Metal=RGB(0xB9B9B4),Dark=RGB(0x384858);
    const FVector Unit=P+FVector(Size.X*.37,Size.Y*.26,.63);
    for(int32 K=0;K<3;++K)
    {
        const FVector Panel=Unit+FVector(0.,-K*4.8,0.);
        Box(Panel,FVector(3.2,4.3,1.26),Vent);
        Box(Panel+Up(.71),FVector(3.28,4.32,.19),Metal);
        Ring(Panel+Up(.82),.33,.83,Dark,10);
    }
    for(double S:{-1.,1.})
    {
        Box(P+FVector(S*Size.X*.5,0.,.34),FVector(.39,Size.Y,.68),Metal);
        Box(P+FVector(0.,S*Size.Y*.5,.34),FVector(Size.X,.39,.68),Metal);
    }
    if(Style==0||Style==2)
    {
        const FVector Base=P-FVector(Size.X*.36,Size.Y*.11,0.);
        for(int32 I=0;I<4;++I)
        {
            const FVector Q=Base+FVector(0.,I*5.4,.51);
            Box(Q,FVector(7.,3.8,.23),Dark,EMat::Glass);
            for(int32 U=-3;U<=3;++U)
                Box(Q+FVector(U,0.,.124),FVector(.08,3.84,.05),Metal);
        }
    }
    else
    {
        const FVector Tower=P-FVector(Size.X*.37,Size.Y*.35,0.);
        Pole(Tower,Tower+Up(6.1),.27,.16,Dark,6);
        Pole(Tower+Up(4.),Tower+Up(4.35),1.47,1.37,Metal,8);
        Pole(Tower+Up(4.35),Tower+Up(4.56),1.37,.12,Metal,8);
        Box(Tower+Up(6.18),FVector(.28,.28,.24),RGB(0xDC472C),EMat::Lamp);
    }
    Detail=Save;
}
}
