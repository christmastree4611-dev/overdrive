#include "IslandPrivate.h"

namespace OD
{
namespace
{
constexpr double Plate=4.03,Takeoff=FJumpPark::ApproachX;
constexpr double LipX[]={1655.,1667.,1679.};
constexpr double Rise[]={3.,8.,13.};
// Measured at 150/210/260 km/h with a coasting road car. The hoop centres
// include a small vertical allowance for the height of the body.
constexpr double RingX[]={1686.,1752.,1821.};
constexpr double RingZ[]={10.8,25.2,41.3};
constexpr double TargetX[]={1730.,1860.,1999.};
constexpr float SpeedKmh[]={150.f,210.f,260.f};
constexpr float Hoop[]={5.8f,9.f,12.f};
constexpr double CenterY(int32 Slot) { return 240.+Slot*96.; }
}

int32 FJumpPark::Lane(FVector Pos)
{
    if(Pos.X<1440.||Pos.X>2370.||Pos.Y<200.||Pos.Y>472.) return INDEX_NONE;
    const int32 Slot=FMath::RoundToInt((Pos.Y-240.)/96.);
    return FMath::Abs(Pos.Y-CenterY(Slot))<=33.?Slot:INDEX_NONE;
}

FVector FJumpPark::Launch(int32 Index)
{
    const int32 I=FMath::Clamp(Index,0,2);
    return FVector(LipX[I],CenterY(I),Plate+.005+Rise[I]);
}

FVector FJumpPark::Ring(int32 Index)
{
    const int32 I=FMath::Clamp(Index,0,2);
    return FVector(RingX[I],CenterY(I),RingZ[I]);
}

float FJumpPark::Radius(int32 Index) { return Hoop[FMath::Clamp(Index,0,2)]; }
float FJumpPark::Speed(int32 Index) { return SpeedKmh[FMath::Clamp(Index,0,2)]; }

FVector FJumpPark::Target(int32 Index)
{
    const int32 I=FMath::Clamp(Index,0,2);
    return FVector(TargetX[I],CenterY(I),Plate);
}

const FJumpResult& FIsland::JumpResult() const
{
    static const FJumpResult Empty;
    return Data?Data->Jumps.State:Empty;
}

void FIsland::MeasureJump(const FVector& Pos,bool Grounded)
{
    if(!Data) return;
    const FJumpResult& Score=Data->Jumps.State;
    const int32 PreviousSerial=Score.Serial;
    Data->Jumps.Measure(Pos,Grounded);
    if(Score.Serial==PreviousSerial) return;
    Data->JumpDisplays[Score.Lane].PaintDigits(FMath::RoundToInt(Score.Distance),
                                              FMath::RoundToInt(Score.Best[Score.Lane]),100);
}

void FJumpMeter::Measure(const FVector& Pos,bool Grounded)
{
    FJumpMeter& Meter=*this;
    FJumpResult& Score=Meter.State;
    const FVector Before=Meter.Previous;
    Meter.Previous=Pos;
    // A reset or vehicle swap cannot carry a pending score into another lane.
    if(FVector::DistSquared(Before,Pos)>34.*34.||Pos.X<Takeoff-30.||Pos.X>2370.||
       Pos.Y<196.||Pos.Y>476.||Pos.Z<2.||Pos.Z>148.)
    {
        Score.Active=false;
        Meter.Armed=INDEX_NONE;
        return;
    }

    if(!Score.Active)
    {
        const int32 Slot=FJumpPark::Lane(Pos);
        if(Slot==INDEX_NONE||FMath::Abs(Pos.Y-CenterY(Slot))>14.||Pos.X<Before.X-.01)
        {
            Meter.Armed=INDEX_NONE;
            return;
        }
        const FVector Lip=FJumpPark::Launch(Slot);
        if(Pos.X<=Lip.X)
        {
            const double Along=FMath::Max(0.,(Pos.X-Takeoff)/(Lip.X-Takeoff));
            const double Height=Plate+Along*Rise[Slot];
            if(Grounded&&Pos.X>=Takeoff-12.&&FMath::Abs(Pos.Z-Height)<3.2) Meter.Armed=Slot;
            return;
        }
        if(Before.X>Lip.X||Meter.Armed!=Slot||Pos.Z<Lip.Z-1.1) return;
        Meter.Armed=INDEX_NONE;
        Meter.Flew=false;
        Score.Active=true;
        Score.Lane=Slot;
        Score.ThroughRing=false;
        Score.Miss=0.f;
    }

    const int32 I=Score.Lane;
    const FVector Rim=FJumpPark::Ring(I);
    const double Distance=Pos.X-LipX[I];
    if(Distance<0.||FMath::Abs(Pos.Y-CenterY(I))>42.)
    {
        Score.Active=false;
        return;
    }
    Score.Distance=float(Distance);
    if(!Grounded) Meter.Flew=true;
    if(Meter.Flew&&Before.X<Rim.X&&Pos.X>=Rim.X)
    {
        const FVector Crossing=FMath::Lerp(Before,Pos,(Rim.X-Before.X)/(Pos.X-Before.X));
        Score.ThroughRing=FVector::DistSquared(Crossing,Rim)<=Hoop[I]*Hoop[I];
    }
    if(!Grounded) return;
    if(!Meter.Flew)
    {
        if(Distance>14.) Score.Active=false;
        return;
    }
    Score.Active=false;
    if(Distance<5.||Pos.Z>Plate+4.) return;
    Score.Miss=float(FVector::Dist2D(Pos,FJumpPark::Target(I)));
    Score.Best[I]=FMath::Max(Score.Distance,Score.Best[I]);
    ++Score.Serial;
}
}

