#pragma once

#include "DriveTypes.h"
#include "VehicleGeometry.h"

namespace OD::Coachwork::Tyre {
inline FColor Ink(uint8 Compound)
{
    static const FColor Palette[]={{255,196,39},{255,41,35},{245,244,241},{44,152,255}};
    return Palette[Compound<=3?Compound:0];
}

inline FVector4f Markings(const FTyreSet& Set,int32 Corner)
{
    const auto Tint=FLinearColor::FromSRGBColor(Ink(Set.Compound));
    const float Abrasion=FMath::RoundToFloat(Sat(Set.Wear[Corner])*64.)/64.f;
    return FVector4f(Tint.R,Tint.G,Tint.B,1.f+Abrasion);
}

// X,Z are the projected road normal in the rotating tyre's frame. A pair
// of primitive data values drives bulge and lateral shear. Load is relative
// to the static weight at this axle, including independently sprung bogies.
inline FVector4f Contact(const FWheel& ContactPoint,const FQuat& RotorToFrame,const P& Down,
    double Reference,double RadiusCm)
{
    if (!ContactPoint.Contact||ContactPoint.Load<=0.f||RadiusCm<1.)
        return FVector4f(0,0,0,0);
    P Axis=RotorToFrame.UnrotateVector(Down);
    Axis.Y=0.;
    if (!Axis.Normalize()) return FVector4f(0,0,0,0);
    const double Ratio=ContactPoint.Load/FMath::Max(1.,Reference);
    const double Pressure=2.35*Ratio/(1.35+Ratio);
    // Positive hub velocity pushes the contact patch toward local -Y.
    const double Flex=FMath::Clamp(-100.*ContactPoint.Deflection/RadiusCm,-.106,.106);
    return FVector4f(Axis.X,Axis.Z,Pressure,Flex*Sat(3.*Ratio));
}

// The bulk tyre grid begins at the bead. Its sidewall and the lettering,
// ribs and lugs appended afterward all share these two compliance channels.
// Both are zero at the rim. All displacement values are in centimetres.
inline void Encode(FProcMeshSection& RubberSection,double RadiusCm,double SplitCm=0.)
{
    if (RubberSection.ProcVertexBuffer.IsEmpty()||RadiusCm<1.) return;
    const auto& First=RubberSection.ProcVertexBuffer[0].Position;
    const double Bead=SplitCm>0.?RadiusCm*.884:FMath::Sqrt(First.X*First.X+First.Z*First.Z);
    const double Inverse=1./FMath::Max(.1,RadiusCm-Bead);
    for (auto& V:RubberSection.ProcVertexBuffer)
    {
        const auto& Q=V.Position;
        const double Length=FMath::Max(.001,FMath::Sqrt(Q.X*Q.X+Q.Z*Q.Z));
        const double Progress=Sat((Length-Bead)*Inverse);
        const double Side=Q.Y-(Q.Y>0.?SplitCm:-SplitCm);
        const double Bulge=.106*Side*Progress*(4.107-4.*Progress);
        V.UV0=FVector2D(Q.X/Length,Q.Z/Length);
        V.UV1=FVector2D(FMath::Min(RadiusCm,Length)*Ease(Progress),Bulge);
        V.UV2=FVector2D(Progress,Side/RadiusCm);
    }
}
}
