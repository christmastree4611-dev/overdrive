#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FPromenade
{
    FCity& City;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Gold=RGB(0xD69248),Ink=RGB(0x182337),Steel=RGB(0x3D5163),Bronze=RGB(0x945332);
    const FColor Jade=RGB(0x285B53),Aqua=RGB(0x40E6DB),Rose=RGB(0xEA5363),Wine=RGB(0x912737);
    const FColor Cream=RGB(0xF3E7C8),Amber=RGB(0xFFB73E),Green=RGB(0x48814D),Glass=RGB(0x18404E);
    FRandomStream Plants{135791};
    explicit FPromenade(FCity& In):City(In){}

    // Guard-rail planters catch the sun along the edge of the terraces. Full
    // length boxes give a continuous silhouette with leaves culled separately.
    void Trough(FVector P,FVector Out,double Length,FColor Hue,bool Hanging)
    {
        const FVector Across=-Right(Out);
        City.Box(P+Up(.28),FVector(Length,.86,.56),Bronze,EMat::Matte,Across);
        City.Box(P+Up(.53),FVector(Length+.14,.91,.13),Cream,EMat::Matte,Across);
        City.Box(P+Up(.67),FVector(Length-.05,.72,.18),Jade,EMat::Matte,Across);
        const int32 Count=FMath::CeilToInt(Length*.81);
        for(int32 I=0;I<Count;++I)
        {
            const FVector Root=P+Across*(Length*((I+.5)/Count-.5))+Up(.63);
            const FColor Leaf=Shade(Green,Plants.FRandRange(.76f,1.35f));
            const FVector Bud=Root+Up(Plants.FRandRange(.32f,1.16f));
            City.Pole(Root,Bud,.58,.19,Leaf,5);
            if(I%2==0) City.Pole(Bud-Up(.22),Bud+Up(.13),.27,.12,Hue,5);
            if(Hanging&&I%3!=0)
            {
                const FVector Offset=Root+Out*.46;
                City.Pole(Offset+Up(.24),Offset-Up(Plants.FRandRange(.37f,1.65f)),
                          .39,.062,Shade(Leaf,.85),5);
            }
        }
    }

    void BoxOffice()
    {
        const FVector Center(-59.,-427.78,4.135);
        const FColor Velvet=RGB(0xA91A38),Lit=RGB(0xFFDA7B);
        City.Detail=1;
        City.Solid(Center+Up(1.74),FVector(6.94,3.57,3.48),Wine);
        City.Box(Center+Up(1.96),FVector(7.,3.65,1.77),Glass,EMat::Glass);
        City.Box(Center+Up(1.12),FVector(7.34,3.98,.15),Gold,EMat::Metal);
        City.Box(Center+Up(3.53),FVector(7.94,4.72,.38),Ink,EMat::Matte,East,true);
        City.Box(Center+Up(3.76),FVector(8.03,4.78,.13),Lit,EMat::Lamp);
        City.Board(Center+South*2.07+Up(3.09),South,7.78,.92,TEXT("TICKETS"),Ink,Lit);
        for(double Sign:{-1.,1.})
        {
            const FVector Side=East*Sign;
            const FVector W=Center+Side*1.74+South*1.86;
            City.Pole(W+South*.06+Up(1.94),W-South*.05+Up(1.94),.24,.24,Gold,12,EMat::Metal);
            City.Box(W+South*.06+Up(1.28),FVector(.62,.21,.22),Ink);
            City.Text(W+Up(2.56),South,Sign>0.?TEXT("01"):TEXT("02"),.35,Lit);
            const FVector Fence=Center+Side*3.44;
            for(double K:{-1.,0.,1.}) City.Pole(Fence+South*(1.83*K),Fence+South*(1.83*K)+Up(3.52),.09,.09,Gold,5);
            for(int32 I=0;I<=12;++I)
            {
                const FVector Bulb=Center+Up(3.51)+South*2.39+Side*(I*.319);
                City.Pole(Bulb,Bulb+South*.08,.083,.083,I%2?Lit:Rose,6,EMat::Lamp);
            }
            for(int32 J=0;J<2;++J)
            {
                const FVector Start=Fence+South*2.49+Side*(J*4.96);
                City.D.Wall(Start+South*2.93+Up(.47),FVector(.135,6.26,.94),East,false);
                for(int32 K=0;K<4;++K)
                {
                    const FVector Peg=Start+South*(K*1.95);
                    City.Pole(Peg,Peg+Up(.12),.29,.16,Ink,8);
                    City.Pole(Peg+Up(.08),Peg+Up(1.12),.07,.055,Gold,6,EMat::Metal);
                    City.Pole(Peg+Up(1.04),Peg+Up(1.23),.128,.094,Gold,7,EMat::Metal);
                    if(K==3) continue;
                    FVector A=Peg+Up(1.02);
                    for(int32 L=1;L<=5;++L)
                    {
                        const double T=L*.2;
                        const FVector B=Peg+South*(T*1.95)+Up(1.02-.95*T*(1.-T));
                        City.Pole(A,B,.048,.048,Velvet,5);
                        A=B;
                    }
                }
            }
            const FVector Column=Center+Side*15.72+South*1.07;
            City.Solid(Column+Up(1.82),FVector(2.91,.78,3.64),Ink);
            City.Box(Column+South*.45+Up(2.17),FVector(2.56,.15,2.46),Glass,EMat::Glass);
            City.Text(Column+South*.58+Up(2.94),South,TEXT("TODAY"),.32,Lit);
            for(int32 K=0;K<4;++K)
            {
                const FVector Time=Column+South*.58+Up(2.42-.38*K);
                City.Text(Time,South,*FString::Printf(TEXT("%d  30"),15+2*K),.18,K?Cream:Rose);
            }
            City.Loose(Column+Side*3.6+South*.61,EProp::Urn,East,TEXT(""),Rose);
            City.Loose(Column-Side*3.28+South*.61,EProp::Urn,East,TEXT(""),Amber);
            Trough(Center+Side*23.55+South*.84,South,7.96,Rose,false);
            City.D.Wall(Center+Side*23.55+South*.84+Up(.34),FVector(8.,.93,.68),East,false);
        }
        // The tiled runner reaches the queue, leaving the kerb walk unobstructed.
        for(double S:{-1.,1.})
        {
            const FVector A=Center+East*(S*5.92)+South*2.21+Up(.018);
            City.Stripe(A,A+South*9.18,4.57,Velvet);
            for(double K:{-1.,1.})
            {
                const FVector Edge=A+East*(K*2.11)+Up(.01);
                City.Stripe(Edge,Edge+South*9.18,.098,Gold);
            }
        }
        if(City.Owner) City.D.StreetLight(Center+South*3.38+Up(5.67),Lit,131.f,15.f);
        City.Detail=0;
    }

    void Canopy(FVector P,FVector Out,double Half,FColor Cloth)
    {
        const FVector Across=-Right(Out);
        constexpr int32 Count=14;
        for(int32 I=0;I<Count;++I)
        {
            const FVector A=P+Across*(Half*(I*2./Count-1.)),B=A+Across*(Half*2./Count);
            const FVector E=Out*3.32-Up(1.27);
            const FColor Tint=I%2?Cloth:Cream;
            City.Quad(B,A,A+E,B+E,Tint);
            City.Quad(A+E,B+E,B+E-Up(.34),A+E-Up(.34),Tint);
            const FVector L=A+E-Up(.34),R=B+E-Up(.34);
            City.Tri(L,R,(L+R)*.5-Up(.23),Tint);
        }
        for(double S:{-1.,1.})
        {
            const FVector Bracket=P+Across*(Half*S);
            City.Pole(Bracket-Up(2.42),Bracket+Out*3.32-Up(1.27),.059,.043,Steel,5);
        }
    }

    void Deli(FVector Front,FVector Out,bool North)
    {
        const FVector Across=-Right(Out);
        const FColor Cloth=North?Wine:Jade,Trim=North?Amber:Aqua;
        const FColor Menu[]={Rose,Amber,Green,RGB(0xDE7647)};
        static const TCHAR* Shops[]={TEXT("FIORE"),TEXT("PANE"),TEXT("CAFE 03"),TEXT("MELON"),
                                     TEXT("NOVA"),TEXT("SUSHI"),TEXT("LUCKY"),TEXT("LIME")};
        for(int32 I=0;I<4;++I)
        {
            const FVector Door=Front+Across*((I-1.5)*14.43);
            const FVector Origin=Door+Out*1.28;
            const int32 Store=(North?0:4)+(Out.X<-.5?(I+2)%4:I);
            Canopy(Door+Out*.53+Up(5.39),Out,6.86,I%2?Cloth:(North?Rose:RGB(0x247F92)));
            City.Board(Door+Out*3.98+Up(4.02),Out,8.08,1.23,Shops[Store],Ink,Trim);
            City.Solid(Origin+Up(.61),FVector(9.72,1.32,1.22),Bronze,EMat::Matte,Across);
            City.Box(Origin+Up(1.23),FVector(10.24,1.61,.16),Cream,EMat::Matte,Across);
            City.Box(Origin+Out*.683+Up(.87),FVector(9.57,.07,.11),Trim,EMat::Lamp,Across);
            City.Box(Origin+Out*.683+Up(.32),FVector(9.57,.07,.24),Cloth,EMat::Matte,Across);
            City.Box(Origin+Up(2.95),FVector(9.4,.26,.19),Steel,EMat::Metal,Across);
            for(double S:{-1.,1.})
            {
                const FVector A=Origin+Across*(S*4.67);
                City.Pole(A+Up(1.26),A+Up(3.29),.069,.069,Gold,6,EMat::Metal);
                const FVector P=Origin+Across*(S*3.18)+Up(2.68);
                City.Pole(P,P+Up(.25),.31,.1,Gold,8);
                City.Pole(P,P-Up(.13),.188,.146,Cream,7,EMat::Lamp);
            }
            City.Detail=2;
            for(int32 J=-4;J<=4;++J)
            {
                const FVector Crate=Origin+Across*(J*1.046)+Up(1.36);
                City.Box(Crate,FVector(.94,.86,.17),J%2?Jade:Ink,EMat::Matte,Across);
                const FColor Tint=Menu[(Store+J+4)%4];
                if(Store%2)
                {
                    for(int32 K=0;K<3;++K)
                    {
                        const FVector Item=Crate+Across*((K-1)*.296);
                        City.Pole(Item,Item+Up(.35+.095*K),.111,.13,K%2?Tint:Cream,6);
                        City.Pole(Item+Up(.36+.095*K),Item+Up(.44+.095*K),.13,.085,Ink,6);
                    }
                }
                else City.Pole(Crate,Crate+Up(.51),.452,.189,Tint,6);
            }
            City.Detail=1;
        }
    }

    void Terrace(bool North)
    {
        const FVector Face=North?South:-South,Base(59.,North?-459.:-341.,4.135);
        const FVector High=Base+Up(23.29)-Face*(North?3.1:5.);
        const double Width=North?24.3:22.6;
        const FColor Hue=North?Amber:Aqua,Accent=North?Rose:RGB(0xF4B489);
        const int32 Floors=North?6:9;
        City.Detail=1;
        for(const FVector& Out:{Face,-East})
        {
            Deli(Base+Out*28.9,Out,North);
            const FVector Side=Right(Out);
            // Continuous public gallery. Its pedestrian strip is set behind
            // the outer planter rail, separate from vehicles at street level.
            const FVector Walk=Base+Out*31.42+Up(8.87);
            City.Solid(Walk-Up(.38),FVector(55.32,6.64,.76),Cream,EMat::Matte,Side);
            const FVector Rail=Walk+Out*3.1;
            City.Box(Rail-Up(.48),FVector(55.6,.54,.79),Ink,EMat::Matte,Side);
            City.Box(Rail-Up(.52)+Out*.31,FVector(55.6,.12,.19),Hue,EMat::Lamp,Side);
            City.Box(Rail+Up(1.16),FVector(55.38,.14,.16),Gold,EMat::Metal,Side);
            for(int32 J=-6;J<=6;++J)
            {
                const FVector Post=Rail+Side*(J*4.53);
                City.Box(Post+Up(.55),FVector(.13,.16,1.1),Steel,EMat::Metal,Side);
                if(J%2==0)
                {
                    Trough(Post,Out,4.01,Accent,true);
                    City.Parasol(Post-Out*1.18,3.42,J%4==0?Ink:Accent);
                }
            }
            for(int32 Level=0;Level<Floors;Level+=3)
            {
                const FVector Shelf=High+Out*(Width+1.96)+Up(4.2*Level+.39);
                for(int32 K=-2;K<=2;++K)
                    Trough(Shelf+Side*(K*8.34),Out,7.76,Accent,!North||Level==0);
                for(int32 K=-10;K<=10;++K)
                    City.Box(Shelf+Side*(K*2.15)+Up(.53),FVector(.086,.09,1.06),Gold,EMat::Metal,Side);
                City.Box(Shelf+Up(1.12),FVector(43.13,.13,.13),Cream,EMat::Matte,Side);
            }
            if(!North)
            {
                for(int32 J=0;J<6;++J)
                {
                    const FVector Fin=High+Out*(Width+.97)+Side*(-14.62+J*1.35)+Up(19.);
                    City.Box(Fin,FVector(.47,1.63,41.22),Bronze,EMat::Metal,Side);
                    City.Box(Fin+Out*.91,FVector(.118,.17,41.14),Aqua,EMat::Lamp,Side);
                }
            }
        }
        const FVector Crown=High+Up(4.2*Floors+.53);
        if(North)
        {
            // Tiered hotel lantern with a luminous brass crown.
            const FVector Lantern=Crown-East*7.24+Face*9.72;
            City.Detail=0;
            City.Pole(Lantern,Lantern+Up(9.4),7.64,6.32,Glass,16,EMat::Glass);
            City.Pole(Lantern+Up(9.4),Lantern+Up(14.6),6.34,1.28,Gold,16,EMat::Metal);
            City.Pole(Lantern+Up(14.6),Lantern+Up(22.),.38,.17,Cream,7);
            for(int32 J=0;J<16;++J)
            {
                const FVector N=Az(J*PI/8.);
                City.Pole(Lantern+N*7.83,Lantern+N*6.41+Up(9.61),.27,.19,Cream,5);
                City.Pole(Lantern+N*6.41+Up(9.61),Lantern+N*1.43+Up(14.58),.14,.07,Hue,5,EMat::Lamp);
            }
            City.Pole(Lantern+Up(21.6),Lantern+Up(23.08),.59,.16,Rose,6,EMat::Lamp);
        }
        else
        {
            for(int32 K=-2;K<=2;++K)
            {
                const FVector Pot=Crown+East*(K*8.18)+Face*17.57;
                City.Box(Pot+Up(.52),FVector(6.,4.5,1.04),Ink);
                City.Palms(Pot+Up(.93),K%2?7.5:11.);
            }
        }
        City.Detail=0;
    }
};
}

void FCity::Promenade()
{
    FPromenade Strip(*this);
    Strip.BoxOffice();
    Strip.Terrace(true);
    Strip.Terrace(false);
}
}