namespace OD::Aurora
{
namespace
{
struct FJumpArt
{
    FCity& City;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x182334),Steel=RGB(0x526478),Alloy=RGB(0xBFCCD1),White=RGB(0xE8EDE3);
    const FColor Blue=RGB(0x1693A6),Orange=RGB(0xF75C2D),Lime=RGB(0xDAC642);
    const FColor Led=RGB(0x6AFFDE);
    explicit FJumpArt(FCity& In):City(In){}

    void Meter(int32 I,FColor Accent)
    {
        // Place the readout in the driver's sightline beyond the landing area.
        // It remains far enough off-axis for a straight run through the park.
        const FVector Base(2145.+I*57.,CenterY(I)+32.,Plate);
        const FVector Out=-East,Screen=Base+Up(10.25);
        for(double S:{-1.,1.})
        {
            const FVector Foot=Base+South*(S*7.7);
            City.Solid(Foot+Up(4.),FVector(.92,1.,8.),Steel);
            City.Solid(Foot+Up(.62),FVector(2.6,2.1,1.24),Alloy);
            City.Box(Foot+Up(2.97),FVector(1.,1.14,1.53),Accent);
            City.Pole(Foot+Up(4.),Foot+Up(6.)+South*S*3.,.24,.18,Steel);
        }
        City.Solid(Screen,FVector(1.38,22.5,10.4),Ink);
        City.Box(Screen+Up(.48)-East*.63,FVector(.19,21.6,7.33),RGB(0x101724));
        City.Board(Screen+Up(4.25)+Out*.62,Out,22.73,2.69,
                   *FString::Printf(TEXT("VECTOR / 0%d"),I+1),Accent,White);
        City.Box(Screen-Up(4.61),FVector(1.58,22.57,.47),Accent,EMat::Lamp);
        City.Text(Screen-Out*.71,-Out,TEXT("VECTOR"),2.83,White);
        for(int32 J=0;J<2;++J)
        {
            const FVector Row=Screen+Out*.77+Up(J?-2.13:1.13);
            City.Text(Row-South*5.86,Out,J?TEXT("BEST"):TEXT("LAST"),1.84,White);
            City.Text(Row+South*8.9,Out,TEXT("M"),1.71,Led);
            City.Detail=16;
            City.PropKey=I;
            for(int32 Digit=0;Digit<3;++Digit)
            {
                const FVector Mid=Row+South*(3.2+(Digit-1)*2.28);
                constexpr double DX[]={0.,.78,.78,0.,-.78,-.78,0.};
                constexpr double DZ[]={1.24,.62,-.62,-1.24,-.62,.62,0.};
                for(int32 K=0;K<7;++K)
                {
                    const bool Flat=K==0||K==3||K==6;
                    const FVector P=Mid+South*DX[K]+Up(DZ[K]);
                    const FVector U=South*(Flat?.69:.109),V=Up(Flat?.11:.51);
                    City.Quad(P-U-V,P-U+V,P+U+V,P+U-V,(Digit==2&&K<6)?Led:Ink,EMat::Lamp);
                }
            }
            City.Detail=0;
        }
    }

