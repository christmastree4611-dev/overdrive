#include "IslandTandem.h"

namespace OD::Aurora::Tandem
{
namespace
{
struct FHalf
{
    FCircuit& Track;
    FCity& City;
    FIslandData& Land;
    const bool A;
    const FVector F,R;
    const FColor Primary,Signal;
    const FColor Dark=RGB(0x213043),Black=RGB(0x172430),Silver=RGB(0xA5AFB6);
    const FColor Cream=RGB(0xFFE8C2),White=RGB(0xF9F7E4),Grey=RGB(0x536577);
    FRandomStream Rand{123177};

    FHalf(FCircuit& In,bool GridA):Track(In),City(In.City),Land(In.Land),A(GridA),
        F(FVector::ForwardVector*(GridA?1.:-1.)),R(Right(F)),
        Primary(GridA?In.Oxide:In.Blue),Signal(GridA?In.Amber:In.Aqua) {}

    FVector P(double X,double Y,double Z) const { return Home()+F*X+R*Y+Up(Z); }

    void Leaves()
    {
        // Keep the sightline from both grids across the launch ramp.
        const FVector Start=P(-342.,-154.,11.086);
        for(int32 I=-12;I<12;++I)
            for(int32 J=0;J<2;++J)
            {
                const FVector Q=Start+R*(I+.5)+F*J;
                City.Stripe(Q-F*.5,Q+F*.5,1.,(I+J)%2?White:Black);
            }
        for(int32 I=0;I<6;++I)
        {
            const FVector Q=Start-F*(7.+I*6.78)+R*((I%2?3.8:-3.8)+I*.21);
            City.Stripe(Q-R*1.89,Q+R*1.89,.26,White);
            for(double S:{-1.,1.})
                City.Stripe(Q+R*(1.88*S),Q+R*(1.88*S)-F*1.54,.21,Signal);
        }
        const FVector Portal=Start+F*24.-R*1.52;
        for(double S:{-1.,1.})
        {
            const FVector Post=Portal+R*(S*16.);
            City.Solid(Post+Up(6.01),FVector(2.88,2.61,17.),Dark,EMat::Metal,F,false);
            City.Box(Post+Up(9.1),FVector(3.02,2.77,8.45),Primary,EMat::Metal,F);
            City.Box(Post+Up(9.4),FVector(3.18,2.93,.94),Signal,EMat::Lamp,F);
            const FVector Tip=Post+Up(26.01)+R*(S*8.25)-F*5.65;
            City.Pole(Post+Up(3.1),Tip,1.47,.27,Primary,6);
            City.Pole(Tip,Portal+Up(14.08),.52,.18,White,5);
            City.Box(Tip+Up(.25),FVector(.49,.52,.71),Signal,EMat::Lamp,F);
        }
        City.Solid(Portal+Up(12.34),FVector(2.68,33.85,4.1),Dark,EMat::Matte,F,false);
        City.Board(Portal-F*1.6+Up(12.46),-F,29.91,3.92,A?TEXT("AMBER  /  A"):TEXT("AQUA  /  B"),Black,Signal);
        City.Board(Portal+F*1.71+Up(12.46),F,29.91,3.92,TEXT("TANDEM CAY"),Black,Cream);
        for(int32 J=-3;J<=3;++J)
        {
            const FVector Box=Portal+Up(9.96)+R*(3.83*J);
            City.Box(Box,FVector(1.66,3.37,.43),J%2?White:Signal,EMat::Lamp,F,true);
            if(J%2==0&&City.Owner) Land.StreetLight(Box-Up(.51),White,681.f,25.f);
        }
    }

