#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace Crosswind
{
constexpr double CenterY=3860.,ApexX=2440.,TurnRadius=151.,Shoulder=15.;
const FVector East(1.,0.,0.),South(0.,1.,0.);
const FColor Ivory=RGB(0xE7E8E2),Ink=RGB(0x1E324B),Silver=RGB(0x8992A4),Mint=RGB(0x43E4D5);
const FColor Navy=RGB(0x304360),Topaz=RGB(0xFFAF2C),Ember=RGB(0xF75A39),Road=RGB(0x545A64);

static double Height(double X)
{
    return FSpeedSector::Deck(X);
}

static double Branch(double X)
{
    // The trail rises westward around the caldera. Match its grade and
    // crossfall during the merge, keeping the motorway end entirely level.
    const double D=X+176.;
    const double Gravel=68.-.078*D+.000038*D*D;
    return FMath::Lerp(62.,Gravel,Ramp(165.,-34.,X));
}

static TArray<FVector> Route(bool Spur)
{
    TArray<FVector> Path;
    if(Spur)
    {
        for(int32 I=0;I<=104;++I)
        {
            const double X=450.-626.*I/104.;
            const double Y=CenterY-112.*Ramp(84.,619.,450.-X);
            Path.Add({X,Y,Branch(X)});
        }
    }
    else
    {
        for(int32 I=0;I<=850;++I)
        {
            const double X=-3510.+I*7.;
            Path.Add({X,CenterY,Height(X)});
        }
        for(int32 I=1;I<=92;++I)
        {
            const double A=I*UE_DOUBLE_PI/92.;
            Path.Add({ApexX+TurnRadius*FMath::Sin(A),CenterY-TurnRadius*(1.-FMath::Cos(A)),20.});
        }
        for(int32 I=1;I<=16;++I)
            Path.Add({ApexX-6.25*I,3558.,20.});
    }
    return Path;
}

static FVector Side(const TArray<FVector>& Path,int32 I)
{
    const FVector Delta=Path[FMath::Min(I+1,Path.Num()-1)]-Path[FMath::Max(I-1,0)];
    return Right(Delta).GetSafeNormal2D();
}
}

double CrosswindSlope(const TArray<FVector>& Path,int32 I,bool Spur)
{
    const FVector C=Path[I];
    if(Spur)
    {
        const double Gradient=(Crosswind::Branch(C.X+.1)-Crosswind::Branch(C.X-.1))*5.;
        return Crosswind::Side(Path,I).X*Gradient;
    }
    const double X=C.X-Crosswind::ApexX,Y=C.Y-3709.;
    const double S=X>=0.?Crosswind::TurnRadius*FMath::Atan2(X,Y):
        Y>0.?X:Crosswind::TurnRadius*UE_DOUBLE_PI-X;
    return .227*Ramp(-166.,57.,S)*Ramp(359.,223.,S);
}