    void Aperture(int32 I,FColor Accent)
    {
        const FVector Focus=FJumpPark::Ring(I);
        const double R=FJumpPark::Radius(I);
        // The optical timing hoop has no rigid cross-bar across the landing.
        // Two low launchers project the lower arcs and leave the full lane open.
        for(double Sign:{-1.,1.})
        {
            const FVector Side=South*Sign;
            const FVector Foot(Focus.X,Focus.Y+Sign*(21.+I*2.),Plate);
            const double H=Focus.Z-Plate-1.85;
            City.Solid(Foot+Up(1.14),FVector(5.12,3.02,2.28),Ink);
            City.Box(Foot+Up(1.52),FVector(5.18,3.08,.48),Accent);
            for(double K:{-1.,1.})
            {
                const FVector Edge=Foot+East*K*1.67;
                City.Pole(Edge+Up(1.89),Foot+Up(H),.43,.27,Steel,6,EMat::Metal);
                City.Pole(Edge+Up(1.89),Foot+Up(H*.72)+Side*1.47,.21,.17,Alloy,5);
            }
            City.Pole(Foot+Up(H*.72)+Side*1.47,Foot+Up(H),.26,.22,Steel,6);
            City.D.Wall(Foot+Up(H*.5),FVector(2.38,1.19,H),East,false);
            for(int32 J=1;J<I*3+1;++J)
            {
                const double T=J/(I*3.+1.);
                const FVector P=Foot+Up(1.89+(H-1.89)*T),Q=P+East*(1.67*(1.-T));
                City.Pole(Q,P*2.-Q,.128,.128,Alloy,4);
                City.Box(P-Side*.34,FVector(.53,.33,.45),Accent,EMat::Lamp);
            }
            City.Box(Foot+Up(H),FVector(2.36,2.08,1.56),Accent);
            City.Pole(Foot+Up(H)-Side*.41,Foot+Up(H)-Side*2.11,.47,.89,Ink,8);
            City.Pole(Foot+Up(H)-Side*2.12,Foot+Up(H)-Side*2.17,.67,.67,Led,8,EMat::Lamp);
        }
        const int32 Count=64;
        const auto Radial=[&](double J)
        {
            const double A=2.*PI*J/Count;
            return South*FMath::Cos(A)+Up(FMath::Sin(A));
        };
        for(int32 J=0;J<Count;++J)
        {
            const FVector U=Radial(J+.07),V=Radial(J+.93);
            const double Width=(J%8==0||J%8==7)?.69:.34;
            City.Quad(Focus+U*R,Focus+V*R,Focus+V*(R+Width),Focus+U*(R+Width),
                      J%8==0||J%8==7?White:Accent,EMat::Lamp);
            City.Quad(Focus+U*(R+Width),Focus+V*(R+Width),Focus+V*R,Focus+U*R,
                      J%8==0||J%8==7?White:Accent,EMat::Lamp);
            if(J%2==1) continue;
            const FVector A=Focus+Radial(J+.5)*(R+.68);
            City.Pole(A-East*.32,A+East*.32,.14,.14,White,4,EMat::Lamp);
        }
    }

