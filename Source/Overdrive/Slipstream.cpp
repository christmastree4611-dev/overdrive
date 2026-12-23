#include "Session.h"
namespace OD {
namespace WakeField {
static bool Driving(const FRacer& R) {
    return !R.Done&&!R.Out&&R.Grace<=0&&R.S.Grounded&&!R.S.InWater&&R.S.Speed>13&&
        (R.V.Kind==EKind::Car||R.V.Kind==EKind::Bike||R.V.Kind==EKind::Amphibian);
}
static float Smooth(float T){
    float X=FMath::Clamp(T,0.f,1.f);return X*X*(3-2*X);
}
struct FSource {
    FVector Forward,Right,Up;
    float SpeedScale=0,Range=0,Size=0;
    void Set(const FRacer& R){
        if(!Driving(R))return;
        const auto& S=R.S;
        Forward=S.Vel.GetSafeNormal();
        const float Aligned=Forward|S.Rot.GetForwardVector();
        if(Aligned<.84f)return;
        Up=S.Rot.GetUpVector();
        Right=(Up^Forward).GetSafeNormal();
        Up=Forward^Right;
        SpeedScale=Smooth((S.Speed-13)/12)*Smooth((Aligned-.84f)*7.f);
        // Wider, taller silhouettes leave a stronger and longer pocket of air.
        Size=FMath::Clamp((R.V.Width*R.V.Height)/2.75f,.23f,1.8f);
        Range=FMath::Clamp(S.Speed*(1.02f+.28f*Size),22.f,86.f);
    }
};
}
void FSession::DraftStep(float Dt){
    using namespace WakeField;
    if(!Opt.Draft||!Race||Arena||Racers.Num()<2||Racers.Num()>16) {
        for(auto& R:Racers)R.S.Wake=0;
        return;
    }
    // Cache all motion at the same substep. A car in two wakes only benefits
    // from the strongest one, and passing immediately removes the source.
    FSource Cars[16];
    for(int I=0;I<Racers.Num();++I)if(Relay.Racing(I))Cars[I].Set(Racers[I]);
    for(int I=0;I<Racers.Num();++I){
        auto& R=Racers[I];
        auto& S=R.S;
        if(!Hosting&&Online&&R.Remote)continue;
        const auto& Tail=Cars[I];
        float Target=0;
        if(Tail.SpeedScale>0)for(int J=0;J<Racers.Num();++J){
            const auto& Lead=Cars[J];
            if(I==J||Lead.SpeedScale<=0)continue;
            const auto& Front=Racers[J];
            const FVector D=Front.S.Pos-S.Pos;
            const float Gap=(D|Lead.Forward)-.5f*(R.V.Length+Front.V.Length);
            if(Gap<-.35f||Gap>Lead.Range)continue;
            const float Match=Lead.Forward|Tail.Forward;
            if(Match<.90f||(Lead.Up|Tail.Up)<.75f)continue;
            const float Across=FMath::Abs(float(D|Lead.Right));
            const float Height=FMath::Abs(float(D|Lead.Up));
            const float Span=.51f*Front.V.Width+.52f*R.V.Width+Gap*.026f;
            if(Across>Span||Height>2.15f)continue;
            const float Alignment=Smooth((Match-.9f)*12)*Smooth(1-Across/Span)*Smooth(1.3f-Height*.62f);
            const float Distance=Smooth(1.1f-Gap/Lead.Range);
            const float Coverage=FMath::Clamp(.66f+.34f*Lead.Size-.22f*FMath::Max(Tail.Size-Lead.Size,0.f),.34f,1.f);
            Target=FMath::Max(Target,Alignment*Distance*Coverage*Lead.SpeedScale*Tail.SpeedScale);
        }
        const float Previous=S.Wake;
        S.Wake=FMath::Lerp(Previous,Target,FMath::Min(1.f,(Previous>Target?6.4f:3.7f)*Dt));
        if(S.Wake<.001f)S.Wake=0;
#if !UE_BUILD_SHIPPING
        if(Bench&&Test==TEXT("towair")&&Previous<.3f&&S.Wake>=.3f)
            UE_LOG(LogTemp,Display,TEXT("OD_WAKE seat=%d at=%.3f strength=%.3f speed=%.1f"),I,Elapsed,S.Wake,S.Speed);
#endif
    }
}
}
