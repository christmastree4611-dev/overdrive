#include "DashShared.h"
namespace OD {
namespace Breakaway {
constexpr float Limit=150.f,Hold=2.f;
struct FOrder {
    int First=-1,Second=-1;
    float Lead=0,Runner=0;
    static float Progress(const FRacer& R) {
        // A reset costs ground now, even when the race ends before the flag.
        return FMath::Max(0.f,R.Distance-25.f*R.Penalty);
    }
    explicit FOrder(const TArray<FRacer>& Field) {
        for(int I=0;I<Field.Num();++I) {
            const float D=Progress(Field[I]);
            if(First<0||D>Lead) {Second=First;Runner=Lead;First=I;Lead=D;}
            else if(Second<0||D>Runner) {Runner=D;Second=I;}
        }
    }
};
}
bool FSession::GapWon()const {
    if(!GapRace())return false;
    for(auto& R:Racers)if(R.Done&&R.Award>=Breakaway::Hold)return true;
    return false;
}

void FSession::GapStep(float Dt) {
    using namespace Breakaway;
    if(Finished||Racers.Num()<2||Racers.ContainsByPredicate([](const FRacer& R){return R.Done||R.Out;}))return;
    const FOrder Places(Racers);
    // Take the difference only after every seat has advanced the same substep.
    // Award carries the live hold time in the existing network snapshot.
    const float Margin=Places.Lead-Places.Runner;
    auto& Lead=Racers[Places.First];
    for(auto& R:Racers)if(&R!=&Lead||Margin<Limit||R.Grace>0)R.Award=0;
    if(Margin<Limit||Lead.Grace>0)return;
    const float Old=Lead.Award;
    Lead.Award=FMath::Min(Hold,Old+Dt);
    if(Old==0||FMath::FloorToInt(Old*2)!=FMath::FloorToInt(Lead.Award*2))Tone(Places.First?260.f:750.f+Lead.Award*100,.075);
    if(Lead.Award<Hold)return;
    for(auto& R:Racers) {
        R.LastGate=Elapsed;
        R.Time=Elapsed+R.Penalty;
        R.Done= &R==&Lead;R.Out=!R.Done;
    }
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_BREAKAWAY winner=%d lead=%.2f after=%.2f length=%.2f held=%.2f"),Places.First,Margin,Elapsed,Lead.Distance,Lead.Award);
    WrapUp();
}
void FSession::GapHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    using namespace Breakaway;
    if(Racers.Num()<2)return;
    const FOrder Places(Racers);
    const auto& First=Racers[Places.First];
    const auto& Second=Racers[Places.Second];
    const bool Ahead=Places.First==0;
    const auto Tint=Ahead?Mint:Hot;
    const float LeadMetres=Places.Lead-Places.Runner;
    const float Y=Opt.Telemetry?420.f:141.f;
    FPage D(H,Canvas);
    D.Box(45,Y,337,101,Panel);D.Box(45,Y,6,101,Tint);
    D.Text(Ahead?TEXT("YOUR LEAD"):First.Name.ToUpper()+TEXT("   LEADS"),63,Y+8,20,Tint,0,190);
    D.Text(FString::Printf(TEXT("%.0f m"),LeadMetres),364,Y+6,22,White,1,96);
    D.Bar(64,Y+40,300,6,LeadMetres/Limit,Tint);
    if(First.Done||Second.Done) {
        D.Text(TEXT("Finish on corrected time"),63,Y+59,18,White);
    } else if(First.Award>0) {
        D.Text(Ahead?TEXT("HOLD YOUR LEAD"):TEXT("CLOSE THE GAP"),63,Y+56,19,Lemon);
        D.Text(FString::Printf(TEXT("%.1f s"),Hold-First.Award),364,Y+55,21,Lemon,1);
        D.Bar(64,Y+87,300,5,First.Award/Hold,Lemon);
    } else {
        D.Text(TEXT("Hold 150 m for 2 s or win at the line"),63,Y+54,17,White,0,303);
        FString S=Route.Opposite?(Me().Team?TEXT("GRID B"):TEXT("GRID A")):TEXT("CHASE");
        D.Text(S+TEXT("    /    ")+(Ahead?Second:First).V.Name,63,Y+77,14,Ash,0,303);
    }
}
}
