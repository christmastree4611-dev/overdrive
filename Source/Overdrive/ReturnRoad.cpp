#include "Course.h"

namespace OD {
// One centreline, run both ways. Start aprons extend behind BOTH grids so
// even the last row on a 16-car grid spawns on real pavement.
void FReturnRoad::SpanBridge() {
    const FVector A=Line[0].P, B=Line.Last().P;
    const FVector Across=(FVector::UpVector^(B-A)).GetSafeNormal();
    const int Bays=Sky==1?32:Sky==2?40:48;
    constexpr int Samples=24;
    const int Count=Bays*Samples;
    auto Point=[&](double I) {
        const double U=I/Count;
        const double W=UE_DOUBLE_TWO_PI*FMath::Clamp(U,0.,1.);
        const double Lift=Sky==1?16.*FMath::Square(FMath::Sin(W)):
            Sky==2?28.*FMath::Square(FMath::Sin(W)) + 6.*FMath::Square(FMath::Sin(3.*W)):
                   39.*FMath::Square(FMath::Sin(W*.5)) + 13.*FMath::Square(FMath::Sin(2.*W));
        const double Arc=Sky==1?0.:(Sky==2?36.:53.)*FMath::Square(FMath::Sin(W))*FMath::Sin(W);
        return FMath::Lerp(A,B,U)+Across*Arc+FVector::UpVector*Lift;
    };
    Line.Reset();
    for(int I=-22;I<=Count+22;++I) {
        auto& T=Bridge.AddDefaulted_GetRef();
        T.P=Point(I);T.Q=(Point(I+1)-Point(I-1)).ToOrientationQuat();
        const double U=FMath::Clamp(double(I)/Count,0.,1.);
        const double Neck=FMath::Clamp((.105-FMath::Abs(U-.5))*18.,0.,1.);
        T.Half=float(12.-Neck*(Sky==1?3.6:4.8));
        T.Style.Neon=Sky==1?1:Sky==2?4:3;
        T.Style.Edge=1;
        const int Bay=I/Samples,Step=I%Samples;
        if(I==0||I==Count||I==Count/2)T.Trap=ETrap::Gantry;
        if(((Bay==1||Bay==Bays-2)&&(Step>=8&&Step<15)) ||
            ((Bay==Bays/2-4||Bay==Bays/2+3)&&(Step>=9&&Step<15)))T.Pad=1;
        if(Sky>=2 && ((Bay>=5&&Bay<8)||(Bay>=Bays-8&&Bay<Bays-5)))T.Trap=ETrap::Tunnel;
        if(Sky==3 && Step==Samples/2 && (Bay==11||Bay==Bays-12 || Bay==3||Bay==Bays-4)) {
            T.Trap=Bay==11||Bay==Bays-12?ETrap::Slide:ETrap::Block;
            T.Phase=Bay<Bays/2?-.93f:.93f;
        }
        // Each pass offers the same pit choice from both directions. Both
        // lanes are drive-through, so a last-second swerve is a real risk.
        auto Prop=[&](EProp Kind,float Side,int Color,float Scale=1.f) {
            auto& P=T.Objects.AddDefaulted_GetRef();
            P.Kind=Kind;P.Side=Side;P.Color=Color;P.Scale=Scale;
            P.Yaw=Side<0?180:0;
        };
        if(I>0&&I<Count) {
            const int Ends=FMath::Min(I,Count-I);
            const int Tone=U<.4?6:U>.6?4:3;
            if(Ends==34||Ends==44||Ends==54||Ends==Samples*9||Ends==Samples*9+18)
                Prop(EProp::Arch,0,Tone);
            if(Ends==13||Ends==68||Ends==Samples*8+5||FMath::Abs(I-Count/2)==35)
                for(int Side:{-1,1})Prop(EProp::Flags,Side*(T.Half+.8f),Tone,1.3f);
            if(Ends==Samples*4 || Ends==Samples*10) {
                const float Side=U<.5?6.4f:-6.4f;
                Prop(EProp::Refill,Side,1,1.55f);
                Prop(EProp::Repair,-Side,4,1.55f);
                Prop(EProp::Beacon,FMath::Sign(Side)*(T.Half+.5f),1,1.32f);
                Prop(EProp::Beacon,-FMath::Sign(Side)*(T.Half+.5f),4,1.32f);
            }
            if(FMath::Abs(I-Count/2)==40||FMath::Abs(I-Count/2)==18)Prop(EProp::Arch,0,3);
        }
        if(I>=0&&I<=Count&&Step==0) {
            auto& G=Line.AddDefaulted_GetRef();
            G.P=T.P;G.Radius=T.Half+1.5f;
        }
    }
}
int32 FReturnRoad::CarIndex(int Leg,int Count)const {
    if(Count<Legs && Count>2 && Cars.Num()>Count-1)
        return FMath::RoundToInt(float(Leg)*Cars.Num()/(Count-1))-1;
    return (Leg+Cars.Num())%(Cars.Num()+1);
}
float FReturnRoad::Expected(int Count)const {
    if(Splits.IsEmpty())return 60.f*Minutes*Count/Legs;
    float Time=Splits[0];
    for(int I=1;I<Count;++I)Time+=Splits[(CarIndex(I,Count)+1)%Splits.Num()];
    return Time;
}
int32 FCourse::LegsFor(int32 Preset)const {
    if(!Returns)return 0;
    if(Preset<1||Preset>8)return Returns->Legs;
    // Truck legs can take three times as long as supercar legs. Score
    // actual vehicle sequences against measured splits, not just distance.
    const float Target=300.f*(Preset+1);
    float Best=MAX_flt;
    int32 Count=2;
    for(int N=2;N<=96;++N) {
        const float Seconds=Returns->Expected(N);
        const float Error=FMath::Abs(Seconds-Target)+(Seconds<593.f?250.f:0.f);
        if(Error<Best){Count=N;Best=Error;}
    }
    return Count;
}
void FCourse::SetDuration(int32 Preset) {
    if(!Returns)return;
    const int N=LegsFor(Preset), Size=LegSize();
    DurationPreset=Preset;
    Minutes=ReturnMinutes(N);
    Opposite.Reset();
    Gates.Reset();
    Opposite=MakeShared<FCourse>(*this);
    for(int Side=0;Side<2;++Side) {
        FCourse& Road=Side?*Opposite:*this;
        Road.Gates.Reserve(1+Size*N);
        Road.Gates.Add(Returns->Line[Side?Size:0]);
        for(int LegIndex=0;LegIndex<N;++LegIndex) {
            const bool Back=((Side+LegIndex)&1)!=0;
            for(int I=1;I<=Size;++I) {
                Road.Gates.Add(Returns->Line[Back?Size-I:I]);
            }
            if(LegIndex+1<N) {
                // Repeat the whole ladder, including the starting car, for
                // extended presets. Mystery grids re-draw on every pass.
                const auto& Pool=Returns->Cars;
                const int Deal=Returns->CarIndex(LegIndex+1,N);
                Road.Gates.Last().Change=Pool.IsValidIndex(Deal)?Pool[Deal]:Pool[0]==TEXT("?")?TEXT("?"):Vehicle;
            }
        }
        Road.Finish();
    }
}
}