    void Grandstand()
    {
        const FVector Base=P(-328.,-103.,14.);
        City.Solid(Base-Up(3.27),FVector(127.,35.,7.93),Grey,EMat::Matte,F);
        City.Solid(Base+R*12.+Up(7.62),FVector(126.,10.,13.84),Dark,EMat::Matte,F);
        City.Box(Base+R*15.+Up(12.98),FVector(126.,5.3,2.67),Signal,EMat::Gloss,F);
        City.Box(Base+R*15.+Up(10.06),FVector(126.,7.4,2.18),Grey,EMat::Glass,F);
        const FVector Step0=Base-R*16.41+Up(1.1);
        for(int32 I=0;I<12;++I)
        {
            const FVector Front=Step0+R*(2.02*I)+Up(.94*I);
            City.Box(Front,FVector(125.,2.13,1.1),I%3?Primary:Dark,EMat::Matte,F);
            Land.Wall(Front,FVector(125.,2.09,1.04),F);
            if(!City.Owner) continue;
            City.Detail=1;
            for(int32 J=-32;J<=32;++J)
            {
                const FVector Seat=Front+F*(J*1.86);
                if(J%10==0)
                {
                    City.Box(Seat+Up(.17),FVector(1.6,2.21,1.1),Silver,EMat::Matte,F);
                    continue;
                }
                if(Rand.FRand()<.23f) continue;
                const double Height=Rand.FRandRange(.68f,1.09f);
                const FVector Left=F*.31,Head=Seat+Up(Height+.65),Hip=Seat+Up(.52);
                const FColor Shirt=J%4==0?Grey:(J+I)%3==0?Cream:Rand.FRand()>.5?Signal:Dark;
                City.Quad(Hip-Left,Hip+Left,Head+Left*.8,Head-Left*.8,Shirt);
                City.Pole(Head,Head+Up(.41),.21,.167,(I+J)%2?Cream:Silver,4);
                if((I*63+J)%13==1)
                {
                    City.Pole(Head,Head+Up(.91)+F*.58,.1,.09,Shirt,4);
                    City.Pole(Head,Head+Up(.91)-F*.58,.1,.09,Shirt,4);
                }
            }
            City.Detail=0;
        }
        const FVector Edge=Step0-R*2.03;
        City.Board(Edge-R*.33-Up(.81),-R,40.32,4.02,TEXT("PORT  AURORA"),Black,Cream);
        for(double S:{-1.,1.})
            City.Board(Edge-R*.33-Up(.81)+F*(S*42.35),-R,39.92,4.02,
                       S>0.?TEXT("ORBIT  WORKS"):TEXT("SKYSEED"),Primary,White);

        // Independent folded sails catch the light above the raked seats.
        for(int32 I=-3;I<=3;++I)
        {
            const FVector Post=Base+F*(I*17.74);
            const FVector Rear=Post+R*16.4+Up(18.93);
            const FVector Tip=Post-R*17.8+Up(24.19);
            const FVector Left=F*8.81;
            const FVector H=Tip+Up(3.);
            City.Pole(Post+R*16.4-Up(4.),Rear,.69,.52,Primary,5);
            City.Pole(Rear,Tip,.58,.34,Silver,5);
            City.Pole(Rear-Up(5.),FMath::Lerp(Rear,Tip,.72),.31,.21,Dark,4);
            City.Tri(Rear-Left,Rear+Left,H,I%2?Signal:White);
            City.Tri(Tip-Left,Rear-Left,H,Primary);
            City.Tri(Rear+Left,Tip+Left,H,Primary);
            City.Pole(Tip-Left,Tip+Left,.31,.31,Signal,4,EMat::Lamp);
        }
    }

    void Pits()
    {
        // The two pit pads have the same garages. Leave the east end
        // open for the spur from the North Sound expressway.
        const FVector Pad=P(-360.,-175.,10.98);
        City.Solid(Pad+F*49.7-R*9.37+Up(.37),FVector(.61,25.36,2.65),Dark,EMat::Metal,F,false);
        const FVector Wall=Pad-R*22.3;
        City.Solid(Wall+Up(4.16),FVector(104.,1.04,11.53),Grey,EMat::Matte,F);
        City.Box(Wall+Up(9.35),FVector(104.24,1.25,1.23),Primary,EMat::Matte,F);
        City.Solid(Wall+R*5.41+Up(10.),FVector(104.,12.,.57),Dark,EMat::Metal,F,false);
        City.Box(Wall+R*11.42+Up(9.91),FVector(104.,.36,.49),Signal,EMat::Lamp,F);
        for(int32 I=-3;I<=3;++I)
        {
            const FVector Bay=Wall+F*(I*14.51);
            City.Box(Bay+Up(3.35)+R*.48,FVector(12.68,.68,6.72),Black,EMat::Matte,F);
            for(int32 J=0;J<8;++J)
                City.Box(Bay+Up(J*.782+.52)+R*.78,FVector(11.61,.37,.69),J%4?Grey:Primary,EMat::Metal,F);
            const TCHAR Sign[]={TCHAR(A?'A':'B'),' ','0',TCHAR('4'+I),0};
            City.Text(Bay+Up(7.84)+R*.58,R,Sign,1.22,White);
            for(double S:{-1.,1.})
                City.Stripe(Bay+F*(S*6.4)+R+Up(.068),Bay+F*(S*6.4)+R*16.+Up(.068),.19,Cream);
            if(City.Owner&&I%2==0) Land.StreetLight(Bay+R*9.47+Up(9.1),Signal,308.f,24.f);
        }
    }

