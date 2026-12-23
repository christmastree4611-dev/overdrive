#pragma once
#include "Session.h"
namespace OD {
// The emitters stay on the wing as the plane rolls. Each plume then drifts
// independently in world space, with a weak counter-rotating tip vortex.
struct FDisplaySmoke {
    struct FCloud {
        FVector P,Along,Drift;
        float Age,Spin,Span;
        int8 Stripe;
    };
    struct FJet {
        bool Active=false;
        FVector End[3];
    };
    TArray<FCloud> Puffs;
    FJet Jets[16];
    float LastPlay=-1;
    void Step(FSession& Game,float Dt) {
        const bool Playing=Game.Screen==EScreen::Replay;
        const bool Flying=Playing||Game.Screen==EScreen::Drive;
        if(Playing){
            if(LastPlay<0||Game.FilmHead<LastPlay||Game.FilmHead-LastPlay>.36f) {
                Puffs.Reset();for(auto& Jet:Jets)Jet.Active=false;
            }
            LastPlay=Game.FilmHead;
            Dt=Game.FilmPause?0.f:Dt*Game.FilmSpeed;
        } else LastPlay=-1;
        if(Dt<=0)return;
        Puffs.RemoveAllSwap([&](FCloud& C) {
            C.Age+=Dt;
            if(C.Stripe==2){
                C.P+=(C.Drift*FMath::Exp(-1.24f*C.Age)+FVector(.43,.85,-1.88))*Dt;
                return C.Age>3.9f||FVector::DistSquared(C.P,Game.CamPos)>700.*700.;
            }
            C.P+=(C.Drift*FMath::Exp(-.91f*C.Age)+FVector(.52,1.38,.32+.19*FMath::Cos(C.Spin+C.Age)))*Dt;
            return C.Age>6.4f||FVector::DistSquared(C.P,Game.CamPos)>1250.*1250.;
        },EAllowShrinking::No);
        for(int I=0;I<UE_ARRAY_COUNT(Jets);++I) {
            auto& Jet=Jets[I];
            if(!Flying||!Game.Racers.IsValidIndex(I)){Jet.Active=false;continue;}
            const auto& R=Game.Racers[I];
            const auto& S=R.S;
            const bool Chopper=R.V.Ability==TEXT("aeroheli");
            const bool Duster=R.V.Body==TEXT("dustbiplane")||R.V.Body==TEXT("crop");
            if((R.V.Ability!=TEXT("aerobatic")&&!Chopper)||!S.Engaged||S.Speed<4||R.Out||FVector::DistSquared(S.Pos,Game.CamPos)>1100.*1100.) {
                Jet.Active=false;continue;
            }
            const auto F=S.Rot.GetForwardVector(),Y=S.Rot.GetRightVector(),Z=S.Rot.GetUpVector();
            for(int Sign:{-1,0,1}) {
                if(!Sign&&(Chopper||Duster))continue;
                const FVector Port=Duster?S.Pos-F*.81+Y*(3.214*Sign)+Z*1.039:Chopper?S.Pos-F*.667+Y*(1.881*Sign)+Z*.744:S.Pos+F*(Sign?-.68:-R.V.Length*.42)+Y*(3.81*Sign)+Z*(Sign?1.16:.91);
                auto& From=Jet.End[Sign+1];
                if(!Jet.Active||(Port-From).SizeSquared()>1600.)From=Port;
                const auto Travel=Port-From;
                const double M=Travel.Size();
                const double Step=FMath::Clamp(S.Speed*.016,1.15,2.8);
                if(M<Step)continue;
                const auto D=Travel/M;
                while((Port-From).SizeSquared()>=Step*Step&&Puffs.Num()<3400) {
                    From+=D*Step;
                    const float Phase=From.X*.29f+From.Y*.19f+From.Z*.32f+Sign*2;
                    const FVector Stir=Y*(FMath::Sin(Phase)*.85+Sign*.76)+Z*(FMath::Cos(Phase)*.88-.29);
                    const FVector Wind=Duster?Stir*.47-F*6.85-Z*1.46:Stir-F*(.012*S.Speed);
                    Puffs.Add({From,D,Wind,0,Phase,float(Step),int8(Duster?2:Sign)});
                }
            }
            Jet.Active=true;
        }
    }
    template<typename Emit>
    void Draw(const FVector& Eye,const FVector& CameraRight,const FVector& CameraUp,const FVector& Front,Emit Add) const {
        for(const auto& C:Puffs) {
            const auto Ray=C.P-Eye;
            if((Ray|Front)<.8)continue;
            const bool Spray=C.Stripe==2;
            const double U=C.Age/(Spray?3.9:6.4);
            const double Spread=Spray?.26+FMath::Sqrt(U)*3.1:.40+FMath::Sqrt(U)*1.74+1.63*U;
            const float Fade=FMath::Square(FMath::Clamp(1.-U,0.,1.));
            FColor Hue=Spray?FColor(224,250,172):C.Stripe>0?FColor(255,53,63):C.Stripe<0?FColor(18,171,255):FColor(243,247,253);
            Hue.A=FMath::Clamp(FMath::RoundToInt((Spray?148:199)*Fade*(.92+.08*FMath::Sin(C.Spin))),0,255);
            // The view ray at a wingtip can be far from the central camera
            // axis. Stretch each soft sprite along the *projected* path.
            const FVector View=Ray.GetSafeNormal(.0001,Front);
            const FVector A=(C.Along^View).GetSafeNormal(.0001,CameraRight);
            const FVector B=(View^A).GetSafeNormal(.0001,CameraUp);
            const double Projected=FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(C.Along|View)));
            Add(C.P,A*Spread,B*(Spread+Projected*C.Span*1.49),Hue,-View);
        }
    }
};
}
