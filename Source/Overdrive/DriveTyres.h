#pragma once
#include "CoreMinimal.h"

namespace OD
{
// A set is independent of chassis damage. Keep it through a recovery and
// replace the whole set at a service stop. Paired axles share a corner.
struct FTyreSet
{
    float Heat[4]={28,28,28,28}; // Celsius, FL / FR / RL / RR
    float Wear[4]={};            // Fraction of usable tread lost
    uint8 Compound=0;            // 0 medium, 1 soft, 2 hard, 3 wet

    void Fit(uint8 Choice)
    {
        Compound=Choice<=3?Choice:0;
        for (int32 I=0;I<4;++I) {Heat[I]=28.f;Wear[I]=0.f;}
    }
    float Ideal() const {return Compound==1?69.f:Compound==2?85.f:Compound==3?55.f:77.f;}
    float Average() const {return .25f*(Heat[0]+Heat[1]+Heat[2]+Heat[3]);}
    float Hottest() const {return FMath::Max(FMath::Max(Heat[0],Heat[1]),FMath::Max(Heat[2],Heat[3]));}
    float Worn() const {return FMath::Max(FMath::Max(Wear[0],Wear[1]),FMath::Max(Wear[2],Wear[3]));}
    float Life() const {return 1.f-Worn();}

    // Multiplier on the surface coefficient. The smooth transition leaves
    // room to stretch a warm set for another lap before the tread fades.
    float Grip(int32 Corner,float Wet) const
    {
        const float Rain=Ramp((Wet-.18f)*1.25f);
        const float Dry=Compound==1?1.075f:Compound==2?.992f:Compound==3?.84f:1.024f;
        const float Soaked=Compound==1?.89f:Compound==2?.90f:Compound==3?1.15f:.916f;
        const float Temp=Heat[Corner]-Ideal();
        const float Cold=Ramp((-Temp-9.f)/(Ideal()-31.f));
        const float Hot=Ramp((Temp-16.f)/58.f);
        const float Used=Wear[Corner];
        const float Fade=.022f*Used+.245f*Ramp((Used-.66f)/.36f);
        return FMath::Max(.66f,(Dry+(Soaked-Dry)*Rain)*(1.f-.119f*Cold-.176f*Hot-Fade));
    }

    // Cool while coasting, stationary or airborne. Pit service can replace
    // tyres independently of the damage and suspension models.
    void Cool(float Speed,float Wet,float Dt)
    {
        const float Air=23.f-6.f*Wet;
        const float Flow=FMath::Min(Speed,110.f);
        const float Loss=.022f+.00055f*Flow+Wet*(.019f+.00030f*Flow);
        for (float& T:Heat)
        {
            const float Radiation=FMath::Max(T-104.f,0.f)*.00027f;
            T=FMath::Lerp(T,Air,FMath::Min(1.f,Dt*(Loss+Radiation)));
        }
    }

    // Slip and braking work per unit normal force have speed units. This
    // lets a slick on a heavy vehicle scale with its load and thermal mass.
    void Work(int32 Corner,float Dt,float Rate,float Wet,float Speed,float Pressure,
              float SlipWork,float BrakeWork,float Abrasion)
    {
        // A widening footprint spreads the work under downforce. Falling
        // pressure on the inner wheel can still unload it completely.
        const float Load=1.f+(Pressure-1.f)/(1.f+Pressure)*(Pressure>1.f?.64f:1.f);
        const float Scrub=FMath::Min(SlipWork,24.f);
        const float Braking=FMath::Min(BrakeWork,85.f);
        // At a high road speed the air stream cools the exposed tread.
        // A locked wheel or power slide still heats a small patch rapidly.
        const float Rolling=.057f*FMath::Min(Speed,30.f)+.022f*FMath::Clamp(Speed-30.f,0.f,80.f);
        const float Sliding=FMath::Max(Scrub-5.f,0.f);
        const float Input=Rolling+.31f*Scrub+.41f*Sliding+.016f*Braking;
        Heat[Corner]=FMath::Min(190.f,Heat[Corner]+Dt*Load*Input);
        const float Cut=Compound==1?1.48f:Compound==2?.67f:Compound==3?1.10f:1.f;
        const float Water=Compound==3?1.75f-.98f*Wet:1.f-.24f*Wet;
        const float Blister=1.f+1.45f*Ramp((Heat[Corner]-Ideal()-21.f)/45.f);
        const float Loss=.000026f*Speed+.00012f*Scrub+.00028f*Sliding+.000004f*Braking;
        const float Used=Loss*Load*Abrasion*Cut*Water*Blister;
        Wear[Corner]=FMath::Min(1.f,Wear[Corner]+Dt*Rate*Used);
    }

    // Plan a bend on the weaker axle. A hot driven axle can give up grip
    // before the others even if the set still has much of its tread.
    float Available(float Wet) const
    {
        return .5f*FMath::Min(Grip(0,Wet)+Grip(1,Wet),Grip(2,Wet)+Grip(3,Wet));
    }

private:
    static float Ramp(float X)
    {
        const float U=FMath::Clamp(X,0.f,1.f);
        return U*U*(3.f-2.f*U);
    }
};
}
