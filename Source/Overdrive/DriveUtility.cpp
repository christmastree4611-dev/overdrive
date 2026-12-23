#include "UObject/WeakObjectPtr.h"
#include "Session.h"
#include "DriveTether.h"

namespace OD
{
static FVector TowPoint(const FRacer& R)
{
    return R.S.Pos+R.S.Rot.GetUpVector()*FMath::Min(R.V.Height*.48f,1.8f);
}

void UpdateTethers(FSession& Game,float Dt)
{
    if (Game.Online && !Game.Hosting) return;
    for (auto& R:Game.Racers)
    {
        if (R.Done || R.Out || R.V.Ability!=TEXT("grapple")) continue;
        auto& S=R.S;
        // Moving anchors are optional. Ghost races only allow terrain hooks.
        if (Game.Opt.Collide && R.Input.Special && !S.PrevSpecial && S.AbilityTime<=0 && R.Grace<=0)
        {
            const FVector Start=Winch::Fairlead(S);
            const FVector Aim=Winch::Aim(S,R.Input);
            double Best=DBL_MAX;
            for (int32 I=0;I<Game.Racers.Num();++I)
            {
                const auto& O=Game.Racers[I];
                if (&O==&R || O.Grace>0 || O.Out || O.Done) continue;
                const FVector Point=TowPoint(O), Delta=Point-Start;
                const double Range=Delta.Size();
                if (Range<6 || Range>90) continue;
                const double Angle=1.-(Delta|Aim)/Range;
                if (Angle>.052) continue;
                const double Cost=Range+Angle*740.;
                if (Cost>=Best) continue;
                Best=Cost;
                Winch::Attach(S,Point,I);
            }
        }
        if (S.Tether<0) continue;
        if (!Game.Opt.Collide || !Game.Racers.IsValidIndex(S.Tether))
        {
            Winch::Release(S);
            continue;
        }
        auto& O=Game.Racers[S.Tether];
        if (O.Grace>0 || O.Out || O.Done || &O==&R)
        {
            Winch::Release(S);
            continue;
        }
        S.Anchor=TowPoint(O);
        Winch::Reel(S,R.Input,Dt,&O.S,R.V.Mass/O.V.Mass);
    }
}
}