    void Field(int32 I,FColor Accent)
    {
        const FVector Lip=FJumpPark::Launch(I);
        const FVector Bull=FJumpPark::Target(I)+Up(.045);
        const FVector Start(Takeoff,Lip.Y,Plate+.005);
        const FVector Cross=South*14.;
        City.Quad(Start-Cross,Lip-Cross,Lip+Cross,Start+Cross,RGB(0x33516A),EMat::Road);
        City.D.Floor(Start-Cross,Lip-Cross,Lip+Cross,Start+Cross,ESurface::Stunt);
        for(double Sign:{-1.,1.})
        {
            const FVector Side=South*Sign,U=Start+Cross*Sign,V=Lip+Cross*Sign;
            City.Loose(U-East*4.,EProp::Drum);
            City.Stripe(U+Up(.04),V+Up(.04),.97,Accent,EMat::Lamp);
            City.Tri(U,V,V-Up(Rise[I]),Ink);
            for(int32 J=1;J<=4;++J)
            {
                const FVector Truss=FMath::Lerp(U,V,J*.25)+Side*.18;
                const FVector Root(Truss.X,Truss.Y,Plate);
                City.Pole(Root,Truss,.23,.2,Steel,5);
                City.Pole(Root-East*(3.4+I),Truss,.15,.15,Alloy,4);
                City.Pole(Truss,Truss+Up(.2),.24,.24,Accent,5,EMat::Lamp);
            }
            for(int32 J=0;J<4;++J)
            {
                const FVector P=FMath::Lerp(Start,Lip,.06+.23*J)+Up(.038);
                const FVector W=(Lip-Start)*.055;
                const FVector Arm=Side*10.98;
                City.Quad(P+Arm,P+W+Arm,P+W*3.,P+W*2.,J==3?White:Accent);
            }
            const FVector Limit=FVector(1466.,Lip.Y,Plate+.026)+Side*13.26;
            City.Stripe(Limit,Limit+East*168.,.23,White);
            for(int32 J=0;J<8;++J)
            {
                const FVector From=Limit+East*(8.+J*20.)-Side*1.21;
                City.Stripe(From,From+East*8.,.77,Accent);
            }
            // A ten-metre ruler sits outside the target and does not interfere
            // with a standing launch, a high-speed overshoot or a reverse run.
            for(int32 J=1;J<=60;++J)
            {
                const FVector Mark(Lip.X+10.*J,Lip.Y+Sign*24.3,Plate+.025);
                City.Stripe(Mark,Mark+Side*(J%5==0?5.:1.9),J%5==0?.57:.31,J%5?White:Accent);
                if(J%5!=0) continue;
                const FString Label=FString::FromInt(J*10);
                City.Paint(Mark+Side*9.,East,*Label,2.67,White);
                if(J%10==0&&Sign<0.)
                {
                    const FVector Flag=Mark+Side*7.;
                    City.Loose(Flag,EProp::Sign,South,*Label,Accent);
                }
            }
            City.Stripe(FVector(Lip.X,Lip.Y+Sign*23.78,Plate+.024),
                        FVector(Lip.X+600.,Lip.Y+Sign*23.78,Plate+.024),.26,Accent);
        }
        const FVector Back=Lip-Up(Rise[I]);
        City.Quad(Back-Cross,Back+Cross,Lip+Cross,Lip-Cross,Steel);
        City.Text(Lip-Up(Rise[I]*.5)+East*.06,East,TEXT("VECTOR"),FMath::Min(2.84,Rise[I]*.61),White);
        const FString Entry=FString::Printf(TEXT("%d KM/H"),FMath::RoundToInt(FJumpPark::Speed(I)));
        City.Paint(FVector(1553.,Lip.Y,Plate+.043),East,*Entry,3.36,White);
        const FVector SignBase(1582.,Lip.Y-25.,Plate);
        City.Solid(SignBase+Up(2.47),FVector(1.,1.56,5.),Steel);
        City.Board(SignBase+Up(6.9),-East,15.64,4.82,*Entry,Ink,Accent);
        City.Board(SignBase+Up(6.9)+East*.35,East,15.64,4.82,TEXT("JUMP"),Ink,White);

        City.Ring(Bull,.02,5.81,Accent,56);
        City.Ring(Bull,5.83,.38,White,56);
        City.Ring(Bull,6.21,5.55,RGB(0x293E50),64);
        City.Ring(Bull,11.76,.46,White,64);
        City.Ring(Bull,12.22,9.43,Shade(Accent,.76),80);
        City.Ring(Bull,21.65,.51,White,80);
        for(int32 J=0;J<32;++J)
        {
            const FVector N=Az(J*PI/16.);
            City.Stripe(Bull+N*(J%4?19.56:15.11)+Up(.021),Bull+N*21.43+Up(.021),
                        J%4?.38:.94,White);
        }
        const FString Goal=FString::Printf(TEXT("%d M"),FMath::RoundToInt(Bull.X-Lip.X));
        City.Paint(Bull+Up(.029),East,*Goal,1.71,White);
        City.Paint(Bull+East*29.,East,TEXT("TARGET"),3.38,Accent);
    }
};
}

void FCity::JumpPark()
{
    FJumpArt Park(*this);
    for(int32 I=0;I<3;++I)
    {
        const FColor Accent=I==0?Park.Blue:I==1?Park.Orange:Park.Lime;
        Park.Field(I,Accent);
        Park.Aperture(I,Accent);
        Park.Meter(I,Accent);
    }
}
}

