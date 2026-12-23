#pragma once
#include "ODMaterials.h"
#include "ProceduralMeshComponent.h"

namespace OD {
// Batches scenery by material. Input is in metres. Vertex winding follows Unreal's clockwise convention.
struct FGeo {
    TArray<FVector> P,N;
    TArray<FVector2D> UV;
    TArray<FColor> C;
    TArray<int32> I;
    static FColor Tone(FColor Color) { return FLinearColor::FromSRGBColor(Color).ToFColor(false); }
    void Face(const FVector& A,const FVector& B,const FVector& D,const FVector& E,FColor Col,FVector Normal=FVector::ZeroVector) {
        const int32 Start=P.Num();
        FVector Flip=((B-A)^(D-A)).GetSafeNormal();
        if (Normal.IsNearlyZero()) Normal=Flip;
        P.Append({A*100,B*100,D*100,E*100});
        UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
        FColor Cast=Tone(Col);
        for(int32 J=0;J<4;++J) { C.Add(Cast); N.Add(Normal); }
        if((Flip|Normal)>0) I.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
        else I.Append({Start,Start+1,Start+2,Start,Start+2,Start+3});
    }
    void Box(const FVector& Center,const FQuat& Q,FVector Half,FColor Color) {
        const FVector X=Q.GetForwardVector()*Half.X, Y=Q.GetRightVector()*Half.Y, Z=Q.GetUpVector()*Half.Z;
        auto F=[&](const FVector& A,const FVector& B,const FVector& D) {
            Face(Center+A-B-D,Center+A+B-D,Center+A+B+D,Center+A-B+D,Color,A.GetSafeNormal());
            Face(Center-A-B-D,Center-A+B-D,Center-A+B+D,Center-A-B+D,Color,-A.GetSafeNormal());
        };
        F(X,Y,Z); F(Y,Z,X); F(Z,X,Y);
    }
    void Beam(const FVector& A,const FVector& B,float Radius,FColor Color) {
        const FVector Delta=B-A;
        Box((A+B)*.5,Delta.ToOrientationQuat(),FVector(Delta.Size()*.5+Radius*.25,Radius,Radius),Color);
    }
    void Upload(UProceduralMeshComponent* Mesh,int32 Section,EMat Mat) const {
        if (P.IsEmpty()) return;
        Mesh->CreateMeshSection(Section,P,I,N,UV,C,TArray<FProcMeshTangent>(),false);
        Mesh->SetMaterial(Section,Material(Mat));
    }
};
inline UProceduralMeshComponent* Surface(AActor* Owner,bool bCastShadow=true) {
    auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
    Mesh->SetupAttachment(Owner->GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(bCastShadow);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->RegisterComponent();
    return Mesh;
}
}