namespace Crosswind
{
static void CrashRail(FCity& City,FVector A,FVector B,FVector SideAxis,FColor Accent,bool Signal)
{
    const double L=FVector::Dist2D(A,B);
    const FVector F=(B-A).GetSafeNormal2D(),Mid=(A+B)*.5;
    City.D.Wall(Mid+Up(.67),FVector(L+.22,.52,2.06),F,false);
    City.Quad(A-Up(.16),B-Up(.16),B+Up(1.),A+Up(1.),Silver);
    City.Quad(A+Up(.58)-SideAxis*.03,B+Up(.58)-SideAxis*.03,
              B+Up(.88)-SideAxis*.03,A+Up(.88)-SideAxis*.03,Accent);
    City.Pole(A+Up(1.11),B+Up(1.11),.17,.17,Ink,4);
    City.Box(A+Up(.76),FVector(.35,.54,1.23),Navy,EMat::Metal,F);
    if(Signal) City.Box(A+Up(1.4),FVector(.59,.44,.11),Accent,EMat::Lamp,F);
}

static void Pier(FCity& City,FVector C,FVector F,double Half)
{
    const double Bed=City.D.Bed(C.X,C.Y);
    const double H=C.Z-Bed;
    if(H<4.) return;
    City.Solid(C-Up(1.6+H*.5),FVector(4.52,9.1,H),Ivory,EMat::Matte,F,false);
    City.Box(C-Up(2.47),FVector(6.32,Half*2.-.13,1.78),Navy,EMat::Matte,F,true);
    if(Bed<.1)
    {
        City.Box(FVector(C.X,C.Y,1.16),FVector(8.78,15.81,3.45),Ink,EMat::Matte,F);
        City.Box(FVector(C.X,C.Y,2.71),FVector(8.92,15.94,.96),Topaz,EMat::Metal,F);
    }
    if(H>15.)
        for(double Sign:{-1.,1.})
        {
            const FVector Shift=Right(F)*Sign;
            City.Pole(C+Shift*3.9-Up(11.45),C+Shift*(Half-2.)-Up(2.66),1.29,.84,Ivory,6);
        }
}

static void Driveway(FCity& City,bool Spur)
{
    const TArray<FVector> Path=Route(Spur);
    const double Half=Spur?11.2:Shoulder;
    City.Map.Roads.Add(Path);
    City.Map.RoadWidths.Add(float(Half*2.));
    TArray<FVector> Edges;
    for(int32 I=0;I<Path.Num();++I)
        Edges.Add(Side(Path,I)+Up(CrosswindSlope(Path,I,Spur)));

    for(int32 I=1;I<Path.Num();++I)
    {
        FVector A=Path[I-1],B=Path[I];
        const FVector Mid=(A+B)*.5,F=(B-A).GetSafeNormal2D();
        const bool Oval=!Spur&&Mid.X>2130.&&Mid.Y<3614.;
        const bool Fork=Spur&&Mid.Y>3830.;
        const bool Join=Spur&&Mid.X< -49.;
        if(!Spur&&Mid.X< -3020.) continue;
        if(Spur&&(Mid.X>315.||Mid.X< -149.)) continue;
        if(Oval&&Mid.Y<3560.) continue;
        const auto Correction=[&](FVector P)
        {
            if(Spur) return .037*Ramp(3818.,3840.,P.Y)+.061*Ramp(-45.,-130.,P.X);
            return .038*Ramp(-2890.,-3020.,P.X)+.032*Ramp(3614.,3570.,P.Y);
        };
        A.Z-=Correction(A);
        B.Z-=Correction(B);
        const FVector U=Edges[I-1],V=Edges[I];
        const FVector L=A-U*Half,M=B-V*Half,N=B+V*Half,P=A+U*Half;
        // Split the skin only through the changing crossfall. The bilinear
        // tyre surface remains a single smooth strip through the hairpin.
        const int32 Panels=FMath::Abs(U.Z-V.Z)>.0002?5:1;
        for(int32 J=0;J<Panels;++J)
        {
            const double Low=J/double(Panels),High=(J+1.)/Panels;
            const FVector S=FMath::Lerp(L,P,Low);
            City.Quad(S,FMath::Lerp(M,N,Low),FMath::Lerp(M,N,High),FMath::Lerp(L,P,High),
                      Join?RGB(0x87807B):Road,EMat::Road);
            if(City.Owner)
            {
                auto& Vertices=City.Section(S,EMat::Road).ProcVertexBuffer;
                Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(2.*Low-1.,1.);
                Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(2.*High-1.,1.);
            }
        }
        City.D.BankedFloor(L,M,N,P);
        City.Quad(L-Up(1.68),P-Up(1.68),N-Up(1.68),M-Up(1.68),Navy);
        const bool Corner=Mid.X>2300.&&Mid.Y>3610.;
        for(double S:{-1.,1.})
        {
            const FVector Start=A+U*(S*Half),End=B+V*(S*Half);
            City.Quad(Start,End,End-Up(1.68),Start-Up(1.68),Navy);
            const bool Enter=!Spur&&S<0.&&(Mid.X< -2890.||(Mid.X>146.&&Mid.X<345.));
            if(!Enter&&!Oval&&!Fork&&!Join)
            {
                const FColor Hue=Corner?(I%6<3?Ember:Ivory):S>0.?Mint:Topaz;
                CrashRail(City,Start,End,U*S,Hue,I%3==1);
                City.Stripe(Start-U*(S*1.28)+Up(.045),End-V*(S*1.28)+Up(.045),.28,Ivory);
                if(Corner&&S>0.&&I%4==0)
                {
                    const FVector C=Start+Up(2.73);
                    City.Pole(Start,C,.121,.12,Ink,5);
                    City.Board(C,-F,3.37,1.89,TEXT("<<"),Ink,Topaz);
                }
            }
            if(!Spur&&!Oval&&I%2==0)
                City.Stripe(A+U*(6.86*S)+Up(.056),B+V*(6.86*S)+Up(.056),.176,Ivory);
        }
        if(!Oval&&!Join&&!Fork)
            City.Stripe(A+Up(.057),B+Up(.057),.186,Topaz);
        const bool Marine=Mid.X>1490.&&Mid.X<2290.;
        if(!Marine&&!Join&&!Oval&&!Fork&&Mid.X> -2890.&&I%15==9) Pier(City,Mid,F,Half);
        if(!Spur&&Mid.X> -2890.&&Mid.X<2250.&&I%21==3)
        {
            const FVector Post=P+Up(11.32);
            City.Pole(P,Post,.22,.15,Silver,6);
            City.Pole(Post,Post-South*4.43,.15,.15,Ink,5);
            City.Box(Post-South*4.,FVector(1.63,2.32,.29),Ivory,EMat::Lamp,East,true);
            if(City.Owner) City.D.StreetLight(Post-South*4.-Up(.18),Ivory,830.f,31.f);
        }
    }
}

static void Span(FCity& City)
{
    // The three marine events and the dive channel share this water. Suspend
    // all 800 m between foundations, leaving the existing gates undisturbed.
    constexpr double West=1490.,EastEnd=2290.;
    const auto Deck=[&](double X){return FVector(X,CenterY,Height(X));};
    const auto Crown=[&](double U)
    {
        return Deck(FMath::Lerp(West,EastEnd,U))+Up(14.+268.*U*(1.-U));
    };
    for(double X:{West,EastEnd})
    {
        const FVector C=Deck(X);
        const double Depth=C.Z+62.;
        City.Solid(C-Up(Depth*.5+2.),FVector(13.2,41.,Depth),Navy,EMat::Matte,East,false);
        City.Box(C-Up(4.),FVector(21.8,51.,4.82),Ivory,EMat::Matte,East,true);
        City.Box(FVector(X,CenterY,1.),FVector(18.2,47.1,4.),Ink);
        City.Box(FVector(X,CenterY,2.92),FVector(18.3,47.3,1.28),Topaz);
        for(double SideAxis:{-1.,1.})
        {
            const FVector Root=C+South*(SideAxis*20.3);
            City.Solid(Root+Up(6.),FVector(9.1,8.1,20.),Ember,EMat::Metal,East,false);
            City.Box(Root+Up(16.45),FVector(9.12,8.41,.92),Ivory,EMat::Lamp);
        }
    }
    for(int32 I=0;I<64;++I)
    {
        const FVector A=Crown(I/64.),B=Crown((I+1.)/64.);
        const FVector Foot=Deck(A.X),Next=Deck(B.X);
        for(double S:{-1.,1.})
        {
            const FVector R=South*(S*20.);
            const FVector Crest=A+R;
            City.Pole(Crest,B+R,2.19,2.19,Ember,8);
            City.Pole(Crest+Up(2.12),B+R+Up(2.12),.32,.32,Ivory,5,EMat::Lamp);
            City.Pole(Crest-Up(5.1),B+R-Up(5.1),1.25,1.25,Ember,6);
            City.Pole(Crest-Up((I%2)*5.1),B+R-Up((1-I%2)*5.1),.77,.77,Ivory,5);
            City.Pole(Foot+R-Up(2.),Next+R-Up(2.),1.88,1.88,Navy,5);
            if(I%2==0)
            {
                City.Pole(Crest-Up(4.),Foot+R-Up(1.6),.25,.25,Silver,5);
                City.Pole(Crest-Up(4.),Foot+R+East*12.5-Up(1.6),.14,.14,Ivory,4);
                City.Box(Foot+R-Up(.78),FVector(3.76,5.91,1.95),Ember);
            }
            const double H=Crest.Z-Foot.Z;
            City.D.Wall((A+B)*.5+R-Up(2.52),FVector(12.84,4.31,10.9),East,false);
            if(I%8==0)
            {
                City.Box(Crest+Up(2.97),FVector(2.27,1.25,.94),Ember,EMat::Lamp);
                City.D.Wall(Foot+R+Up(H*.5),FVector(.57,.46,H),East,false);
            }
        }
        if(I%2==0) City.Box(Foot-Up(3.1),FVector(2.6,43.,2.32),Ink,EMat::Metal,East,true);
        if(I%4==0)
        {
            City.Box(A,FVector(3.3,40.,2.8),Ember,EMat::Metal,East,true);
            City.Box(A-Up(1.45),FVector(.64,39.,.21),Ivory,EMat::Lamp,East,true);
            City.D.Wall(A,FVector(3.36,40.,2.82),East,false);
            const FVector Tip=Crown((I+4.)/64.);
            City.Pole(A-South*18.,Tip+South*18.,.804,.804,Ember,6);
            City.Pole(A+South*18.,Tip-South*18.,.804,.804,Ember,6);
        }
    }
}

static void Signs(FCity& City)
{
    const auto Welcome=[&](double X,const TCHAR* Outward,const TCHAR* Inward)
    {
        const FVector Base(X,CenterY,Height(X));
        for(double Sign:{-1.,1.})
        {
            const FVector Stem=Base+South*(Sign*15.9);
            City.Pole(Stem-Up(2.),Stem+Up(11.),.53,.46,Silver,6);
            City.Pole(Stem+Up(5.),Stem-South*(4.8*Sign)+Up(9.),.224,.203,Ivory,5);
            City.D.Wall(Stem+Up(5.),FVector(.79,.79,12.4),East,false);
        }
        City.Box(Base+Up(10.21),FVector(.88,32.8,3.03),Ink,EMat::Metal,East,true);
        City.Box(Base+Up(8.71),FVector(1.12,32.7,.19),Mint,EMat::Lamp,East,true);
        City.Text(Base+Up(10.21)-East*.46,-East,Outward,1.52,Ivory);
        City.Text(Base+Up(10.21)+East*.46,East,Inward,1.52,Topaz);
    };
    Welcome(-2794.,TEXT("CROSSWIND   6 KM"),TEXT("INVERSION   >>>"));
    Welcome(-1217.,TEXT("GALE CALDERA"),TEXT("INVERSION   2 KM"));
    Welcome(435.,TEXT("TIDAL ARCH"),TEXT("GALE   >>>"));
    Welcome(1332.,TEXT("SPEEDWAY   1 KM"),TEXT("CROSSWIND"));
    Welcome(2111.,TEXT("BRAKE   <<<"),TEXT("TIDAL ARCH"));
    for(int32 I=0;I<3;++I)
    {
        const double X=2140.+I*100.;
        for(double Sign:{-1.,1.})
        {
            const FVector C(X,CenterY+Sign*15.4,Height(X)+2.9);
            City.Pole(C-Up(3.2),C,.14,.14,Navy,5);
            City.Board(C,-East,5.,2.6,I==0?TEXT("300"):I==1?TEXT("200"):TEXT("100"),Ivory,Ink);
        }
    }
    const FVector Diverge(180.,3844.1,64.3);
    City.Board(Diverge,East,5.2,2.12,TEXT("GALE"),Ink,Topaz);
    for(double SideAxis:{-1.,1.}) City.Pole(Diverge+South*SideAxis-Up(3.),Diverge+South*SideAxis,.13,.13,Silver,5);
}
}

void FCity::CrosswindRoad()
{
    Crosswind::Driveway(*this,false);
    Crosswind::Driveway(*this,true);
    Crosswind::Span(*this);
    Crosswind::Signs(*this);
}
}