    void Crossing()
    {
        int32 K=0;
        while(K+1<Track.Along.Num()&&Track.Along[K]<302.) ++K;
        if(!A) K+=Track.Half;
        const FVector Bridge=Track.Laps[K],Across=Track.RightEdge[K].GetSafeNormal2D();
        const FVector Along=-Right(Across);
        for(double S:{-1.,1.})
        {
            const FVector Frame=Bridge+Across*(12.24*S)-Up(1.82);
            City.Solid(Frame,FVector(23.47,.47,3.1),Dark,EMat::Metal,Along,false);
            City.Board(Frame+Across*(.33*S),Across*S,22.71,2.81,A?TEXT("AQUA   /   640 M"):TEXT("AMBER   /   640 M"),Black,A?Track.Aqua:Track.Amber);
            City.Box(Frame-Up(1.65),FVector(23.83,.91,.26),Cream,EMat::Lamp,Along,true);
            if(City.Owner) Land.StreetLight(Frame-Up(1.87),Cream,598.f,26.f);
            for(double End:{-1.,1.})
                City.Pole(Frame+Along*(End*11.2),Frame+Along*(End*11.2)+Up(9.18),.41,.24,Primary,6);
            for(int32 I=-4;I<=4;++I)
            {
                const FVector Q=Frame+Along*(I*2.41)+Up(6.51);
                City.Box(Q,FVector(2.13,.63,1.24),I%2?Primary:Signal,EMat::Lamp,Along);
            }
            City.Pole(Frame-Along*11.22+Up(6.52),Frame+Along*11.22+Up(6.52),.28,.28,Silver,5);
        }
    }

    void Lamps()
    {
        for(int32 I=23;I<Track.Half-18;I+=17)
        {
            const double Dist=Track.Along[I];
            if((Dist>171.&&Dist<426.)||(Dist>550.&&Dist<711.)) continue;
            const int32 K=I+(A?0:Track.Half);
            const FVector Base=Track.Laps[K],Side=Track.RightEdge[K].GetSafeNormal2D();
            const FVector Arms=Right(Side);
            const FVector Foot=Base-Side*16.2;
            if(Foot.Y> -2670.&&Foot.X> -325.) continue;
            const FVector Top=Foot+Up(14.73);
            City.Pole(Foot-Up(13.),Top,.46,.24,Dark,6);
            Land.Wall(Foot+Up(4.),FVector(.76,.76,21.),F,false);
            City.Pole(Top-Up(1.),Top+Side*3.8,.22,.17,Silver,5);
            City.Box(Top+Side*4.3,FVector(5.33,1.15,.76),Grey,EMat::Metal,Arms,true);
            for(int32 J=-2;J<=2;++J)
                City.Box(Top+Side*4.3+Arms*J-Up(.427),FVector(.82,1.13,.22),Cream,EMat::Lamp,Arms,true);
            if(City.Owner) Land.StreetLight(Top+Side*4.3-Up(.61),Cream,1680.f,36.f);
        }
    }
};
}

void FCircuit::Stands()
{
    for(bool Side:{true,false})
    {
        FHalf Stand(*this,Side);
        Stand.Leaves();
        Stand.Grandstand();
        Stand.Pits();
        Stand.Crossing();
        Stand.Lamps();
    }
    // The crossing tower can be seen across both earth and tarmac.
    const FVector Center=Home()+Up(8.46);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    City.Pole(Center-Up(2.),Center+Up(6.),22.,16.5,Steel,12);
    City.Pole(Center+Up(6.),Center+Up(28.),13.,8.46,Ink,12);
    City.Pole(Center+Up(22.),Center+Up(26.),17.,19.39,Pearl,12);
    City.Pole(Center+Up(26.),Center+Up(33.),19.39,18.33,Ink,12);
    City.Pole(Center+Up(33.),Center+Up(34.),18.33,1.18,Steel,12);
    Land.Wall(Center+Up(17.),FVector(29.,29.,34.));
    for(double S:{-1.,1.})
    {
        const FVector C=Center+South*(S*18.89)+Up(29.4);
        City.Board(C,South*S,32.,6.93,TEXT("TANDEM CAY"),Ink,S>0.?Aqua:Amber);
        City.Pole(Center+East*(S*14.),Center+East*(S*3.)+Up(55.),2.18,.92,S>0.?Blue:Oxide,7);
    }
    const FVector Hub=Center+Up(54.);
    City.Pole(Hub-South*4.4,Hub+South*4.4,2.42,2.42,Steel,8);
    if(!City.Owner) return;
    const int32 Old=City.Detail,Key=City.PropKey;
    City.Detail=5;
    City.PropKey=Land.Attractions.Add({nullptr,Hub,0.,0.,.44});
    for(int32 I=0;I<40;++I)
    {
        const auto Circle=[](int32 J) { return FVector(FMath::Cos(J*PI/20.),0.,FMath::Sin(J*PI/20.)); };
        const FVector A=Circle(I),B=Circle(I+1);
        const FColor Color=I<20?Aqua:Amber;
        City.Pole(A*18.,B*18.,.48,.48,Steel,5);
        if(I%20<17)
        {
            City.Pole(A*16.,B*16.,1.37,1.37,Color,6,EMat::Lamp);
            if(I%20==16)
            {
                City.Pole(B*16.,Circle(I+4)*16.,3.86,.0,Color,6,EMat::Lamp);
                City.Pole(FVector::ZeroVector,B*17.5,1.62,.82,Steel,5);
            }
        }
    }
    City.Detail=Old;
    City.PropKey=Key;
}
}
