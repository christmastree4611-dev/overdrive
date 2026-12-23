#include "Session.h"
#include "GridStart.h"

namespace OD {
struct FRollingGrid {
    struct FPoint {
        FVector P;
        FQuat Q;
    };
    // A short guide is sampled once on the actual road under both wheel
    // tracks. Countdown motion then uses the same path on every client.
    TArray<FPoint> Line[2];
    float Speed=0,Row=9;
    int32 Columns=2;
    static constexpr double Step=1.5;
    FPoint At(int Seat,double Time) const {
        const auto& Lane=Line[Seat%Columns];
        const double Key=(Row*(Seat/Columns)+Speed*Time)/Step;
        const int L=FMath::Clamp(FMath::FloorToInt(Key),0,Lane.Num()-2);
        const double T=FMath::Clamp(Key-L,0.,1.);
        return {FMath::Lerp(Lane[L].P,Lane[L+1].P,T),FQuat::Slerp(Lane[L].Q,Lane[L+1].Q,T)};
    }
    // Reverse the end of the circuit so slot zero reaches the stripe at green.
    static FPoint Back(const FCourse& C,double D) {
        if(!C.Tiles.IsEmpty()) {
            for(int I=C.Tiles.Num()-1;I>0;--I) {
                const auto& A=C.Tiles[I];const auto& B=C.Tiles[I-1];
                const double Len=FVector::Dist(A.P,B.P);
                if(Len>D&&Len>.01)return {FMath::Lerp(A.P,B.P,D/Len),FQuat::Slerp(A.Q,B.Q,D/Len)};
                D-=Len;
            }
        }
        const double Along=C.Length-D;
        int End=C.Gates.Num()-1;
        while(End>1&&C.Gates[End-1].Distance>Along)--End;
        const auto& A=C.Gates[End-1];const auto& B=C.Gates[End];
        const auto Line=B.P-A.P;
        const double Length=FMath::Max(.01,Line.Size());
        const double T=FMath::Clamp((Along-A.Distance)/Length,0.,1.);
        const auto F=Line/Length;
        auto Bend=[&](const FGate& G) {
            const FVector Gap=G.Q.GetForwardVector()-F;
            return Line+Gap*FMath::Min(Length,45.);
        };
        const FVector P=FMath::CubicInterp(A.P,Bend(A),B.P,Bend(B),T);
        const FVector Dir=FMath::CubicInterpDerivative(A.P,Bend(A),B.P,Bend(B),T).GetSafeNormal();
        return {P,Dir.ToOrientationQuat()};
    }
    void Build(FSession& G) {
        const auto& C=G.Route;
        const FGridStart Grid(G,G.Me());
        Row=Grid.Row;
        Columns=!G.Qualifying&&G.Racers.Num()>1?Grid.Columns:1;
        Speed=G.HotLap()||G.Qualifying?40.f:26.f;
        for(auto& R:G.Racers)Speed=FMath::Min(Speed,R.V.TopSpeed*(G.HotLap()?.67f:.52f));
        const FVector First=C.Gates[0].X();
        const float Lead=FMath::Max(0.f,float(Back(C,24.).Q.GetForwardVector()|First));
        Speed=FMath::Clamp(Speed,4.f,12.f+30.f*Lead*Lead);
        const double Span=FMath::Min(C.Length*.86,double(Speed*G.Count+Row*((G.Racers.Num()-1)/Columns)+9.));
        for(int K=0;K<Columns;++K) {
            auto& Lane=Line[K];
            const double Offset=Columns>1?Grid.Across(K):0.;
            const int Samples=FMath::CeilToInt(Span/Step)+3;
            Lane.Reserve(Samples);
            for(int I=0;I<Samples;++I){
                auto Path=Back(C,I*Step);
                const FVector Up=Path.Q.GetUpVector();
                Path.P+=Path.Q.GetRightVector()*Offset;
                const auto H=G.Probe(Path.P+Up*4.,-Up,8.f);
                if(H.Hit&&H.Surface!=ESurface::Water&&(H.Normal|Up)>.68) {
                    Path.P=H.Point+H.Normal*.062;
                    Path.Q=FRotationMatrix::MakeFromXZ(Path.Q.GetForwardVector(),H.Normal).ToQuat();
                } else Path.P+=Up*.08;
                Lane.Add(Path);
            }
        }
    }
};
bool FSession::StartOptions(const FCourse& C) const {
    if(!C.Closed||C.Length<280||C.Gates.Num()<4||C.Rival||C.Opposite||C.SoloJob()||
       (C.Mode!=EMode::Race&&C.Mode!=EMode::Trial)||C.Tag==TEXT("haul")||
       C.Tag==TEXT("pads")||C.Tag==TEXT("landing")||C.Tag==TEXT("airshow"))return false;
    if(C.Gates.ContainsByPredicate([](const FGate& Gate){return !Gate.Change.IsEmpty();}))return false;
    const auto& V=Fleet[Id(C.Vehicle)];
    return (V.Kind==EKind::Car||V.Kind==EKind::Bike||V.Kind==EKind::Amphibian)&&!V.Sea()&&C.Gates[0].Q.GetUpVector().Z>.55;
}
void FSession::PrepareRoll() {
    Parade.Reset();
    if(!Rolling())return;
    Parade=MakeShared<FRollingGrid>();
    Parade->Build(*this);
    RunIn(Count);
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_GRID_ROLL event=%d mode=%d speed=%.2f grid=%d pos=%s"),Event,StartMode,Parade->Speed,Racers.Num(),*Me().S.Pos.ToCompactString());
}
void FSession::RunIn(float Seconds) {
    if(!Parade)return;
    for(int I=0;I<Racers.Num();++I) {
        auto& R=Racers[I];auto& S=R.S;const auto& V=R.V;
        if(R.Remote)continue;
        const int Seat=Online&&!Hosting&&I==0?Lobby.Local:GridSlot(I);
        const auto A=Parade->At(Seat,Seconds);
        const float Speed=Parade->Speed;
        S.Pos=A.P;S.Rot=A.Q;S.Speed=Speed;S.Vel=A.Q.GetForwardVector()*Speed;
        S.Grounded=true;S.Support=A.Q.GetUpVector();S.Slip=S.Steer=0;
        const float Step=V.Gears>1?FMath::Pow(FMath::Clamp(1.65f+.56f*V.Gears,2.1f,6.8f),1.f/(V.Gears-1)):1.f;
        S.Gear=FMath::Max(1,V.Gears);
        float Rev=Speed*V.Ratio/FMath::Max(1.f,V.TopSpeed);
        while(S.Gear>1&&Rev*Step<.82f){Rev*=Step;--S.Gear;}
        S.Rpm=FMath::Clamp(Rev,.13f,1.f)*V.Redline;
        for(auto& Wheel:S.Wheels) {
            Wheel.Speed=Speed;Wheel.Spin=-Seconds*Speed/FMath::Max(.1f,V.WheelRadius);
        }
        if(Seconds<=0&&Bench)UE_LOG(LogTemp,Display,TEXT("OD_GRID_GREEN seat=%d speed=%.1f rpm=%.0f gear=%d pos=%s"),Seat,Speed,S.Rpm,int(S.Gear),*S.Pos.ToCompactString());
    }
}
}
