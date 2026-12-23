#pragma once
#include "DriveTypes.h"

namespace OD
{
// A tyre's dry and wet coefficients are shared by the contact solver and
// the pilot looking at a stretch of road the vehicle has not yet reached.
struct FTyreProfile
{
    bool Skis, Snowbike, Sail, Tracks, Snowcat, Rally;
    explicit FTyreProfile(const FSpec& V)
    {
        static const FName RallyClass(TEXT("Rally"));
        Snowbike=V.Ability==TEXT("snowbike");
        Skis=Snowbike || V.Ability==TEXT("sled");
        Sail=V.Ability==TEXT("icesail");
        Tracks=V.Ability==TEXT("tank") || V.Ability==TEXT("dozer");
        Snowcat=Tracks && V.Body==TEXT("snowcat");
        Rally=V.Ability==TEXT("rally") || V.RaceClass==RallyClass || V.Travel>.34f ||
            Skis || Sail || V.Ability==TEXT("sprayer") || V.Ability==TEXT("combine") ||
            V.Ability==TEXT("hinge") || V.Body==TEXT("tipper");
    }

    static float Base(ESurface Mat,float Wet,bool Loose)
    {
        const float Water=FMath::Clamp(Wet,0.f,1.f);
        auto Mix=[Water](float Dry,float Damp){return Dry+(Damp-Dry)*Water;};
        switch(Mat)
        {
            case ESurface::Grass:  return Mix(Loose?.84f:.65f,Loose?.68f:.46f);
            case ESurface::Gravel: return Mix(Loose?.96f:.79f,Loose?.83f:.61f);
            case ESurface::Dirt:   return Mix(Loose?.99f:.77f,Loose?.85f:.54f);
            case ESurface::Sand:   return Loose?.77f:.56f;
            case ESurface::Ice:    return .29f;
            case ESurface::Snow:   return Mix(Loose?.72f:.51f,Loose?.60f:.39f);
            case ESurface::Water:  return .12f;
            case ESurface::Stunt:  return Mix(1.06f,.96f);
            default:               return Mix(1,.81f);
        }
    }

    // Front ski edges cut sideways. A belt floats on powder and can still
    // bite into the lake ice. Thin sail runners scrub on pavement.
    float Tread(ESurface Mat,bool Front) const
    {
        if (Skis)
        {
            if (Mat==ESurface::Ice) return Front?2.6f:Snowbike?2.73f:2.92f;
            if (Mat==ESurface::Snow) return Front?(Snowbike?1.47f:1.39f):1.52f;
            if (Mat==ESurface::Sand || Mat==ESurface::Grass) return 1.17f;
            if (Mat==ESurface::Asphalt) return Front?.83f:.94f;
        }
        else if (Sail)
        {
            if (Mat==ESurface::Ice) return 3.1f;
            if (Mat==ESurface::Asphalt) return .74f;
        }
        else if (Tracks)
        {
            if (Mat==ESurface::Snow) return Snowcat?1.35f:Rally?1.1f:1.4f;
            if (Mat==ESurface::Ice) return Snowcat?2.15f:1.53f;
        }
        return 1.f;
    }
};
}
